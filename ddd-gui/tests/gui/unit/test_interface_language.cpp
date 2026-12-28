/************************************************************************

    test_interface_language.cpp

    T1 tests for English / Simplified Chinese selection and embedded catalog
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#include <gtest/gtest.h>

#include <QCoreApplication>
#include <QSettings>
#include <QString>

#include "interface_language.h"

namespace ddd::gui {
namespace {

class InterfaceLanguageTest : public ::testing::Test {
 protected:
  void SetUp() override {
    const ::testing::TestInfo* const info =
        ::testing::UnitTest::GetInstance()->current_test_info();
    QCoreApplication::setOrganizationName(QStringLiteral("BydDdDTest"));
    QCoreApplication::setApplicationName(
        QStringLiteral("ddd-gui-language-%1").arg(QLatin1String(info->name())));
    QSettings().clear();
    InstallUiTranslators(*QCoreApplication::instance(), UiLanguage::kEnglish);
  }
  void TearDown() override {
    InstallUiTranslators(*QCoreApplication::instance(), UiLanguage::kEnglish);
    QSettings().clear();
  }
};

TEST_F(InterfaceLanguageTest, TokensRoundTripAndUnknownTokensAreReported) {
  EXPECT_EQ(UiLanguageToken(UiLanguage::kAuto), QStringLiteral("auto"));
  EXPECT_EQ(UiLanguageToken(UiLanguage::kEnglish), QStringLiteral("en"));
  EXPECT_EQ(UiLanguageToken(UiLanguage::kSimplifiedChinese),
            QStringLiteral("zh_CN"));

  bool recognised = false;
  EXPECT_EQ(UiLanguageFromToken(QStringLiteral("EN"), &recognised),
            UiLanguage::kEnglish);
  EXPECT_TRUE(recognised);
  EXPECT_EQ(UiLanguageFromToken(QStringLiteral("zh-CN"), &recognised),
            UiLanguage::kSimplifiedChinese);
  EXPECT_TRUE(recognised);
  EXPECT_EQ(UiLanguageFromToken(QStringLiteral("auto"), &recognised),
            UiLanguage::kAuto);
  EXPECT_TRUE(recognised);
  EXPECT_EQ(UiLanguageFromToken(QStringLiteral("fr"), &recognised),
            UiLanguage::kAuto);
  EXPECT_FALSE(recognised);
}

TEST_F(InterfaceLanguageTest, TheChoiceSurvivesASettingsRoundTrip) {
  EXPECT_EQ(LoadUiLanguageSetting(), UiLanguage::kAuto);
  SaveUiLanguageSetting(UiLanguage::kSimplifiedChinese);
  EXPECT_EQ(LoadUiLanguageSetting(), UiLanguage::kSimplifiedChinese);
  SaveUiLanguageSetting(UiLanguage::kEnglish);
  EXPECT_EQ(LoadUiLanguageSetting(), UiLanguage::kEnglish);
  SaveUiLanguageSetting(UiLanguage::kAuto);
  EXPECT_EQ(LoadUiLanguageSetting(), UiLanguage::kAuto);
}

TEST_F(InterfaceLanguageTest, ExplicitLanguagesDoNotFollowTheSystemLocale) {
  EXPECT_EQ(ResolveUiLanguage(UiLanguage::kEnglish), UiLanguage::kEnglish);
  EXPECT_EQ(ResolveUiLanguage(UiLanguage::kSimplifiedChinese),
            UiLanguage::kSimplifiedChinese);
  const UiLanguage automatic = ResolveUiLanguage(UiLanguage::kAuto);
  EXPECT_TRUE(automatic == UiLanguage::kEnglish ||
              automatic == UiLanguage::kSimplifiedChinese);
}

TEST_F(InterfaceLanguageTest, EnglishIsTheOriginalUnchangedWording) {
  EXPECT_TRUE(
      InstallUiTranslators(*QCoreApplication::instance(), UiLanguage::kEnglish));
  EXPECT_EQ(QCoreApplication::translate("ddd::gui::CapturePanel",
                                        "Start capture"),
            QStringLiteral("Start capture"));
}

TEST_F(InterfaceLanguageTest, ChineseLoadsBothEmbeddedCatalogsAndTranslatesTheUi) {
  ASSERT_TRUE(InstallUiTranslators(*QCoreApplication::instance(),
                                   UiLanguage::kSimplifiedChinese));

  EXPECT_EQ(QCoreApplication::translate("ddd::gui::CapturePanel",
                                        "Start capture"),
            QString::fromUtf8("开始采集"));
  EXPECT_EQ(QCoreApplication::translate("ddd::gui::AudioSyncDialog",
                                        "Synchronized audio"),
            QString::fromUtf8("同步音频"));
  EXPECT_EQ(QCoreApplication::translate("ddd::gui::MainWindow",
                                        "BydDdD 3.2.0 Enhanced"),
            QString::fromUtf8("BydDdD 3.2.0 增强版"));
  // From the embedded qtbase_zh_CN.qm, proving the Qt standard-button catalog
  // travelled with the application and not just the app's own strings.
  EXPECT_EQ(QCoreApplication::translate("QPlatformTheme", "Cancel"),
            QString::fromUtf8("取消"));
}

TEST_F(InterfaceLanguageTest, SwitchingBackToEnglishRemovesTheChineseCatalog) {
  ASSERT_TRUE(InstallUiTranslators(*QCoreApplication::instance(),
                                   UiLanguage::kSimplifiedChinese));
  EXPECT_NE(QCoreApplication::translate("ddd::gui::CapturePanel",
                                        "Start capture"),
            QStringLiteral("Start capture"));
  EXPECT_TRUE(
      InstallUiTranslators(*QCoreApplication::instance(), UiLanguage::kEnglish));
  EXPECT_EQ(QCoreApplication::translate("ddd::gui::CapturePanel",
                                        "Start capture"),
            QStringLiteral("Start capture"));
}

}  // namespace
}  // namespace ddd::gui
