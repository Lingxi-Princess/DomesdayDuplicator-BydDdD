/************************************************************************

    test_audio_sync_dialog.cpp

    T1 widget tests for the synchronized sound-card settings dialog
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#include <gtest/gtest.h>

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QGroupBox>
#include <QPushButton>
#include <QSettings>
#include <QString>

#include "audio_sync_dialog.h"
#include "capture_settings.h"

namespace ddd::gui {
namespace {

class AudioSyncDialogTest : public ::testing::Test {
 protected:
  void SetUp() override {
    old_ffmpeg_ = qgetenv("BYDDDD_FFMPEG");
    old_fmedia_ = qgetenv("BYDDDD_FMEDIA");
    qputenv("BYDDDD_FFMPEG",
            (QCoreApplication::applicationDirPath() +
             QStringLiteral("/ddd_fake_audio_backend.exe"))
                .toLocal8Bit());
    qunsetenv("BYDDDD_FMEDIA");
    QSettings().clear();
  }
  void TearDown() override {
    if (old_ffmpeg_.isNull()) {
      qunsetenv("BYDDDD_FFMPEG");
    } else {
      qputenv("BYDDDD_FFMPEG", old_ffmpeg_);
    }
    if (old_fmedia_.isNull()) {
      qunsetenv("BYDDDD_FMEDIA");
    } else {
      qputenv("BYDDDD_FMEDIA", old_fmedia_);
    }
    QSettings().clear();
  }
  QByteArray old_ffmpeg_;
  QByteArray old_fmedia_;
};

AudioSyncSettings SampleSettings() {
  AudioSyncSettings settings;
  settings.enabled = true;
  settings.backend = capture::AudioCaptureBackend::kFfmpeg;
  settings.format = capture::AudioCaptureFormat::kWav;
  settings.device = QStringLiteral("Line In (Fake Sound Card)");
  settings.sample_rate_hz = 48000;
  settings.channels = 1;
  return settings;
}

TEST_F(AudioSyncDialogTest, ControlsStartFromTheSavedSettings) {
  const AudioSyncSettings initial = SampleSettings();
  AudioSyncDialog dialog(initial);

  auto* enabled = dialog.findChild<QCheckBox*>(
      QLatin1String(AudioSyncDialog::kEnabledCheckName));
  ASSERT_NE(enabled, nullptr);
  EXPECT_TRUE(enabled->isChecked());

  auto* backend = dialog.findChild<QComboBox*>(
      QLatin1String(AudioSyncDialog::kBackendComboName));
  ASSERT_NE(backend, nullptr);
  EXPECT_EQ(backend->count(), 2);
  EXPECT_EQ(backend->currentData().toInt(),
            static_cast<int>(capture::AudioCaptureBackend::kFfmpeg));
  EXPECT_GE(backend->findData(
                static_cast<int>(capture::AudioCaptureBackend::kFmedia)),
            0);

  auto* device = dialog.findChild<QComboBox*>(
      QLatin1String(AudioSyncDialog::kDeviceComboName));
  ASSERT_NE(device, nullptr);
  EXPECT_TRUE(device->isEditable());
  EXPECT_EQ(device->currentText(), initial.device);

  auto* format = dialog.findChild<QComboBox*>(
      QLatin1String(AudioSyncDialog::kFormatComboName));
  auto* rate = dialog.findChild<QComboBox*>(
      QLatin1String(AudioSyncDialog::kSampleRateComboName));
  auto* channels = dialog.findChild<QComboBox*>(
      QLatin1String(AudioSyncDialog::kChannelsComboName));
  ASSERT_NE(format, nullptr);
  ASSERT_NE(rate, nullptr);
  ASSERT_NE(channels, nullptr);
  EXPECT_EQ(format->currentData().toInt(),
            static_cast<int>(capture::AudioCaptureFormat::kWav));
  EXPECT_EQ(rate->currentData().toInt(), 48000);
  EXPECT_EQ(channels->currentData().toInt(), 1);
  EXPECT_FALSE(dialog.findChild<QGroupBox*>()->isEnabled() == false);

  const AudioSyncSettings returned = dialog.Settings();
  EXPECT_TRUE(returned.enabled);
  EXPECT_EQ(returned.backend, initial.backend);
  EXPECT_EQ(returned.format, initial.format);
  EXPECT_EQ(returned.device, initial.device);
  EXPECT_EQ(returned.sample_rate_hz, 48000);
  EXPECT_EQ(returned.channels, 1);
}

TEST_F(AudioSyncDialogTest, EveryFormatRateAndChannelChoiceReturnsItsValue) {
  AudioSyncDialog dialog(SampleSettings());
  auto* format = dialog.findChild<QComboBox*>(
      QLatin1String(AudioSyncDialog::kFormatComboName));
  auto* rate = dialog.findChild<QComboBox*>(
      QLatin1String(AudioSyncDialog::kSampleRateComboName));
  auto* channels = dialog.findChild<QComboBox*>(
      QLatin1String(AudioSyncDialog::kChannelsComboName));
  ASSERT_NE(format, nullptr);
  ASSERT_NE(rate, nullptr);
  ASSERT_NE(channels, nullptr);

  format->setCurrentIndex(
      format->findData(static_cast<int>(capture::AudioCaptureFormat::kM4a)));
  rate->setCurrentIndex(rate->findData(96000));
  channels->setCurrentIndex(channels->findData(2));
  const AudioSyncSettings returned = dialog.Settings();
  EXPECT_EQ(returned.format, capture::AudioCaptureFormat::kM4a);
  EXPECT_EQ(returned.sample_rate_hz, 96000);
  EXPECT_EQ(returned.channels, 2);

  format->setCurrentIndex(format->findData(
      static_cast<int>(capture::AudioCaptureFormat::kFlac)));
  rate->setCurrentIndex(rate->findData(0));
  channels->setCurrentIndex(channels->findData(0));
  const AudioSyncSettings defaults = dialog.Settings();
  EXPECT_EQ(defaults.format, capture::AudioCaptureFormat::kFlac);
  EXPECT_EQ(defaults.sample_rate_hz, 0);
  EXPECT_EQ(defaults.channels, 0);
}

TEST_F(AudioSyncDialogTest, DisablingStopsRequestsButKeepsTheChosenInput) {
  AudioSyncDialog dialog(SampleSettings());
  auto* enabled = dialog.findChild<QCheckBox*>(
      QLatin1String(AudioSyncDialog::kEnabledCheckName));
  auto* group = dialog.findChild<QGroupBox*>();
  auto* device = dialog.findChild<QComboBox*>(
      QLatin1String(AudioSyncDialog::kDeviceComboName));
  ASSERT_NE(enabled, nullptr);
  ASSERT_NE(group, nullptr);
  ASSERT_NE(device, nullptr);
  EXPECT_TRUE(group->isEnabled());

  enabled->setChecked(false);
  EXPECT_FALSE(group->isEnabled());
  const AudioSyncSettings returned = dialog.Settings();
  EXPECT_FALSE(returned.enabled);
  EXPECT_EQ(returned.device, QStringLiteral("Line In (Fake Sound Card)"));
  EXPECT_EQ(returned.format, capture::AudioCaptureFormat::kWav);

  enabled->setChecked(true);
  EXPECT_TRUE(group->isEnabled());
  EXPECT_TRUE(dialog.Settings().enabled);
  EXPECT_EQ(dialog.Settings().device, QStringLiteral("Line In (Fake Sound Card)"));
}

TEST_F(AudioSyncDialogTest, TheDialogOffersStandardAcceptAndCancelButtons) {
  AudioSyncDialog dialog(SampleSettings());
  auto* buttons = dialog.findChild<QDialogButtonBox*>();
  ASSERT_NE(buttons, nullptr);
  EXPECT_NE(buttons->button(QDialogButtonBox::Ok), nullptr);
  EXPECT_NE(buttons->button(QDialogButtonBox::Cancel), nullptr);
  EXPECT_FALSE(dialog.windowTitle().isEmpty());
  EXPECT_TRUE(dialog.isModal());
}

}  // namespace
}  // namespace ddd::gui
