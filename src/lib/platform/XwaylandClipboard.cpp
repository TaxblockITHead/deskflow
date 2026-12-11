/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "platform/XwaylandClipboard.h"

#include "base/Log.h"
#include "deskflow/ClipboardTypes.h"
#include "platform/XWindowsClipboard.h"
#include "platform/XWindowsUtil.h"

#include <fcntl.h>
#include <poll.h>
#include <unistd.h>

namespace deskflow {

std::unique_ptr<XwaylandClipboard> XwaylandClipboard::open(GrabbedCallback onGrabbed)
{
  XInitThreads();
  Display *display = XOpenDisplay(nullptr);
  if (display == nullptr) {
    LOG_DEBUG("no xwayland display, the clipboard can't be shared");
    return nullptr;
  }
  return std::unique_ptr<XwaylandClipboard>(new XwaylandClipboard(display, std::move(onGrabbed)));
}

XwaylandClipboard::XwaylandClipboard(Display *display, GrabbedCallback onGrabbed)
    : m_display(display),
      m_onGrabbed(std::move(onGrabbed))
{
  // an unmapped window to own the clipboard and receive the data
  XSetWindowAttributes attributes{};
  attributes.event_mask = PropertyChangeMask;
  m_window = XCreateWindow(
      m_display, DefaultRootWindow(m_display), 0, 0, 1, 1, 0, CopyFromParent, InputOnly, CopyFromParent, CWEventMask,
      &attributes
  );
  m_clipboard = std::make_unique<XWindowsClipboard>(m_display, m_window, kClipboardClipboard);
  XFlush(m_display);

  if (pipe2(m_wakePipe, O_CLOEXEC | O_NONBLOCK) != 0) {
    m_wakePipe[0] = m_wakePipe[1] = -1;
  }
  m_thread = std::thread([this] { run(); });
  LOG_INFO("sharing the clipboard through xwayland");
}

XwaylandClipboard::~XwaylandClipboard()
{
  {
    std::scoped_lock lock{m_mutex};
    m_stop = true;
  }
  wake();
  m_thread.join();

  m_clipboard.reset();
  XDestroyWindow(m_display, m_window);
  XCloseDisplay(m_display);
  for (int fd : m_wakePipe) {
    if (fd >= 0) {
      close(fd);
    }
  }
}

bool XwaylandClipboard::get(IClipboard *dst)
{
  return call([this, dst] {
    const Time time = XWindowsUtil::getCurrentTime(m_display, m_window);
    return IClipboard::copy(dst, m_clipboard.get(), time);
  });
}

bool XwaylandClipboard::set(const IClipboard *src)
{
  return call([this, src] {
    const Time time = XWindowsUtil::getCurrentTime(m_display, m_window);
    return IClipboard::copy(m_clipboard.get(), src, time);
  });
}

bool XwaylandClipboard::call(const std::function<bool()> &job)
{
  bool result = false;
  bool finished = false;
  std::unique_lock lock{m_mutex};
  if (m_stop || m_exited) {
    return false;
  }
  m_jobs.emplace_back([&] {
    result = job();
    std::scoped_lock doneLock{m_mutex};
    finished = true;
    m_done.notify_all();
  });
  wake();
  // a job that has started always finishes; one that hasn't when the thread
  // stops is dropped
  m_done.wait(lock, [&] { return finished || m_exited; });
  return finished && result;
}

void XwaylandClipboard::wake() const
{
  if (m_wakePipe[1] >= 0) {
    const char byte = 0;
    [[maybe_unused]] const auto written = write(m_wakePipe[1], &byte, 1);
  }
}

void XwaylandClipboard::run()
{
  const int xfd = ConnectionNumber(m_display);
  for (;;) {
    std::deque<std::function<void()>> jobs;
    {
      std::scoped_lock lock{m_mutex};
      if (m_stop) {
        break;
      }
      jobs.swap(m_jobs);
    }
    for (auto &job : jobs) {
      job();
    }

    while (XPending(m_display) > 0) {
      XEvent event;
      XNextEvent(m_display, &event);
      handleEvent(event);
    }

    pollfd fds[2] = {{xfd, POLLIN, 0}, {m_wakePipe[0], POLLIN, 0}};
    poll(fds, m_wakePipe[0] >= 0 ? 2 : 1, 100);
    if (m_wakePipe[0] >= 0 && (fds[1].revents & POLLIN)) {
      char buffer[64];
      while (read(m_wakePipe[0], buffer, sizeof(buffer)) > 0) {
        // drain
      }
    }
  }

  std::scoped_lock lock{m_mutex};
  m_exited = true;
  m_jobs.clear();
  m_done.notify_all();
}

void XwaylandClipboard::handleEvent(_XEvent &event)
{
  switch (event.type) {
  case SelectionClear:
    // a local program copied something
    if (event.xselectionclear.selection == m_clipboard->getSelection()) {
      m_clipboard->lost(event.xselectionclear.time);
      if (m_onGrabbed) {
        m_onGrabbed();
      }
    }
    break;

  case SelectionRequest:
    // a local program pastes what was copied on another computer
    if (event.xselectionrequest.selection == m_clipboard->getSelection()) {
      m_clipboard->addRequest(
          event.xselectionrequest.owner, event.xselectionrequest.requestor, event.xselectionrequest.target,
          event.xselectionrequest.time, event.xselectionrequest.property
      );
    }
    break;

  case PropertyNotify:
    // a property delete may be part of a large (INCR) transfer
    if (event.xproperty.state == PropertyDelete) {
      m_clipboard->processRequest(event.xproperty.window, event.xproperty.time, event.xproperty.atom);
    }
    break;

  case DestroyNotify:
    m_clipboard->destroyRequest(event.xdestroywindow.window);
    break;

  case SelectionNotify:
    if (event.xselection.property != None) {
      XDeleteProperty(m_display, event.xselection.requestor, event.xselection.property);
    }
    break;

  default:
    break;
  }
}

} // namespace deskflow
