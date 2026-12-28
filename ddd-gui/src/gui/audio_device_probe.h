/************************************************************************

    audio_device_probe.h

    Asking FFmpeg or fmedia which sound-card inputs exist
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#pragma once

#include <QObject>
#include <QString>
#include <vector>

#include "audio_sync.h"

class QProcess;
class QTimer;

namespace ddd::gui {

// Runs the selected backend's device enumeration asynchronously, so refreshing
// never freezes the window and a missing driver produces a sentence rather
// than a hang. The parse itself is in the Qt-free audio_sync module.
class AudioDeviceProbe : public QObject {
  Q_OBJECT

 public:
  explicit AudioDeviceProbe(QObject* parent = nullptr);
  ~AudioDeviceProbe() override;

  // Starts a fresh probe, cancelling any one still in flight. executable is
  // the resolved path to ffmpeg.exe or fmedia.exe.
  void Start(capture::AudioCaptureBackend backend, const QString& executable);
  bool busy() const;
  void Cancel();

 signals:
  void Started();
  void Finished(capture::AudioCaptureBackend backend,
                const std::vector<ddd::capture::AudioDevice>& devices,
                const QString& error);

 private:
  void OnProcessFinished(int exit_code, int exit_status);
  void OnTimeout();

  QProcess* process_ = nullptr;
  QTimer* timer_ = nullptr;
  capture::AudioCaptureBackend backend_ = capture::AudioCaptureBackend::kFfmpeg;
  bool busy_ = false;
};

}  // namespace ddd::gui
