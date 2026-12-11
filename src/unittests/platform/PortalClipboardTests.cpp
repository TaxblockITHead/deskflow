/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "PortalClipboardTests.h"

#include "platform/PortalClipboard.h"

using deskflow::PortalClipboard;

namespace {
const char *const kGnome = PortalClipboard::kGnomeCopiedFilesMime;
const char *const kUriList = PortalClipboard::kUriListMime;
} // namespace

void PortalClipboardTests::initTestCase()
{
  m_arch.init();
  m_log.setFilter(LogLevel::Level::Verbose);
}

void PortalClipboardTests::filesAreOfferedBeforeText()
{
  // GNOME Files offers its list, a URI list and the paths as text: the files
  // must win, and both file lists must be recognised
  const char *offered[] = {"text/plain;charset=utf-8", kUriList, kGnome, nullptr};
  const auto *picked = PortalClipboard::pickSupportedMime(offered);
  QVERIFY(picked != nullptr);
  QCOMPARE(picked->format, IClipboard::Format::Files);
  QCOMPARE(PortalClipboard::findSupportedMime(kUriList)->format, IClipboard::Format::Files);
}

void PortalClipboardTests::encodeFiles_gnomeList()
{
  const auto data = PortalClipboard::encodeFiles(kGnome, {"/tmp/a/report.pdf", "/tmp/a/Folder"});
  QCOMPARE(data, QByteArray("copy\nfile:///tmp/a/report.pdf\nfile:///tmp/a/Folder"));
}

void PortalClipboardTests::encodeFiles_uriList()
{
  const auto data = PortalClipboard::encodeFiles(kUriList, {"/tmp/a/report.pdf", "/tmp/a/Folder"});
  QCOMPARE(data, QByteArray("file:///tmp/a/report.pdf\r\nfile:///tmp/a/Folder\r\n"));
}

void PortalClipboardTests::encodeFiles_noPaths()
{
  QVERIFY(PortalClipboard::encodeFiles(kGnome, {}).isEmpty());
  QVERIFY(PortalClipboard::encodeFiles(kUriList, {}).isEmpty());
}

void PortalClipboardTests::decodeFiles_gnomeList()
{
  const auto paths = PortalClipboard::decodeFiles(kGnome, "copy\nfile:///home/u/a.xlsx\nfile:///home/u/Docs\n");
  QCOMPARE(paths, (std::vector<std::string>{"/home/u/a.xlsx", "/home/u/Docs"}));
}

void PortalClipboardTests::decodeFiles_gnomeCutIsCopy()
{
  const auto paths = PortalClipboard::decodeFiles(kGnome, "cut\nfile:///home/u/a.xlsx");
  QCOMPARE(paths, (std::vector<std::string>{"/home/u/a.xlsx"}));
}

void PortalClipboardTests::decodeFiles_uriList()
{
  // CRLF line ends and a trailing null, as some programs send it
  const auto paths =
      PortalClipboard::decodeFiles(kUriList, QByteArray("file:///home/u/a.zip\r\nfile:///home/u/b\r\n\0", 41));
  QCOMPARE(paths, (std::vector<std::string>{"/home/u/a.zip", "/home/u/b"}));
}

void PortalClipboardTests::decodeFiles_skipsCommentsAndOtherUris()
{
  const auto paths = PortalClipboard::decodeFiles(
      kUriList, "# a comment\r\nhttps://example.com/x\r\n\r\nsmb://server/share/y\r\nfile:///home/u/kept.pdf\r\n"
  );
  QCOMPARE(paths, (std::vector<std::string>{"/home/u/kept.pdf"}));
  QVERIFY(PortalClipboard::decodeFiles(kGnome, "").empty());
}

void PortalClipboardTests::encodeAndDecode_specialCharacters()
{
  // spaces, '#', '%' and non-ASCII names must survive the URI encoding
  const std::vector<std::string> original = {
      "/home/u/My Files/Q3 report #2 (100%).pdf", "/home/u/Bilder/Grüße/日本.png"
  };
  for (const char *mime : {kGnome, kUriList}) {
    const auto encoded = PortalClipboard::encodeFiles(mime, original);
    QVERIFY(!encoded.contains(' '));
    QCOMPARE(PortalClipboard::decodeFiles(mime, encoded), original);
  }
}

QTEST_MAIN(PortalClipboardTests)
