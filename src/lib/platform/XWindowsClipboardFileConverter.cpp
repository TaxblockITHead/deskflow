/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "platform/XWindowsClipboardFileConverter.h"

#include "deskflow/ClipboardFiles.h"

#include <cstring>

XWindowsClipboardFileConverter::XWindowsClipboardFileConverter(Display *display, const char *name)
    : m_atom(XInternAtom(display, name, False)),
      m_gnome(std::strcmp(name, kGnomeCopiedFiles) == 0)
{
  // do nothing
}

IClipboard::Format XWindowsClipboardFileConverter::getFormat() const
{
  return IClipboard::Format::Files;
}

Atom XWindowsClipboardFileConverter::getAtom() const
{
  return m_atom;
}

int XWindowsClipboardFileConverter::getDataSize() const
{
  return 8;
}

std::string XWindowsClipboardFileConverter::fromIClipboard(const std::string &data) const
{
  // files from another computer: extracted when they arrived, so this only
  // finds them again
  return ClipboardFiles::toUriList(ClipboardFiles::receive(data), m_gnome);
}

std::string XWindowsClipboardFileConverter::toIClipboard(const std::string &data) const
{
  const auto paths = ClipboardFiles::fromUriList(data, m_gnome);
  if (paths.empty()) {
    return {};
  }
  // empty if the files are over the clipboard size limit
  return ClipboardFiles::pack(paths);
}
