/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/IClipboard.h"

#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>

class XWindowsClipboard;

// from Xlib, not included here: Qt headers must come before it
using Display = struct _XDisplay;
union _XEvent;

namespace deskflow {

//! The desktop clipboard of a Wayland session, through Xwayland
/*!
Used by the server on Wayland when the desktop portal gives its input
capture session no clipboard, as GNOME's input capture portal (version
1) does. GNOME and KDE share one clipboard between Wayland and X11
programs, so an X11 connection to Xwayland can read what was copied in
any program and offer what was copied on another computer.

It has its own X11 connection and thread: the thread handles the X11
events of the clipboard protocol, and get() and set() run on it too.
*/
class XwaylandClipboard
{
public:
  //! Called on the clipboard thread when a local program copies something
  using GrabbedCallback = std::function<void()>;

  //! Connect to Xwayland; nullptr if there is no X11 display
  static std::unique_ptr<XwaylandClipboard> open(GrabbedCallback onGrabbed);

  XwaylandClipboard(const XwaylandClipboard &) = delete;
  XwaylandClipboard &operator=(const XwaylandClipboard &) = delete;
  ~XwaylandClipboard();

  //! Copy the desktop clipboard into \p dst
  bool get(IClipboard *dst);

  //! Put \p src on the desktop clipboard
  bool set(const IClipboard *src);

private:
  XwaylandClipboard(Display *display, GrabbedCallback onGrabbed);

  void run();
  void handleEvent(_XEvent &event);
  bool call(const std::function<bool()> &job);
  void wake() const;

  Display *m_display;
  unsigned long m_window; // an X11 Window
  std::unique_ptr<XWindowsClipboard> m_clipboard;
  GrabbedCallback m_onGrabbed;

  std::mutex m_mutex;
  std::condition_variable m_done;
  std::deque<std::function<void()>> m_jobs;
  bool m_stop = false;
  bool m_exited = false;
  int m_wakePipe[2] = {-1, -1};
  std::thread m_thread;
};

} // namespace deskflow
