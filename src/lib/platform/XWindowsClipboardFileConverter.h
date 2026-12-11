/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "platform/XWindowsClipboard.h"

//! Convert copied files to/from a list of file:// URIs
/*!
Two targets carry the files copied in a file manager: GNOME Files'
(Nautilus') own \c x-special/gnome-copied-files and the standard
\c text/uri-list that most other file managers use. Copied files are
packed with ClipboardFiles; received files are extracted and offered as
URIs, so pasting in a file manager copies them.
*/
class XWindowsClipboardFileConverter : public IXWindowsClipboardConverter
{
public:
  static constexpr const char *kGnomeCopiedFiles = "x-special/gnome-copied-files";
  static constexpr const char *kUriList = "text/uri-list";

  //! \c name is one of kGnomeCopiedFiles and kUriList
  XWindowsClipboardFileConverter(Display *display, const char *name);
  ~XWindowsClipboardFileConverter() override = default;

  // IXWindowsClipboardConverter overrides
  IClipboard::Format getFormat() const override;
  Atom getAtom() const override;
  int getDataSize() const override;
  std::string fromIClipboard(const std::string &) const override;
  std::string toIClipboard(const std::string &) const override;

private:
  Atom m_atom;
  bool m_gnome;
};
