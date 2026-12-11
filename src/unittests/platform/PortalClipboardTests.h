/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "arch/Arch.h"
#include "base/Log.h"

#include <QTest>

class PortalClipboardTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase();
  void filesAreOfferedBeforeText();
  void encodeFiles_gnomeList();
  void encodeFiles_uriList();
  void encodeFiles_noPaths();
  void decodeFiles_gnomeList();
  void decodeFiles_gnomeCutIsCopy();
  void decodeFiles_uriList();
  void decodeFiles_skipsCommentsAndOtherUris();
  void encodeAndDecode_specialCharacters();

private:
  Arch m_arch;
  Log m_log;
};
