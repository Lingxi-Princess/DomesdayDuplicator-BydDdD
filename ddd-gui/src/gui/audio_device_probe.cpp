/************************************************************************

    audio_device_probe.cpp

    Asking FFmpeg or fmedia which sound-card inputs exist
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#include "audio_device_probe.h"

#include <QFileInfo>
#include <QProcess>
#include <QTimer>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace ddd::gui {
namespace {

constexpr int kProbeTimeoutMs = 12'000;

QString OutputText(const QByteArray& bytes) {
  const QString utf8 = QString::fromUtf8(bytes);
  if (!utf8.contains(QChar::ReplacementCharacter)) {
    return utf8;
  }
  return QString::fromLocal8Bit(bytes);
}

}  // namespace

AudioDeviceProbe::AudioDeviceProbe(QObject* parent) : QObject(parent) {
  process_ = new QProcess(this);
  process_->setProcessChannelMode(QProcess::MergedChannels);
  process_->setReadChannel(QProcess::StandardOutput);
#ifdef Q_OS_WIN
  process_->setCreateProcessArgumentsModifier(
      [](QProcess::CreateProcessArguments* args) {
        args->flags |= CREATE_NO_WINDOW;
      });
#endif
  timer_ = new QTimer(this);
  timer_->setSingleShot(true);
  timer_->setInterval(kProbeTimeoutMs);

  connect(process_,
          qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
          [this](int code, QProcess::ExitStatus status) {
            OnProcessFinished(code, static_cast<int>(status));
          });
  connect(process_, &QProcess::errorOccurred, this,
          [this](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart && busy_) {
              busy_ = false;
              timer_->stop();
              emit Finished(backend_, {},
                            tr("The audio tool could not be started: %1")
                                .arg(process_->errorString()));
            }
          });
  connect(timer_, &QTimer::timeout, this, [this] { OnTimeout(); });
}

AudioDeviceProbe::~AudioDeviceProbe() { Cancel(); }

bool AudioDeviceProbe::busy() const { return busy_; }

void AudioDeviceProbe::Cancel() {
  busy_ = false;
  timer_->stop();
  if (process_->state() != QProcess::NotRunning) {
    process_->kill();
    process_->waitForFinished(1000);
  }
}

void AudioDeviceProbe::Start(capture::AudioCaptureBackend backend,
                             const QString& executable) {
  Cancel();

  if (executable.isEmpty() || !QFileInfo::exists(executable)) {
    emit Finished(backend, {},
                  tr("The selected audio tool was not found. Restore the "
                     "bundled ffmpeg or fmedia folder beside the application."));
    return;
  }

  backend_ = backend;
  busy_ = true;
  QStringList arguments;
  if (backend == capture::AudioCaptureBackend::kFfmpeg) {
    arguments = {QStringLiteral("-hide_banner"),
                 QStringLiteral("-list_devices"),
                 QStringLiteral("true"),
                 QStringLiteral("-f"),
                 QStringLiteral("dshow"),
                 QStringLiteral("-i"),
                 QStringLiteral("dummy")};
  } else {
    arguments = {QStringLiteral("--list-dev")};
  }

  process_->setProgram(executable);
  process_->setArguments(arguments);
  process_->setWorkingDirectory(QFileInfo(executable).absolutePath());
  emit Started();
  process_->start();
  timer_->start();
}

void AudioDeviceProbe::OnTimeout() {
  if (!busy_) {
    return;
  }
  busy_ = false;
  process_->kill();
  process_->waitForFinished(1000);
  emit Finished(backend_, {},
                tr("The audio tool did not answer within %1 seconds.")
                    .arg(kProbeTimeoutMs / 1000));
}

void AudioDeviceProbe::OnProcessFinished(int exit_code, int exit_status) {
  if (!busy_) {
    return;
  }
  Q_UNUSED(exit_status);
  busy_ = false;
  timer_->stop();

  const QByteArray raw = process_->readAllStandardOutput();
  const std::string listing = OutputText(raw).toStdString();

  std::vector<capture::AudioDevice> devices;
  if (backend_ == capture::AudioCaptureBackend::kFfmpeg) {
    devices = capture::ParseFfmpegDshowAudioDevices(listing);
  } else {
    devices = capture::ParseFmediaAudioDevices(listing);
  }

  QString error;
  // ffmpeg -list_devices always exits non-zero after its dummy input fails to
  // open; its listing is still complete. Only a non-zero fmedia exit or an
  // entirely empty listing with an explicit error line is a failure.
  if (devices.empty() && backend_ == capture::AudioCaptureBackend::kFmedia &&
      exit_code != 0) {
    const QString text = OutputText(raw).trimmed();
    error = text.isEmpty()
                ? tr("fmedia could not list audio devices (exit code %1).")
                      .arg(exit_code)
                : text.section(QLatin1Char('\n'), -1).trimmed();
  }
  emit Finished(backend_, devices, error);
}

}  // namespace ddd::gui
