/************************************************************************

    test_ui_snapshot.cpp

    Env-gated rendered snapshots for visual verification of the new dialog
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#include <gtest/gtest.h>

#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QPixmap>
#include <QTest>

#include "audio_sync_dialog.h"
#include "about_dialog.h"
#include "interface_language.h"

namespace ddd::gui {
namespace {

TEST(UiSnapshot, RendersTheAudioSyncDialogInChineseWhenRequested) {
  const QString directory =
      qEnvironmentVariable("BYDDDD_UI_SNAPSHOT_DIR");
  if (directory.isEmpty()) {
    GTEST_SKIP() << "set BYDDDD_UI_SNAPSHOT_DIR to write the rendered dialog";
  }
  QDir().mkpath(directory);
  ASSERT_TRUE(InstallUiTranslators(*QCoreApplication::instance(),
                                   UiLanguage::kSimplifiedChinese));

  AudioSyncSettings settings;
  settings.enabled = true;
  settings.backend = capture::AudioCaptureBackend::kFfmpeg;
  settings.format = capture::AudioCaptureFormat::kFlac;
  settings.device = qEnvironmentVariable(
      "BYDDDD_UI_AUDIO_DEVICE", "Line In (High Definition Audio Device)");
  settings.sample_rate_hz = 48000;
  settings.channels = 2;

  AudioSyncDialog dialog(settings);
  dialog.show();
  auto* device = dialog.findChild<QComboBox*>(
      QLatin1String(AudioSyncDialog::kDeviceComboName));
  ASSERT_NE(device, nullptr);
  QElapsedTimer timer;
  timer.start();
  while (device->count() < 2 && timer.elapsed() < 4000) {
    QTest::qWait(50);
  }
  QTest::qWait(100);

  const QString path = QDir(directory).filePath("ui-audio-sync-zh.png");
  EXPECT_TRUE(dialog.grab().save(path, "PNG")) << path.toStdString();
  EXPECT_GE(device->count(), 2) << "FFmpeg device probe did not return inputs";
  dialog.hide();

  InstallUiTranslators(*QCoreApplication::instance(), UiLanguage::kEnglish);
}

TEST(UiSnapshot, RendersTheAboutBoxWithTheAlignedBuildAndFirmwareReference) {
  const QString directory = qEnvironmentVariable("BYDDDD_UI_SNAPSHOT_DIR");
  if (directory.isEmpty()) {
    GTEST_SKIP() << "set BYDDDD_UI_SNAPSHOT_DIR to write the rendered About box";
  }
  QDir().mkpath(directory);
  ASSERT_TRUE(InstallUiTranslators(*QCoreApplication::instance(),
                                   UiLanguage::kSimplifiedChinese));
  AboutDialog dialog;
  dialog.show();
  QTest::qWait(100);
  const QString path = QDir(directory).filePath("ui-about-zh.png");
  EXPECT_TRUE(dialog.grab().save(path, "PNG")) << path.toStdString();
  dialog.hide();
  InstallUiTranslators(*QCoreApplication::instance(), UiLanguage::kEnglish);
}

}  // namespace
}  // namespace ddd::gui
