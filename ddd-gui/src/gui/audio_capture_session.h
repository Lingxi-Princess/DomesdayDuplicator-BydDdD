/************************************************************************

    audio_capture_session.h

    One sound-card recording process, started and stopped under our control
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

#include "audio_sync.h"

class QProcess;
class QTimer;

namespace ddd::gui {

// Owns the one backend process used for a synchronized-audio capture. The RF
// controller starts it before attaching the RF sink and stops it after the RF
// sink has closed. "Ready" means the backend itself reported that it was
// recording: FFmpeg's "Press [q] to stop" banner or fmedia's "Recording..."
// line. That is a process-level anchor, not a shared sample clock, and the
// sidecar records the measured wall-clock offset beside RF.
//
// Stopping is orderly: FFmpeg gets "q\n" on stdin; fmedia gets --globcmd=stop
// on the private named pipe chosen for this capture. If a backend ignores both
// for five seconds it is killed, and the capture is reported as failed rather
// than leaving a recorder running behind the application.
class AudioCaptureSession : public QObject {
  Q_OBJECT

 public:
  enum class State {
    kIdle,
    kStarting,
    kRecording,
    kStopping,
  };

  explicit AudioCaptureSession(QObject* parent = nullptr);
  ~AudioCaptureSession() override;

  // Starts the process and waits only for process creation. Ready() follows
  // when the backend's ready marker is seen. Returns false immediately when
  // the process could not be created; LastError() then says why.
  bool Start(const capture::AudioCaptureRequest& request);

  // Ask the running recorder to finish its file in an orderly way. Returns
  // false if there was nothing recording. Finished() follows asynchronously.
  bool RequestStop();

  // Kill immediately and go idle without emitting Finished(). Used when the
  // application is shutting down or a capture that has not begun is cancelled.
  void Abort();

  State state() const { return state_; }
  bool IsActive() const { return state_ != State::kIdle; }
  bool IsRecording() const { return state_ == State::kRecording; }
  const capture::AudioCaptureRequest& request() const { return request_; }
  QString LastError() const { return last_error_; }
  QStringList RecentOutput() const { return recent_output_; }
  qint64 stop_requested_unix_ms() const { return stop_requested_unix_ms_; }
  qint64 ready_unix_ms() const { return ready_unix_ms_; }
  qint64 finished_unix_ms() const { return finished_unix_ms_; }

 signals:
  void Ready();
  // Emitted exactly once per Start(), unless Abort() was called. `success`
  // means the process exited normally with code zero and left a non-empty
  // file; detail is a user-readable sentence otherwise.
  void Finished(bool success, int exit_code, const QString& detail);
  void OutputLine(const QString& line);

 private:
  void OnReadyRead();
  void OnProcessFinished(int exit_code, int exit_status);
  void OnProcessError(int error);
  void ProcessOutput();
  void HandleLine(const QString& line);
  bool IsReadyLine(const QString& line) const;
  void OnReadyTimeout();
  void OnStopTimeout();
  void FinishProcess(int exit_status);
  QString OutputTail() const;
  void ClearProcessOutput();

  QProcess* process_ = nullptr;
  QProcess* stop_process_ = nullptr;
  QTimer* ready_timer_ = nullptr;
  QTimer* stop_timer_ = nullptr;

  capture::AudioCaptureRequest request_;
  State state_ = State::kIdle;
  QByteArray line_buffer_;
  QStringList recent_output_;
  QString last_error_;
  QString stop_failure_detail_;

  qint64 ready_unix_ms_ = 0;
  qint64 stop_requested_unix_ms_ = 0;
  qint64 finished_unix_ms_ = 0;
  int last_exit_code_ = 0;
  bool saw_error_ = false;
  bool process_finishing_ = false;
};

}  // namespace ddd::gui
