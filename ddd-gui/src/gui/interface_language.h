/************************************************************************

    ui_language.h

    English and Simplified Chinese interface selection
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#pragma once

#include <QString>

class QCoreApplication;
class QTranslator;

namespace ddd::gui {

// What the user chose, which is not always the language in force: kAuto
// resolves from the system UI languages each time the application starts.
enum class UiLanguage {
  kAuto,
  kEnglish,
  kSimplifiedChinese,
};

QString UiLanguageToken(UiLanguage language);
UiLanguage UiLanguageFromToken(const QString& token, bool* recognised = nullptr);

// Stored in QSettings, unlike the theme. A fresh profile follows a Chinese
// Windows desktop and keeps English elsewhere.
UiLanguage LoadUiLanguageSetting();
void SaveUiLanguageSetting(UiLanguage language);

// The concrete language a choice resolves to on this machine.
UiLanguage ResolveUiLanguage(UiLanguage choice);

// Installs the embedded application translation and Qt's own qtbase strings
// into `application`. Returns false if Chinese was requested but its compiled
// translation could not be loaded. Safe to call again: the previous translators
// are removed first.
bool InstallUiTranslators(QCoreApplication& application, UiLanguage choice);

}  // namespace ddd::gui
