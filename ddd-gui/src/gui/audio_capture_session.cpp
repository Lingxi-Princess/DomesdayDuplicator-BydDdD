/************************************************************************

    audio_capture_session.cpp

    One sound-card recording process, started and stopped under our control
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#include "audio_capture_session.h"

#include <QDateTime>
#include <QFileInfo>
#include <QProcess>
#include <QTimer>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace ddd::gui {
namespace {

constexpr int kReadyTimeoutMs = 12'000;
constexpr int kStopTimeoutMs = 5'000;
constexpr qsizetype kMaximumLineBuffer = 64 * 1024;
constexpr int kRecentLineLimit = 24;

void HideConsoleWindow(QProcess* process) {
#ifdef Q_OS_WIN
  process->setCreateProcessArgumentsModifier(
      [](QProcess::CreateProcessArguments* args) {
        // The GUI is a Windows-subsystem executable. Starting a console
        // recorder without this opens a black window behind it, and closing
        // that window would kill the recorder.
        args->flags |= CREATE_NO_WINDOW;
      });
#else
  Q_UNUSED(process);
#endif
}

QString QStringFromOutput(const QByteArray& bytes) {
  const QString utf8 = QString::fromUtf8(bytes);
  if (!utf8.contains(QChar::ReplacementCharacter)) {
    return utf8;
  }
  return QString::fromLocal8Bit(bytes);
}

}  // namespace

AudioCaptureSession::AudioCaptureSession(QObject* parent) : QObject(parent) {
  process_ = new QProcess(this);
  process_->setProcessChannelMode(QProcess::MergedChannels);
  process_->setReadChannel(QProcess::StandardOutput);
  HideConsoleWindow(process_);

  ready_timer_ = new QTimer(this);
  ready_timer_->setSingleShot(true);
  ready_timer_->setInterval(kReadyTimeoutMs);
  stop_timer_ = new QTimer(this);
  stop_timer_->setSingleShot(true);
  stop_timer_->setInterval(kStopTimeoutMs);

  connect(process_, &QProcess::readyReadStandardOutput, this,
          [this] { OnReadyRead(); });
  connect(process_,
          qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
          [this](int code, QProcess::ExitStatus status) {
            OnProcessFinished(code, static_cast<int>(status));
          });
  connect(process_, &QProcess::errorOccurred, this,
          [this](QProcess::ProcessError error) {
            OnProcessError(static_cast<int>(error));
          });
  connect(ready_timer_, &QTimer::timeout, this,
          [this] { OnReadyTimeout(); });
  connect(stop_timer_, &QTimer::timeout, this,
          [this] { OnStopTimeout(); });
}

AudioCaptureSession::~AudioCaptureSession() { Abort(); }

void AudioCaptureSession::ClearProcessOutput() {
  line_buffer_.clear();
  recent_output_.clear();
  last_error_.clear();
  stop_failure_detail_.clear();
  saw_error_ = false;
  process_finishing_ = false;
  last_exit_code_ = 0;
}

bool AudioCaptureSession::Start(
    const capture::AudioCaptureRequest& request) {
  if (state_ != State::kIdle) {
    last_error_ = tr("An audio recorder is already running.");
    return false;
  }
  if (request.executable.empty() || !QFileInfo::exists(
                                        QString::fromStdString(
                                            capture::AudioPathText(
                                                request.executable)))) {
    last_error_ = tr("The selected audio recorder executable was not found.");
    return false;
  }

  request_ = request;
  ClearProcessOutput();
  ready_unix_ms_ = 0;
  stop_requested_unix_ms_ = 0;
  finished_unix_ms_ = 0;
  state_ = State::kStarting;

  const QString program =
      QString::fromStdString(capture::AudioPathText(request_.executable));
  QStringList arguments;
  for (const std::string& argument : BuildAudioRecorderArguments(request_)) {
    arguments.append(QString::fromStdString(argument));
  }

  process_->setProgram(program);
  process_->setArguments(arguments);
  process_->setWorkingDirectory(QFileInfo(program).absolutePath());
  process_->start();
  if (!process_->waitForStarted(2500)) {
    last_error_ = tr("The audio recorder could not be started: %1")
                      .arg(process_->errorString());
    state_ = State::kIdle;
    return false;
  }

  ready_timer_->start();
  return true;
}

bool AudioCaptureSession::RequestStop() {
  if (state_ != State::kRecording) {
    return false;
  }

  state_ = State::kStopping;
  stop_requested_unix_ms_ = QDateTime::currentMSecsSinceEpoch();
  stop_timer_->start();

  if (request_.backend == capture::AudioCaptureBackend::kFfmpeg) {
    // FFmpeg reads single-key commands from its standard input. A pipe counts
    // as interactive unless -nostdin was passed (it is not), so "q\n" asks it
    // to finish the output file cleanly.
    process_->write("q\n");
    process_->closeWriteChannel();
    return true;
  }

  // fmedia's interactive "s" needs a console. --globcmd=stop uses its named
  // pipe instead, which works for a hidden process and waits for it to save
  // and close the file before that command returns.
  if (stop_process_ != nullptr) {
    stop_process_->deleteLater();
    stop_process_ = nullptr;
  }
  auto* stop = new QProcess(this);
  stop_process_ = stop;
  stop->setProcessChannelMode(QProcess::MergedChannels);
  HideConsoleWindow(stop);
  const std::vector<std::string> stop_arguments =
      BuildFmediaStopArguments(request_);
  if (!stop_arguments.empty()) {
    stop->setProgram(QString::fromStdString(stop_arguments.front()));
    QStringList args;
    for (size_t i = 1; i < stop_arguments.size(); ++i) {
      args.append(QString::fromStdString(stop_arguments[i]));
    }
    stop->setArguments(args);
    stop->setWorkingDirectory(
        QFileInfo(QString::fromStdString(
                      capture::AudioPathText(request_.executable)))
            .absolutePath());
  }
  connect(stop, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
          [this, stop](int exit_code, QProcess::ExitStatus status) {
            if (exit_code != 0 || status != QProcess::NormalExit) {
              stop_failure_detail_ =
                  QString::fromLocal8Bit(stop->readAllStandardOutput()).trimmed();
            }
            if (stop_process_ == stop) {
              stop_process_ = nullptr;
            }
            stop->deleteLater();
          });
  connect(stop, &QProcess::errorOccurred, this,
          [this, stop](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart) {
              stop_failure_detail_ = stop->errorString();
              if (stop_process_ == stop) {
                stop_process_ = nullptr;
              }
            }
          });
  stop->start();
  return true;
}

void AudioCaptureSession::Abort() {
  if (state_ == State::kIdle) {
    return;
  }
  // Go idle first: the finished signal delivered while waiting below must not
  // be mistaken for a completed capture.
  state_ = State::kIdle;
  ready_timer_->stop();
  stop_timer_->stop();
  if (stop_process_ != nullptr) {
    stop_process_->kill();
    stop_process_->waitForFinished(1000);
    stop_process_->deleteLater();
    stop_process_ = nullptr;
  }
  if (process_->state() != QProcess::NotRunning) {
    process_->kill();
    process_->waitForFinished(2000);
  }
  line_buffer_.clear();
}

void AudioCaptureSession::OnReadyRead() {
  line_buffer_.append(process_->readAllStandardOutput());
  if (line_buffer_.size() > kMaximumLineBuffer) {
    line_buffer_ = line_buffer_.right(4096);
  }
  ProcessOutput();
}

void AudioCaptureSession::ProcessOutput() {
  while (true) {
    int delimiter = -1;
    for (int index = 0; index < line_buffer_.size(); ++index) {
      const char c = line_buffer_.at(index);
      if (c == '\n' || c == '\r') {
        delimiter = index;
        break;
      }
    }
    if (delimiter < 0) {
      return;
    }

    const QByteArray bytes = line_buffer_.left(delimiter);
    line_buffer_.remove(0, delimiter + 1);
    if (bytes.trimmed().isEmpty()) {
      continue;
    }
    HandleLine(QStringFromOutput(bytes).trimmed());
  }
}

void AudioCaptureSession::HandleLine(const QString& line) {
  recent_output_.append(line);
  while (recent_output_.size() > kRecentLineLimit) {
    recent_output_.removeFirst();
  }
  emit OutputLine(line);

  if (state_ == State::kStarting && !process_finishing_ &&
      IsReadyLine(line)) {
    state_ = State::kRecording;
    ready_unix_ms_ = QDateTime::currentMSecsSinceEpoch();
    ready_timer_->stop();
    emit Ready();
  }
}

bool AudioCaptureSession::IsReadyLine(const QString& line) const {
  if (request_.backend == capture::AudioCaptureBackend::kFfmpeg) {
    return line.contains(QStringLiteral("Press [q] to stop"),
                         Qt::CaseInsensitive) ||
           line.startsWith(QStringLiteral("Output #0"));
  }
  return line.contains(QStringLiteral("Recording..."), Qt::CaseInsensitive) &&
         line.contains(QStringLiteral("Source:"), Qt::CaseInsensitive);
}

void AudioCaptureSession::OnReadyTimeout() {
  if (state_ != State::kStarting) {
    return;
  }
  last_error_ = tr("The audio recorder did not report that it was ready "
                   "within %1 seconds.")
                    .arg(kReadyTimeoutMs / 1000);
  // Let the normal finished path report the failure once, rather than emitting
  // a second result here. Setting the error before killing keeps the tail.
  saw_error_ = true;
  process_->kill();
}

void AudioCaptureSession::OnStopTimeout() {
  if (state_ != State::kStopping) {
    return;
  }
  stop_failure_detail_ = tr("The audio recorder did not stop within %1 "
                            "seconds and was ended.")
                             .arg(kStopTimeoutMs / 1000);
  process_->kill();
}

void AudioCaptureSession::OnProcessError(int error) {
  if (state_ == State::kIdle) {
    return;
  }
  if (error == static_cast<int>(QProcess::FailedToStart)) {
    saw_error_ = true;
    last_error_ = process_->errorString();
  }
}

void AudioCaptureSession::OnProcessFinished(int exit_code, int exit_status) {
  if (state_ == State::kIdle) {
    return;
  }
  process_finishing_ = true;
  OnReadyRead();
  // A final marker may have arrived without a trailing newline.
  if (!line_buffer_.trimmed().isEmpty()) {
    const QString tail = QStringFromOutput(line_buffer_).trimmed();
    line_buffer_.clear();
    HandleLine(tail);
  }
  last_exit_code_ = exit_code;
  ready_timer_->stop();
  stop_timer_->stop();
  FinishProcess(exit_status);
}

QString AudioCaptureSession::OutputTail() const {
  QStringList tail;
  for (int index = recent_output_.size() - 1;
       index >= 0 && tail.size() < 3; --index) {
    const QString& line = recent_output_.at(index);
    // The periodic FFmpeg progress line is not a diagnosis.
    if (line.contains(QStringLiteral("time=")) &&
        line.contains(QStringLiteral("bitrate="))) {
      continue;
    }
    tail.prepend(line);
  }
  return tail.join(QStringLiteral(" | "));
}

void AudioCaptureSession::FinishProcess(int exit_status) {
  const State finishing_state = state_;
  finished_unix_ms_ = QDateTime::currentMSecsSinceEpoch();
  state_ = State::kIdle;
  process_finishing_ = false;

  if (stop_process_ != nullptr) {
    stop_process_->deleteLater();
    stop_process_ = nullptr;
  }

  const QFileInfo output(
      QString::fromStdString(capture::AudioPathText(request_.output_path)));
  const bool file_ok = output.exists() && output.isFile() && output.size() > 0;
  const bool clean_exit =
      last_exit_code_ == 0 && !saw_error_ &&
      exit_status == static_cast<int>(QProcess::NormalExit);
  // finish_status is stored below through the normal code path.
  // A recorder that exits cleanly and leaves a usable file is reported as
  // such even when it stopped while the RF capture was still running. The
  // controller turns that into "stopped early" and stops RF; the distinction
  // between an orderly exit and a crash stays visible in the sidecar.
  // A recorder that exits before Ready is still a start failure.
  const bool success =
      finishing_state != State::kStarting && clean_exit && file_ok;

  QString detail;
  if (success && finishing_state == State::kRecording) {
    detail = tr("The audio recorder ended before the RF capture did.");
  } else if (success) {
    detail = tr("Audio recording finished.");
  } else if (finishing_state == State::kStarting) {
    detail = last_error_.isEmpty()
                 ? tr("The audio recorder ended before it was ready (exit "
                      "code %1).")
                       .arg(last_exit_code_)
                 : last_error_;
  } else if (finishing_state == State::kRecording) {
    detail = tr("The audio recorder stopped before the RF capture did (exit "
                "code %1).")
                 .arg(last_exit_code_);
  } else if (!saw_error_ && last_exit_code_ != 0) {
    detail = tr("The audio recorder exited with code %1.")
                 .arg(last_exit_code_);
  } else if (!file_ok) {
    detail = tr("The audio recorder exited but did not leave a usable file.");
  } else if (!last_error_.isEmpty()) {
    detail = last_error_;
  } else {
    detail = tr("The audio recorder did not finish cleanly.");
  }

  if (!stop_failure_detail_.isEmpty()) {
    detail = stop_failure_detail_;
  }
  const QString tail = OutputTail();
  if (!success && !tail.isEmpty()) {
    detail += QStringLiteral(" ") + tail;
  }
  last_error_ = success ? QString() : detail;
  emit Finished(success, last_exit_code_, detail);
}

}  // namespace ddd::gui
