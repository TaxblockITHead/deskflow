/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/IClipboard.h"

#include <QByteArray>

#include <libportal/portal.h>

#include <string>
#include <vector>

namespace deskflow {

class EiClipboard;

class PortalClipboard
{
public:
  struct SupportedMime
  {
    const char *mime;
    IClipboard::Format format;
  };

  static constexpr const char *kGnomeCopiedFilesMime = "x-special/gnome-copied-files";
  static constexpr const char *kUriListMime = "text/uri-list";

  // Listed in preference order: richer formats first.
  static constexpr SupportedMime kSupportedMimes[] = {
      {kGnomeCopiedFilesMime, IClipboard::Format::Files},     // files copied in GNOME Files (Nautilus)
      {kUriListMime, IClipboard::Format::Files},              // files copied in Dolphin, Thunar and others
      {"image/png", IClipboard::Format::Bitmap},              // images
      {"text/plain;charset=utf-8", IClipboard::Format::Text}, // text
      {"text/plain", IClipboard::Format::Text},               // text, older programs
  };

  static constexpr int kReadTimeoutMs = 200;
  static constexpr int kWriteTimeoutMs = 200;
  static constexpr qint64 kChunkBytes = 64 * 1024;

  static QByteArray formatMimeTypes(const char *const *mimeTypes);
  static const SupportedMime *findSupportedMime(const char *mime);
  static const SupportedMime *pickSupportedMime(const char *const *available);
  static QByteArray encodeFormat(IClipboard::Format format, const QByteArray &data);
  static QByteArray decodeFormat(IClipboard::Format format, const QByteArray &bytes);

  /// Encode the absolute paths of received files as \p mime, one of the
  /// Files mimes: a list of file:// URIs, with GNOME's "copy" line first.
  static QByteArray encodeFiles(const char *mime, const std::vector<std::string> &paths);

  /// Decode a list of copied files offered as \p mime into absolute local
  /// paths. Comments, blank lines and URIs that are not local files are
  /// skipped; a "cut" in GNOME's list is treated as a copy.
  static std::vector<std::string> decodeFiles(const char *mime, const QByteArray &bytes);

  static QByteArray readSelectionBytes(XdpSession *session, const char *mime, qint64 maxBytes);

  /// Advertise the cache's formats to the portal selection.
  static void claimOwnership(EiClipboard *cache, XdpSession *session);

  /// Respond to a selection-transfer signal by writing the cache's bytes for
  /// \p mime to the portal-provided fd. Always calls write_done.
  static void serveSelectionTransfer(EiClipboard *cache, XdpSession *session, const char *mime, uint32_t serial);

  /// Read every supported format offered by the portal into the cache.
  /// Returns true if any data was deposited.
  static bool
  readSelectionIntoCache(EiClipboard *cache, XdpSession *session, const char *const *mimeTypes, qint64 maxBytes);

private:
  static QByteArray dibToBmp(const QByteArray &dib);
  static QByteArray bmpToDib(const QByteArray &bmp);
};

} // namespace deskflow
