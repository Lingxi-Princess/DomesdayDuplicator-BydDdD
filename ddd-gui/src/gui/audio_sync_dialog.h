/************************************************************************

    audio_sync_dialog.h

    Choosing the sound-card recorder and input that follow RF capture
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#pragma once

#include <QDialog>
#include <QString>
#include <vector>

#include "audio_device_probe.h"
#include "capture_settings.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QGroupBox;

namespace ddd::gui {

// Configure synchronized sound-card capture without opening any device until
// an RF capture is actually started. The dialog is not the controller: it
// returns an AudioSyncSettings value for CaptureController to persist and use.
class AudioSyncDialog : public QDialog {
  Q_OBJECT

 public:
  explicit AudioSyncDialog(const AudioSyncSettings& settings,
                           QWidget* parent = nullptr);

  AudioSyncSettings Settings() const;

  static constexpr const char* kEnabledCheckName = "audio_sync_enabled";
  static constexpr const char* kBackendComboName = "audio_sync_backend";
  static constexpr const char* kDeviceComboName = "audio_sync_device";
  static constexpr const char* kRefreshButtonName = "audio_sync_refresh";
  static constexpr const char* kFormatComboName = "audio_sync_format";
  static constexpr const char* kSampleRateComboName = "audio_sync_sample_rate";
  static constexpr const char* kChannelsComboName = "audio_sync_channels";
  static constexpr const char* kToolLabelName = "audio_sync_tool";
  static constexpr const char* kHintLabelName = "audio_sync_hint";

 private:
  void LoadFromSettings();
  void UpdateToolState();
  void UpdateControls();
  void RefreshDevices();
  void OnProbeFinished(capture::AudioCaptureBackend backend,
                       const std::vector<ddd::capture::AudioDevice>& devices,
                       const QString& error);
  void OnAccept();
  QString SelectedDevice() const;
  capture::AudioCaptureBackend SelectedBackend() const;
  capture::AudioCaptureFormat SelectedFormat() const;

  AudioSyncSettings settings_;
  AudioDeviceProbe probe_;
  QString tool_path_;
  QString pending_device_;
  bool loading_ = false;
  bool probe_started_ = false;

  QCheckBox* enabled_ = nullptr;
  QGroupBox* group_ = nullptr;
  QComboBox* backend_ = nullptr;
  QLabel* tool_label_ = nullptr;
  QComboBox* device_ = nullptr;
  QPushButton* refresh_ = nullptr;
  QLabel* hint_label_ = nullptr;
  QComboBox* format_ = nullptr;
  QComboBox* sample_rate_ = nullptr;
  QComboBox* channels_ = nullptr;
};

}  // namespace ddd::gui
