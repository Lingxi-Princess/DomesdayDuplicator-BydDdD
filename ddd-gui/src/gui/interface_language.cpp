/************************************************************************

    ui_language.cpp

    English and Simplified Chinese interface selection
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#include "interface_language.h"

#include <QCoreApplication>
#include <QLocale>
#include <QSettings>
#include <QTranslator>

// Q_INIT_RESOURCE has to be at global scope: inside a namespace it would look
// for a namespaced symbol that the resource compiler never emits.
static void EnsureTranslationResources() {
  Q_INIT_RESOURCE(ddd_gui_resources);
}

namespace ddd::gui {
namespace {

constexpr const char* kUiLanguageKey = "ui/language";
QTranslator* g_application_translator = nullptr;
QTranslator* g_qt_translator = nullptr;

}  // namespace

QString UiLanguageToken(UiLanguage language) {
  switch (language) {
    case UiLanguage::kEnglish:
      return QStringLiteral("en");
    case UiLanguage::kSimplifiedChinese:
      return QStringLiteral("zh_CN");
    case UiLanguage::kAuto:
      return QStringLiteral("auto");
  }
  return QStringLiteral("auto");
}

UiLanguage UiLanguageFromToken(const QString& token, bool* recognised) {
  QString lower = token.trimmed().toLower();
  lower.replace(QLatin1Char('-'), QLatin1Char('_'));
  if (lower == QLatin1String("en") || lower == QLatin1String("en_us") ||
      lower == QLatin1String("english")) {
    if (recognised != nullptr) {
      *recognised = true;
    }
    return UiLanguage::kEnglish;
  }
  if (lower == QLatin1String("zh") || lower == QLatin1String("zh_cn") ||
      lower == QLatin1String("zh-hans") || lower == QLatin1String("chinese") ||
      lower == QLatin1String("中文")) {
    if (recognised != nullptr) {
      *recognised = true;
    }
    return UiLanguage::kSimplifiedChinese;
  }
  if (lower == QLatin1String("auto") || lower.isEmpty()) {
    if (recognised != nullptr) {
      *recognised = true;
    }
    return UiLanguage::kAuto;
  }
  if (recognised != nullptr) {
    *recognised = false;
  }
  return UiLanguage::kAuto;
}

UiLanguage LoadUiLanguageSetting() {
  const QSettings settings;
  return UiLanguageFromToken(
      settings.value(QLatin1String(kUiLanguageKey), QStringLiteral("auto"))
          .toString());
}

void SaveUiLanguageSetting(UiLanguage language) {
  QSettings settings;
  settings.setValue(QLatin1String(kUiLanguageKey), UiLanguageToken(language));
}

UiLanguage ResolveUiLanguage(UiLanguage choice) {
  if (choice != UiLanguage::kAuto) {
    return choice;
  }
  for (const QString& language : QLocale::system().uiLanguages()) {
    if (language.startsWith(QLatin1String("zh"), Qt::CaseInsensitive)) {
      return UiLanguage::kSimplifiedChinese;
    }
  }
  return UiLanguage::kEnglish;
}

bool InstallUiTranslators(QCoreApplication& application, UiLanguage choice) {
  EnsureTranslationResources();
  if (g_application_translator != nullptr) {
    application.removeTranslator(g_application_translator);
    delete g_application_translator;
    g_application_translator = nullptr;
  }
  if (g_qt_translator != nullptr) {
    application.removeTranslator(g_qt_translator);
    delete g_qt_translator;
    g_qt_translator = nullptr;
  }

  if (ResolveUiLanguage(choice) != UiLanguage::kSimplifiedChinese) {
    return true;
  }

  auto* app = new QTranslator(&application);
  if (!app->load(QStringLiteral(":/i18n/bydddd_zh_CN.qm"))) {
    delete app;
    return false;
  }
  application.installTranslator(app);
  g_application_translator = app;

  auto* qt = new QTranslator(&application);
  if (qt->load(QStringLiteral(":/i18n/qtbase_zh_CN.qm"))) {
    application.installTranslator(qt);
    g_qt_translator = qt;
  } else {
    delete qt;
  }
  return true;
}

}  // namespace ddd::gui
