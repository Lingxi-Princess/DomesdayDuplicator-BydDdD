/************************************************************************

    capture_controller.cpp

    The bridge between the GUI and the capture engine
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 Simon Inns
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#include "capture_controller.h"

#include <QCoreApplication>
#include <QDir>
#include <QDateTime>
#include <QMetaObject>
#include <algorithm>
#include <ctime>
#include <filesystem>
#include <system_error>

#include "capture_failure_presenter.h"
#include "capture_format.h"
#include "audio_sync.h"
#include "audio_tool.h"
#include "capture_metadata.h"
#include "capture_naming.h"
#include "capture_provenance.h"
#include "firmware_version.h"
#include "free_space.h"
#include "gain_choices.h"
#include "log_format.h"
#include "logger.h"
#include "lds_sink.h"
#include "raw_sink.h"
#include "sample_format.h"
#include "sample_sink.h"
#include "statistics_presenter.h"
#include "version.h"
#include "wire_protocol.h"

namespace ddd::gui {
namespace {

QString ToQString(std::string_view text) {
  return QString::fromUtf8(text.data(), static_cast<qsizetype>(text.size()));
}

// How much a running total has moved since a capture started.
//
// The pipeline's counters cover the whole session, and a file's metadata is
// about the file — so what is recorded is the difference. The guard is for a
// counter that has somehow gone backwards, which cannot happen within a run;
// treating the reading as the whole of it is a wrong-but-bounded answer, where
// the subtraction would wrap to something like eighteen quintillion and read as
// a catastrophe.
uint64_t Since(uint64_t now, uint64_t at_start) {
  return now >= at_start ? now - at_start : now;
}

qint64 NowUnixMs() { return QDateTime::currentMSecsSinceEpoch(); }

std::filesystem::path MakeUniqueAudioPath(
    const std::filesystem::path& rf_capture,
    capture::AudioCaptureFormat format) {
  const std::filesystem::path first = capture::AudioOutputPath(rf_capture, format);
  if (!std::filesystem::exists(first)) {
    return first;
  }

  const std::filesystem::path directory = rf_capture.parent_path();
  const std::string rf_suffix =
      capture::MatchedCaptureFileSuffix(rf_capture.string());
  const std::string stem =
      std::filesystem::path(capture::StripCaptureFileSuffix(rf_capture.string()))
          .filename()
          .string();
  if (rf_suffix.empty()) {
    return first;
  }
  for (int number = 1; number < 10'000; ++number) {
    const std::filesystem::path candidate = capture::AudioOutputPath(
        directory / (stem + " (" + std::to_string(number) + ")" + rf_suffix),
        format);
    if (!std::filesystem::exists(candidate)) {
      return candidate;
    }
  }
  return first;
}

}  // namespace

CaptureController::CaptureController(capture::IUsbDevice* device,
                                     capture::ILogger* logger, QObject* parent)
    : QObject(parent),
      device_(device),
      logger_(logger),
      settings_(LoadCaptureSettings()),
      pipeline_(std::make_unique<capture::CapturePipeline>(logger)),
      analysis_(std::make_unique<AnalysisWorker>()),
      audio_session_(std::make_unique<AudioCaptureSession>()) {
  qRegisterMetaType<capture::CaptureStats>();
  qRegisterMetaType<std::vector<capture::DeviceInfo>>();

  stats_timer_.setInterval(kStatsIntervalMilliseconds);
  connect(&stats_timer_, &QTimer::timeout, this, &CaptureController::Tick);

  connect(audio_session_.get(), &AudioCaptureSession::Ready, this,
          &CaptureController::OnAudioReady);
  connect(audio_session_.get(), &AudioCaptureSession::Finished, this,
          &CaptureController::OnAudioFinished);
  connect(audio_session_.get(), &AudioCaptureSession::OutputLine, this,
          [this](const QString& line) {
            if (logger_ == nullptr) {
              return;
            }
            // FFmpeg's progress line is written many times a second. It is not
            // a log event; failures carry the last non-progress lines instead.
            if (line.contains(QStringLiteral("time=")) &&
                line.contains(QStringLiteral("bitrate="))) {
              return;
            }
            logger_->Debug("Audio recorder: " + line.toStdString());
          });
}

CaptureController::~CaptureController() {
  // Order matters. The monitor's thread calls back into this object, so it has
  // to be stopped and joined before anything it might touch is destroyed. The
  // pipeline is torn down after, and its own destructor aborts and joins.
  if (monitor_ != nullptr) {
    monitor_->Stop();
  }
  if (audio_session_ != nullptr) {
    audio_session_->Abort();
  }
  if (analysis_ != nullptr) {
    analysis_->Stop();
  }
  if (pipeline_ != nullptr) {
    pipeline_->Abort();
    pipeline_->Wait();
  }
}

void CaptureController::Start() {
  if (device_ == nullptr) {
    emit Failed(tr("No USB support"),
                tr("The USB subsystem could not be started, so no device can "
                   "be found. Check that libusb is installed."));
    return;
  }

  monitor_ = std::make_unique<capture::DeviceMonitor>(device_, logger_);
  monitor_->Start([this](const std::vector<capture::DeviceInfo>& devices) {
    // This runs on the monitor's thread. Everything past this point is on the
    // GUI thread, which is the whole reason the hop exists: a QWidget touched
    // from another thread is undefined behaviour that usually works.
    QMetaObject::invokeMethod(
        this, [this, devices] { OnDevicesChanged(devices); },
        Qt::QueuedConnection);
  });
}

void CaptureController::SetDeviceMonitorSuspended(bool suspended) {
  // Null-checked because Start() may never have been called, or may have
  // failed, and neither is a reason to refuse an update.
  if (monitor_ != nullptr) {
    monitor_->SetSuspended(suspended);
  }
}

void CaptureController::SetSettings(const CaptureSettings& settings) {
  settings_ = settings;
  SaveCaptureSettings(settings_);
  emit SettingsChanged(settings_);
}

void CaptureController::ApplySessionSettings(const CaptureSettings& settings) {
  settings_ = settings;
  emit SettingsChanged(settings_);
}

void CaptureController::SetDiscProvenance(const capture::DiscProvenance& disc) {
  disc_provenance_ = disc;
}

void CaptureController::SetPlayerIdentity(
    const capture::PlayerIdentity& player) {
  player_identity_ = player;
}

void CaptureController::SetDiscScan(const capture::DiscScan& disc) {
  disc_scan_ = disc;
}

void CaptureController::OnDevicesChanged(
    const std::vector<capture::DeviceInfo>& devices) {
  devices_ = devices;
  CheckFirmware(devices);
  emit DevicesChanged(devices_);
}

void CaptureController::CheckFirmware(
    const std::vector<capture::DeviceInfo>& devices) {
  const capture::DeviceInfo* const selected = capture::SelectDevice(
      devices, settings_.preferred_device_path.toStdString());

  if (selected == nullptr) {
    warned_device_path_.clear();
    warned_device_product_.clear();
    fpga_version_ = capture::FpgaVersion{};
    return;
  }

  const QString path = QString::fromStdString(selected->path);
  const QString product = QString::fromStdString(selected->product_string);
  if (path == warned_device_path_ && product == warned_device_product_) {
    return;
  }
  warned_device_path_ = path;
  warned_device_product_ = product;

  // Read the gateware's identity while the device is being looked at anyway,
  // so the Firmware dialog can show all three versions without opening the
  // device itself. A device that cannot answer leaves this default
  // constructed, which reads as "not known" and is not an error — gateware
  // predating the register interface, or an FPGA that was never configured,
  // both land here and both capture perfectly well.
  fpga_version_ = ReadFpgaVersion(selected->path);

  const capture::FirmwareIdentity firmware =
      capture::DescribeFirmware(selected->product_string);

  // All three still recorded on connect, and this is where the three-way
  // comparison went: into the log, where it is evidence in a bug report, and
  // out of the interface, where it was an accusation. The application and the
  // device come from separate release streams, so a difference between them is
  // the ordinary state of an up-to-date Duplicator rather than something to
  // interrupt anybody over.
  //
  // The device's two commits are here; the application's own is logged once at
  // startup, on a line of its own. Putting it on the end of this one made a
  // line about the device carry a fact about the application, and a reader
  // looking for the build had to know to find it there.
  if (logger_ != nullptr && firmware.NamesCommit()) {
    logger_->Info("Device firmware commit " + firmware.commit);
  }

  if (logger_ != nullptr && fpga_version_.present) {
    logger_->Info("Device gateware commit " +
                  (fpga_version_.commit.empty() ? std::string("unknown")
                                                : fpga_version_.commit) +
                  (fpga_version_.dirty ? " (modified)" : ""));
  }

  if (firmware.ShouldWarn()) {
    emit FirmwareWarning(QString::fromStdString(firmware.message));
  }
}

capture::DeviceBuild CaptureController::CurrentDeviceBuild() const {
  capture::DeviceBuild build;

  const capture::DeviceInfo* const selected = capture::SelectDevice(
      devices_, settings_.preferred_device_path.toStdString());
  if (selected != nullptr) {
    if (const std::optional<std::string> commit =
            capture::ParseFirmwareCommit(selected->product_string);
        commit.has_value()) {
      build.firmware_version = *commit;
    }
  }

  // The gateware's answer as it stood when the device was last looked at. Only
  // where the identity block was actually read: an absent or unconfigured FPGA
  // leaves this default constructed, and a register map of zero recorded from
  // that would be a reading rather than the absence of one.
  if (fpga_version_.present) {
    build.gateware_register_map = fpga_version_.map_version;
    if (!fpga_version_.commit.empty()) {
      // The same "-dirty" convention the application's own stamp uses, so a
      // reader has one rule for all three versions in the document — see
      // DeviceBuild::gateware_version.
      build.gateware_version =
          fpga_version_.commit + (fpga_version_.dirty ? "-dirty" : "");
    }
  }

  return build;
}

capture::FpgaVersion CaptureController::ReadFpgaVersion(
    const std::string& path) {
  if (device_ == nullptr) {
    return {};
  }

  std::vector<uint8_t> identity;
  if (!device_->ReadRegisters(path, capture::kRegisterId,
                              capture::kIdentityLength, identity)) {
    return {};
  }

  return capture::ParseFpgaIdentity(identity);
}

void CaptureController::StartMonitoring() {
  if (monitoring_ || device_ == nullptr) {
    return;
  }

  const std::string path = settings_.preferred_device_path.toStdString();

  // Written before the device is opened for streaming rather than after. The
  // gateware applies it immediately and there is no acknowledgement, so doing
  // it while data is already flowing would put the mode change somewhere
  // unpredictable in the stream.
  if (!device_->WriteRegister(path, capture::kRegisterTestMode,
                              settings_.test_mode ? 1 : 0)) {
    emit Failed(tr("The device could not be configured"),
                tr("The device did not accept the configuration request. It "
                   "may have been unplugged, or another application may be "
                   "using it."));
    return;
  }

  // The sample rate, on the same terms and for the same reason: the gateware
  // applies it immediately and without acknowledgement, so it is settled
  // before any data is flowing rather than somewhere unpredictable in it.
  //
  // Decimation is the device's to do, not this application's. Halving the rate
  // means low-passing the signal at 10 MHz first, or everything above that
  // folds down on top of the signal — and that filter is in the FPGA, where it
  // costs 13% of the logic and no CPU at all.
  if (!device_->WriteRegister(
          path, capture::kRegisterDecimation,
          static_cast<uint8_t>(settings_.decimation_factor))) {
    emit Failed(tr("The sample rate could not be set"),
                tr("The device did not accept the sample-rate request. It may "
                   "have been unplugged, or another application may be using "
                   "it."));
    return;
  }

  // Before the stream is opened, because this is what puts the firmware into
  // its capturing state and the firmware spends that state holding the USB
  // link out of U1/U2. A link that drops into U2 once data is flowing loses
  // samples inside a transfer the host still sees as complete - see
  // kCollectionRequest. Refused rather than ignored: streaming without it is
  // how a capture comes out with a sequence break and no explanation.
  if (!device_->SetCollecting(path, true)) {
    emit Failed(tr("The device could not be told to start"),
                tr("The device did not accept the start request. It may have "
                   "been unplugged, or another application may be using it."));
    return;
  }

  capture::TransferResult opened = capture::TransferResult::kConnectionFailure;
  source_ = device_->OpenSource(path, settings_.UsbOptions(), opened);
  if (source_ == nullptr) {
    device_->SetCollecting(path, false);
    emit Failed(tr("The device could not be opened"),
                QString::fromUtf8(capture::TransferResultDescription(opened)));
    return;
  }

  capture::CapturePipeline::Options options;
  options.queue_size_bytes = settings_.queue_size_bytes;
  options.test_mode = settings_.test_mode;

  // Only the log uses this, and it is why the log's times are right under
  // decimation: a 2:1 capture delivers half as many samples a second, so a
  // count of them stands for twice as long.
  options.sample_rate_hz = settings_.SampleRateHz();

  // Enumerating opens devices and does control transfers on them. Doing that to
  // a device that is streaming would put avoidable traffic on the bus for an
  // answer that is already obvious: data is arriving, so it is plainly still
  // attached.
  //
  // Null-checked because monitoring does not depend on the monitor: Start() may
  // never have been called, or may have failed, and neither is a reason to
  // refuse to stream from a device the caller has named.
  if (monitor_ != nullptr) {
    monitor_->SetSuspended(true);
  }

  if (!pipeline_->Start(source_.get(), std::make_unique<capture::NullSink>(),
                        options)) {
    if (monitor_ != nullptr) {
      monitor_->SetSuspended(false);
    }
    source_.reset();
    device_->SetCollecting(path, false);
    emit Failed(tr("Monitoring could not be started"),
                QString::fromStdString(pipeline_->ResultDetail()));
    return;
  }

  // Started only for the duration of a run. A worker thread polling thirty
  // times a second for snapshots that cannot arrive is nothing measurable, but
  // it is also nothing at all, and a thread that only exists while it has work
  // is one fewer thing to explain in a stack trace.
  analysis_->Start();
  analysis_->SetSource(&pipeline_->snapshots());

  monitoring_ = true;
  stats_timer_.start();
  emit MonitoringChanged(true);
}

void CaptureController::StopMonitoring() {
  if (!monitoring_) {
    return;
  }

  // The RF sink has not been attached yet: a recorder that is still starting
  // belongs to a capture that never became one. Cancel it and discard the empty
  // capture file before putting the stream down.
  if (starting_audio_capture_) {
    CancelPendingAudioCapture(true);
    emit AudioSyncStateChanged(false, tr("Audio capture cancelled."));
  }

  // A capture still running when monitoring stops is finalised by the pipeline
  // on its way out — the sink is finished after both workers have joined. What
  // has to happen here is the bookkeeping: the file is no longer being written
  // to, and the panels have to be told before the run ends rather than after,
  // or a capture that ended with the stream would leave a button saying "stop".
  pipeline_->RequestStop();
}

std::unique_ptr<capture::ISampleSink> CaptureController::OpenCaptureFile() {
  const std::time_t now = std::time(nullptr);

  const QString directory = settings_.ResolvedCaptureDirectory();

  // Created rather than required. A user who types a folder name that does not
  // exist yet means "put it there", and refusing would be a dialog for
  // something the application can simply do.
  QDir().mkpath(directory);

  const int decimation = settings_.decimation_factor;

  // The same call the panel and the automatic capture ask, so that the name on
  // screen and the name on disk cannot disagree. The stem carries whatever the
  // naming fields say as well as whatever was typed — see
  // CaptureSettings::CaptureStem, which is the one place those are combined.
  const capture::CaptureDestination destination =
      capture::ResolveCaptureDestination(
          std::filesystem::path(directory.toStdString()),
          settings_.CaptureStem(now), settings_.test_mode, now,
          settings_.output_format);

  const std::filesystem::path& path = destination.path;

  if (!destination.as_requested) {
    // Never an overwrite — the path was made unique before anything was
    // opened — but it is a different file from the one the user asked for, and
    // a rename nobody was told about is how two captures of the same side end
    // up impossible to tell apart later.
    //
    // The name that was asked for is the stem the naming produced, not the
    // Name field's text: with the naming fields in use those are different
    // things, and a message naming the field would be reporting a collision
    // between two names neither of which is on disk.
    emit CaptureRenamed(QString::fromStdString(settings_.CaptureStem(now)),
                        QString::fromStdString(destination.stem));
  }

  std::unique_ptr<capture::ISampleSink> sink;
  std::string open_error;

  if (settings_.output_format == capture::CaptureOutputFormat::kSigned16Bit) {
    auto raw = std::make_unique<capture::RawSink>();
    if (raw->Open(path)) {
      sink = std::move(raw);
    } else {
      open_error = raw->LastError();
    }
  } else if (settings_.output_format == capture::CaptureOutputFormat::kLds10Bit) {
    auto lds = std::make_unique<capture::LdsSink>();
    if (lds->Open(path)) {
      sink = std::move(lds);
    } else {
      open_error = lds->LastError();
    }
  } else {
    capture::FlacWriter::Options options;
    options.compression_level = settings_.compression_level;
    options.sample_rate_label = capture::FlacSampleRateLabelFor(decimation);

    const capture::DeviceBuild build = CurrentDeviceBuild();

    capture::CaptureProvenance provenance;
    provenance.title = path.filename().string();
    provenance.application_version = std::string(capture::Commit());
    provenance.firmware_version = build.firmware_version;
    provenance.gateware_version = build.gateware_version;
    provenance.test_mode = settings_.test_mode;
    provenance.decimation_factor = decimation;
    provenance.started = now;
    provenance.disc = disc_provenance_;

    // Written only when a declaration was actually made. DescribeFrontEndGain
    // returns a sentence saying nothing has been declared for the undeclared
    // pattern, and putting that in a metadata field would be worse than leaving
    // the field out: it would read as calibration data.
    if (settings_.DeclaredGain().declared()) {
      provenance.front_end_gain =
          DescribeFrontEndGain(settings_.front_end_gain_switches).toStdString();
    }

    options.tags = capture::BuildProvenanceTags(provenance);

    auto flac = std::make_unique<capture::FlacSink>();
    if (flac->Open(path, options)) {
      sink = std::move(flac);
    } else {
      open_error = flac->LastError();
    }
  }

  if (sink == nullptr) {
    const CaptureFailureView view =
        PresentCaptureFailure(capture::TransferResult::kFileCreationError,
                              QString::fromStdString(open_error), QString());
    emit Failed(view.title, view.ToMessage());
    return nullptr;
  }

  capture_path_ = QString::fromStdString(path.string());

  // What the sidecar will say about the setup this capture ran with. Taken now
  // rather than at the end because the player and the disc are cleared by the
  // automatic-capture coupling as soon as its run finishes, which is before the
  // encoder has finished writing this file.
  pending_metadata_ = capture::CaptureMetadata{};
  pending_metadata_.capture_file_name = path.filename().string();
  pending_metadata_.application_version = std::string(capture::Commit());
  pending_metadata_.format =
      settings_.output_format == capture::CaptureOutputFormat::kSigned16Bit
          ? "signed 16-bit"
          : (settings_.output_format == capture::CaptureOutputFormat::kLds10Bit
                 ? "packed 10-bit .lds"
                 : "FLAC");
  pending_metadata_.test_mode = settings_.test_mode;
  pending_metadata_.decimation_factor = decimation;
  pending_metadata_.sample_rate_hz = settings_.SampleRateHz();
  pending_metadata_.started = now;
  pending_metadata_.device = CurrentDeviceBuild();
  pending_metadata_.player = player_identity_;
  pending_metadata_.disc = disc_scan_;
  if (settings_.DeclaredGain().declared()) {
    pending_metadata_.front_end_gain =
        DescribeFrontEndGain(settings_.front_end_gain_switches).toStdString();
  }

  // The device's loss counters as they stand, so that what the sidecar reports
  // is what the device lost while writing this file rather than what it has
  // lost since monitoring began. The signal figures need no equivalent: the
  // engine measures those over a span of their own — see
  // SampleMetrics::BeginCaptureSpan.
  const capture::CaptureStats opening = pipeline_->stats().Read();
  device_overflows_at_start_ = opening.device_overflow_events;
  device_drops_at_start_ = opening.device_dropped_words;

  if (logger_ != nullptr) {
    logger_->Info("Capturing to " + path.string() + " (" + sink->Name() +
                  (decimation == capture::kUndecimatedFactor
                       ? ""
                       : ", " + std::to_string(decimation) + ":1 decimated") +
                  ")");

    // The setup this file was recorded under, in one line, so that a log read
    // afterwards does not have to be cross-referenced against a settings file
    // that has since been changed.
    logger_->Debug(
        "Capture settings: " + pending_metadata_.format + " at " +
        capture::FormatDecimal(
            static_cast<double>(pending_metadata_.sample_rate_hz) / 1.0e6, 3) +
        " Msps, ring " + capture::FormatBytes(settings_.queue_size_bytes) +
        ", test mode " + (settings_.test_mode ? "on" : "off") +
        ", duration limit " +
        (settings_.duration_limit_seconds > 0
             ? capture::FormatDuration(
                   static_cast<double>(settings_.duration_limit_seconds))
             : std::string("none")) +
        ", device buffer already " +
        std::to_string(opening.device_overflow_events) +
        " overflows into the "
        "session");

    // What the volume has, as the time it stands for. A capture that runs out
    // of disk is one of the few failures that is entirely predictable at the
    // moment it starts, and this is the line that makes it predictable
    // afterwards as well.
    const capture::FreeSpace space =
        capture::AvailableSpace(directory.toStdString());
    if (space.known) {
      logger_->Debug(
          "Destination has " + capture::FormatBytes(space.bytes_available) +
          " free, about " +
          capture::FormatDuration(capture::CaptureSecondsRemaining(
              space.bytes_available, settings_.EstimatedBytesPerSecond())) +
          " of capture at this setting");
    } else {
      logger_->Debug(
          "Destination free space could not be read, so nothing can be said "
          "about how long this capture will fit");
    }
  }
  return sink;
}

void CaptureController::StartCapture() {
  if (capturing_ || starting_audio_capture_ || pending_finish_.valid ||
      (audio_session_ != nullptr && audio_session_->IsActive())) {
    return;
  }

  // This capture may have no synchronized audio. Do not leave the previous
  // capture's audio path in the panel or the last sidecar's record in the
  // metadata we are about to open.
  audio_capture_path_.clear();
  pending_finish_ = {};
  pending_metadata_.audio_sync = {};

  // One action rather than two. Someone who has not been monitoring and presses
  // Start capture means "capture", and making them start the stream first would
  // be ceremony.
  if (!monitoring_) {
    StartMonitoring();
    if (!monitoring_) {
      // StartMonitoring has already said why through Failed().
      return;
    }
  }

  std::unique_ptr<capture::ISampleSink> sink = OpenCaptureFile();
  if (sink == nullptr) {
    return;
  }

  low_space_warned_ = false;
  ticks_until_space_check_ = 0;

  if (settings_.audio_sync.enabled) {
    BeginSynchronizedAudio(std::move(sink));
    return;
  }

  pipeline_->AttachSink(std::move(sink));

  capturing_ = true;
  emit CapturingChanged(true, capture_path_);
}

void CaptureController::StopCapture() {
  if (starting_audio_capture_) {
    CancelPendingAudioCapture(true);
    emit AudioSyncStateChanged(false, tr("Audio capture cancelled."));
    return;
  }
  if (!capturing_) {
    return;
  }

  // Detach rather than stop. The stream keeps running and the display keeps
  // moving while the encoder writes out its last frames and patches the header,
  // which is what makes taking several captures from one setup session possible
  // without reopening the device between them.
  pending_sink_change_ = pipeline_->DetachSink();

  capturing_ = false;
  emit CapturingChanged(false, QString());
}

void CaptureController::CollectFinishedCapture(
    const capture::CaptureStats& stats) {
  if (pending_sink_change_ == 0) {
    return;
  }
  if (pipeline_->SinkChangeCount() < pending_sink_change_) {
    return;
  }

  pending_sink_change_ = 0;

  // Read off the retired sink rather than off the statistics, and this is the
  // only place either figure survives: the published statistics report whatever
  // sink is attached now, which by this point is the null one, so both would
  // read zero.
  const std::unique_ptr<capture::ISampleSink> retired =
      pipeline_->TakeRetiredSink();
  const uint64_t bytes = retired != nullptr ? retired->BytesWritten() : 0;
  const uint64_t samples = retired != nullptr ? retired->SamplesWritten() : 0;

  if (!pending_metadata_.audio_sync.requested) {
    FinishCaptureFile(stats, bytes, samples);
    return;
  }

  HoldFinishForAudio(stats, bytes, samples);
}

bool CaptureController::BeginSynchronizedAudio(
    std::unique_ptr<capture::ISampleSink> sink) {
  const AudioSyncSettings& audio = settings_.audio_sync;
  const QString executable = FindAudioTool(audio.backend);

  const auto discard_and_fail = [this, &sink](const QString& title,
                                              const QString& detail) {
    sink.reset();
    if (!capture_path_.isEmpty()) {
      std::error_code ignored;
      std::filesystem::remove(capture_path_.toStdString(), ignored);
      capture_path_.clear();
    }
    pending_metadata_ = {};
    audio_capture_path_.clear();
    starting_audio_capture_ = false;
    audio_session_finished_ = false;
    emit AudioSyncStateChanged(false, detail);
    emit Failed(title, detail);
    return false;
  };

  if (executable.isEmpty()) {
    return discard_and_fail(
        tr("Audio recorder not found"),
        tr("The selected sound-card recorder was not found. Restore the "
           "bundled ffmpeg or fmedia folder beside the application, or choose "
           "another recorder in the audio sync settings."));
  }

  std::string device = audio.device.trimmed().toStdString();
  if (audio.backend == capture::AudioCaptureBackend::kFfmpeg &&
      device.empty()) {
    return discard_and_fail(
        tr("No sound-card input chosen"),
        tr("Open the synchronized-audio settings and choose a sound-card "
           "input, or turn synchronized audio off for this capture."));
  }
  if (audio.backend == capture::AudioCaptureBackend::kFmedia && device.empty()) {
    device = "0";  // fmedia's own default-capture id
  }

  const std::filesystem::path rf_path(capture_path_.toStdString());
  const std::filesystem::path audio_path =
      MakeUniqueAudioPath(rf_path, audio.format);

  capture::AudioCaptureRequest request;
  request.backend = audio.backend;
  request.format = audio.format;
  request.executable =
      capture::AudioPathFromUtf8(executable.toStdString());
  request.device = device;
  request.control_pipe =
      "bydddd_audio_" +
      std::to_string(QCoreApplication::applicationPid()) + "_" +
      std::to_string(NowUnixMs());
  request.sample_rate_hz = audio.sample_rate_hz;
  request.channels = audio.channels;
  request.output_path = audio_path;

  capture::AudioSyncInfo& record = pending_metadata_.audio_sync;
  record = {};
  record.requested = true;
  record.backend = capture::AudioBackendName(audio.backend);
  record.format = capture::AudioFormatName(audio.format);
  record.file_name = capture::AudioPathText(audio_path.filename());
  record.device = device;
  record.sample_rate_hz = static_cast<uint32_t>(std::max(0, audio.sample_rate_hz));
  record.channels = static_cast<uint32_t>(std::max(0, audio.channels));
  record.status = "starting";
  record.launched_unix_ms = NowUnixMs();

  audio_capture_path_ =
      QString::fromStdString(capture::AudioPathText(audio_path));
  pending_audio_rf_sink_ = std::move(sink);
  starting_audio_capture_ = true;
  audio_session_finished_ = false;
  audio_capture_failed_ = false;

  emit AudioSyncStateChanged(
      true, tr("Starting the %1 sound-card recorder…")
                .arg(QString::fromStdString(record.backend)));

  if (!audio_session_->Start(request)) {
    const QString detail = audio_session_->LastError();
    return discard_and_fail(tr("Audio capture could not start"), detail);
  }

  if (logger_ != nullptr) {
    logger_->Info("Synchronized audio: starting " + record.backend +
                  " on device '" + record.device + "' to " +
                  capture::AudioPathText(audio_path));
  }
  return true;
}

void CaptureController::CancelPendingAudioCapture(bool remove_rf_file) {
  if (audio_session_ != nullptr) {
    audio_session_->Abort();
  }
  starting_audio_capture_ = false;
  audio_session_finished_ = false;
  audio_capture_failed_ = false;
  pending_audio_rf_sink_.reset();
  pending_finish_ = {};

  if (remove_rf_file && !capture_path_.isEmpty()) {
    std::error_code ignored;
    std::filesystem::remove(capture_path_.toStdString(), ignored);
  }
  if (remove_rf_file) {
    capture_path_.clear();
    pending_metadata_ = {};
  }
  audio_capture_path_.clear();
}

void CaptureController::OnAudioReady() {
  if (!starting_audio_capture_ || pending_audio_rf_sink_ == nullptr) {
    return;
  }

  starting_audio_capture_ = false;
  audio_session_finished_ = false;
  capture::AudioSyncInfo& record = pending_metadata_.audio_sync;
  record.audio_ready_unix_ms = audio_session_->ready_unix_ms() != 0
                                   ? audio_session_->ready_unix_ms()
                                   : NowUnixMs();
  record.rf_started_unix_ms = NowUnixMs();
  record.started = true;
  record.status = "recording";

  // The audio recorder has already reported that it is recording. Attach the
  // RF sink now so the first RF buffer written follows the recorder's own
  // ready signal rather than the other way round.
  pipeline_->AttachSink(std::move(pending_audio_rf_sink_));
  capturing_ = true;
  emit CapturingChanged(true, capture_path_);
  emit AudioSyncStateChanged(
      true, tr("Audio sync: recording %1").arg(audio_capture_path_));

  if (logger_ != nullptr) {
    logger_->Info("Synchronized audio recorder ready; RF capture started " +
                  std::to_string(record.rf_started_unix_ms -
                                 record.audio_ready_unix_ms) +
                  " ms afterwards");
  }
}

void CaptureController::OnAudioFinished(bool success, int exit_code,
                                        const QString& detail) {
  Q_UNUSED(exit_code);
  capture::AudioSyncInfo& record = pending_metadata_.audio_sync;
  if (!record.requested) {
    return;
  }

  record.finished_unix_ms = audio_session_->finished_unix_ms() != 0
                                ? audio_session_->finished_unix_ms()
                                : NowUnixMs();
  record.completed = success;
  record.detail = detail.toStdString();

  if (starting_audio_capture_) {
    // The recorder never reported ready. No RF sample has been written yet,
    // so this is a start failure rather than a failed capture.
    const QString message =
        tr("The sound-card recorder could not start: %1").arg(detail);
    record.status = "failed";
    record.started = false;
    record.completed = false;
    audio_session_finished_ = true;
    audio_capture_failed_ = true;
    CancelPendingAudioCapture(true);
    emit AudioSyncStateChanged(false, message);
    emit Failed(tr("Audio capture could not start"), message);
    return;
  }

  audio_session_finished_ = true;
  audio_capture_failed_ = !success;

  if (!success) {
    record.status = "failed";
  } else if (capturing_ && pending_sink_change_ == 0) {
    record.status = "stopped_early";
  } else {
    record.status = "captured";
  }

  // The recorder ended on its own while the RF capture was still asking for
  // samples. The two files are now different lengths, so the RF capture is
  // stopped too and the failure is reported instead of calling the pair
  // synchronized. A recorder that stopped after StopCapture is the ordinary
  // path and leaves capturing_ false.
  if (capturing_ && pending_sink_change_ == 0) {
    const QString message =
        success ? tr("The audio recorder stopped before the RF capture did.")
                : tr("The audio recorder stopped unexpectedly: %1").arg(detail);
    if (logger_ != nullptr) {
      logger_->Warning(message.toStdString());
    }
    emit AudioSyncStateChanged(false, message);
    emit Failed(tr("Audio capture stopped"), message);
    StopCapture();
    return;
  }

  const QString quiet_message =
      success ? tr("Synchronized audio saved: %1").arg(audio_capture_path_)
              : tr("Audio recorder failed: %1").arg(detail);
  emit AudioSyncStateChanged(false, quiet_message);

  if (pending_finish_.valid) {
    CompleteHeldFinish();
  }
}

void CaptureController::HoldFinishForAudio(const capture::CaptureStats& stats,
                                           uint64_t bytes, uint64_t samples) {
  pending_finish_ = {true, stats, bytes, samples};

  if (!audio_session_finished_) {
    if (audio_session_->IsRecording()) {
      if (audio_session_->RequestStop()) {
        pending_metadata_.audio_sync.stop_requested_unix_ms =
            audio_session_->stop_requested_unix_ms();
      }
    }
    if (!audio_session_finished_ && audio_session_->IsActive()) {
      // The recorder is still saving its file. OnAudioFinished() completes
      // this finish once it has closed; no GUI timer is tied up in the wait.
      return;
    }
    if (!audio_session_finished_) {
      // Nothing was recording and no Finished() is coming. This should only
      // be reachable after an external kill or a failed start.
      audio_session_finished_ = true;
      audio_capture_failed_ = true;
      pending_metadata_.audio_sync.status = "failed";
      if (pending_metadata_.audio_sync.detail.empty()) {
        pending_metadata_.audio_sync.detail =
            "The audio recorder was not running when RF capture stopped.";
      }
    }
  }
  CompleteHeldFinish();
}

void CaptureController::CompleteHeldFinish() {
  if (!pending_finish_.valid) {
    return;
  }
  const PendingFinish finish = pending_finish_;
  pending_finish_ = {};
  FinishCaptureFile(finish.stats, finish.bytes, finish.samples);
}

void CaptureController::FinishCaptureFile(const capture::CaptureStats& stats,
                                          uint64_t bytes, uint64_t samples) {
  // The length of what was recorded, worked out from the file's own contents
  // rather than from a clock. Samples divided by the rate they were written at
  // is exactly the duration of the recording, where an elapsed time would
  // include the encoder's final flush and, on the path where a run ends by
  // itself, whatever the device took to stop.
  const uint32_t rate = pending_metadata_.sample_rate_hz != 0
                            ? pending_metadata_.sample_rate_hz
                            : settings_.SampleRateHz();
  const double duration_seconds =
      rate == 0 ? 0.0
                : static_cast<double>(samples) / static_cast<double>(rate);

  std::filesystem::path file(capture_path_.toStdString());

  // The duration in the name, where the naming asks for it. Done here because
  // this is the first moment the duration is a fact, and by renaming rather
  // than by having guessed at the start.
  if (settings_.naming.append_duration && duration_seconds > 0.0) {
    const std::string suffix = capture::MatchedCaptureFileSuffix(file.string());
    const std::string base = capture::StripCaptureFileSuffix(file.string());
    const std::filesystem::path wanted(
        capture::AppendDurationToStem(base, duration_seconds) + suffix);

    // Made unique here as well, and for the same reason it was made unique
    // before the file was opened.
    //
    // The uniqueness settled at the open is about the name without the
    // duration, and this is a different name — so a capture that took the same
    // length as an earlier one of the same name arrives at a destination that
    // is already occupied. std::filesystem::rename replaces whatever is there
    // without a word, which would destroy a finished recording to tidy up a
    // file name. That is not a rare shape: it is exactly what a script that
    // captures with a fixed --capture-name and a fixed --duration-limit
    // produces every time it runs.
    const std::filesystem::path renamed =
        capture::MakeUniqueCapturePath(wanted);

    std::error_code error;
    std::filesystem::rename(file, renamed, error);
    if (error) {
      // Reported and then dropped. The recording is complete under the name it
      // already has, and refusing to finish a capture because a rename failed
      // would turn a cosmetic disappointment into a lost session.
      if (logger_ != nullptr) {
        logger_->Warning("The capture could not be renamed to " +
                         renamed.string() + ": " + error.message());
      }
    } else {
      if (renamed != wanted) {
        // The same thing the open says when it happens there, and it has to be
        // said here too: the file is not the one the naming asked for, and
        // nobody watching would otherwise know.
        emit CaptureRenamed(
            QString::fromStdString(
                capture::StripCaptureFileSuffix(wanted.filename().string())),
            QString::fromStdString(
                capture::StripCaptureFileSuffix(renamed.filename().string())));
      }

      file = renamed;
      capture_path_ = QString::fromStdString(file.string());
      pending_metadata_.capture_file_name = file.filename().string();
    }
  }

  WriteMetadataSidecar(file, stats, bytes, samples, duration_seconds);

  if (logger_ != nullptr) {
    logger_->Info("Capture finished: " + file.string() + ", " +
                  std::to_string(bytes) + " bytes");

    // The file's own account, measured across the span it covers rather than
    // across the session it sat in — the same figures the sidecar records, said
    // where somebody debugging will see them without opening it.
    const uint64_t raw_bytes = samples * capture::kBytesPerSample;
    std::string written = "Capture file: " + std::to_string(samples) +
                          " samples over " +
                          capture::FormatDuration(duration_seconds) + ", " +
                          capture::FormatBytes(bytes);
    if (raw_bytes > 0) {
      written += " of " + capture::FormatBytes(raw_bytes) + " that arrived (" +
                 capture::FormatDecimal(100.0 * static_cast<double>(bytes) /
                                            static_cast<double>(raw_bytes),
                                        1) +
                 "%)";
    }
    if (duration_seconds > 0.0) {
      written += ", " +
                 capture::FormatDecimal(
                     static_cast<double>(bytes) / duration_seconds / 1.0e6, 1) +
                 " MB/s to disk";
    }
    logger_->Debug(written);

    if (stats.metrics.capture_sample_count > 0) {
      logger_->Debug("Signal in the file: range " +
                     std::to_string(stats.metrics.capture_minimum_value) + "-" +
                     std::to_string(stats.metrics.capture_maximum_value) +
                     " of 1023, "
                     "RMS " +
                     capture::FormatDecimal(stats.metrics.capture_rms, 1) +
                     ", clipped low " +
                     std::to_string(stats.metrics.capture_clipped_low_count) +
                     " high " +
                     std::to_string(stats.metrics.capture_clipped_high_count));
    }

    // Differences rather than totals, for the reason the sidecar takes
    // differences: the pipeline's counters run for the whole session and what
    // matters here is what this file cost.
    logger_->Debug("While this file was open: device lost " +
                   std::to_string(Since(stats.device_dropped_words,
                                        device_drops_at_start_)) +
                   " samples in " +
                   std::to_string(Since(stats.device_overflow_events,
                                        device_overflows_at_start_)) +
                   " overflows; session peak back pressure " +
                   std::to_string(stats.peak_back_pressure_percent) +
                   "%, session peak ring depth " +
                   std::to_string(stats.peak_slots_in_use) + " of " +
                   std::to_string(stats.slot_count) + " slots");
  }

  emit CaptureFinished(capture_path_, static_cast<quint64>(bytes));
}

void CaptureController::WriteMetadataSidecar(
    const std::filesystem::path& capture_file,
    const capture::CaptureStats& stats, uint64_t bytes, uint64_t samples,
    double duration_seconds) {
  capture::CaptureMetadata metadata = pending_metadata_;

  // The naming fields as they are now rather than as they were at the start.
  // The file's name was settled when it was opened and cannot change, but what
  // is *said* about the disc can: somebody who types a note while watching a
  // capture means it to describe that capture.
  metadata.naming = settings_.naming;
  metadata.finished = std::time(nullptr);

  metadata.outcome.completed = !capture::TransferFailed(stats.result);
  if (!metadata.outcome.completed) {
    metadata.outcome.detail =
        std::string(capture::TransferResultDescription(stats.result));
  }
  metadata.outcome.duration_seconds = duration_seconds;
  metadata.outcome.samples = samples;
  metadata.outcome.bytes = bytes;

  // Differences, because the pipeline's device counters run for the whole
  // session and what belongs in a file's metadata is what the device lost while
  // that file was being written. Nothing about ring depth or back pressure is
  // recorded at all — see CaptureOutcome, where the line between the two is
  // drawn.
  metadata.outcome.device_overflow_events =
      Since(stats.device_overflow_events, device_overflows_at_start_);
  metadata.outcome.device_dropped_words =
      Since(stats.device_dropped_words, device_drops_at_start_);

  // The validator's own word for how it ended, rather than a boolean derived
  // from it — see CaptureOutcome::sequence_check, where the reason "disabled"
  // cannot be folded into "intact" is set out, and why the session-long check
  // is nonetheless a statement about this file.
  metadata.outcome.sequence_check =
      capture::SequenceStateName(stats.sequence_state);

  // Derived rather than copied. The pipeline's flag says the ramp was checked
  // somewhere in the session, which for a file's own metadata is the wrong
  // question: in test mode every buffer is checked, so a test capture with
  // samples in it is a test capture that was checked.
  metadata.outcome.test_pattern_checked = metadata.test_mode && samples > 0;
  metadata.outcome.test_pattern_passed = stats.test_pattern_passed;

  // Measured over the file's own samples by a span the engine opens and closes
  // with the file — not the session-long accumulators the Statistics panel
  // reads. See SampleMetrics::BeginCaptureSpan.
  metadata.signal.known = stats.metrics.capture_sample_count > 0;
  metadata.signal.minimum_value = stats.metrics.capture_minimum_value;
  metadata.signal.maximum_value = stats.metrics.capture_maximum_value;
  metadata.signal.rms = stats.metrics.capture_rms;
  metadata.signal.clipped_low_samples = stats.metrics.capture_clipped_low_count;
  metadata.signal.clipped_high_samples =
      stats.metrics.capture_clipped_high_count;

  const std::filesystem::path sidecar =
      capture::CaptureMetadataPath(capture_file);

  std::string error;
  if (capture::WriteCaptureMetadataFile(sidecar, metadata, error)) {
    if (logger_ != nullptr) {
      logger_->Info("Capture metadata written to " + sidecar.string());
    }
    return;
  }

  // Said, and then let go. The capture is on disk and is complete; a failure to
  // write a text file beside it is worth knowing about and is not a reason to
  // tell somebody their recording went wrong.
  if (logger_ != nullptr) {
    logger_->Warning(error);
  }
  emit MetadataWriteFailed(QString::fromStdString(error));
}

void CaptureController::CheckDurationLimit(const capture::CaptureStats& stats) {
  if (!capturing_ || settings_.duration_limit_seconds <= 0) {
    return;
  }

  // Read every tick rather than latched at the start, so that changing the
  // limit mid-capture takes effect. Unlike the engine settings beside it there
  // is nothing here that cannot be changed under a running stream: this is a
  // number compared against a counter, not a ring that would have to be
  // reallocated.
  //
  // Divided by the decimation, because samples_written counts what reached the
  // file rather than what came off the device: a 2:1 capture puts half as many
  // samples in a file per second of signal, and a limit that ignored that would
  // run for twice as long as it was asked to.
  const uint64_t limit_samples =
      static_cast<uint64_t>(settings_.duration_limit_seconds) *
      capture::kSampleRateHz /
      static_cast<uint64_t>(settings_.decimation_factor);

  if (stats.samples_written < limit_samples) {
    return;
  }

  // Checked here rather than on the processing thread, so the overshoot is
  // bounded by the statistics interval and the buffer in flight — about 50 ms,
  // or 4 MB at the device's rate — rather than being exact. That is the right
  // trade: an exact limit would mean putting a GUI policy decision on the
  // real-time path, and the whole design of this application is that nothing
  // the GUI does can cost a sample.

  // Counted in samples the sink accepted, and a sink only ever receives whole
  // buffers — so the stop lands on a buffer boundary by construction rather
  // than by a timer firing somewhere in the middle of one.
  if (logger_ != nullptr) {
    logger_->Info("Duration limit reached after " +
                  std::to_string(stats.samples_written) + " samples");
  }
  StopCapture();
}

void CaptureController::CheckFreeSpace() {
  if (!capturing_ || low_space_warned_ ||
      settings_.low_space_warning_minutes <= 0) {
    return;
  }

  if (ticks_until_space_check_ > 0) {
    --ticks_until_space_check_;
    return;
  }
  ticks_until_space_check_ = kSpaceCheckIntervalTicks;

  const capture::FreeSpace space = capture::AvailableSpace(
      settings_.ResolvedCaptureDirectory().toStdString());
  if (!space.known) {
    return;
  }

  const double seconds_left = capture::CaptureSecondsRemaining(
      space.bytes_available, settings_.EstimatedBytesPerSecond());
  const double threshold =
      static_cast<double>(settings_.low_space_warning_minutes) * 60.0;
  if (seconds_left >= threshold) {
    return;
  }

  low_space_warned_ = true;

  // A warning, and only a warning. The capture is not stopped and the estimate
  // is an estimate — real RF compresses better than the figure used here, so
  // an application that halted on this prediction would sometimes end a good
  // capture early.
  emit LowSpaceWarning(
      tr("The destination volume has about %1 of capture left. The capture is "
         "still running; free some space or it will stop when the volume "
         "fills.")
          .arg(FormatElapsed(seconds_left)));
}

void CaptureController::Tick() {
  const capture::CaptureStats stats = pipeline_->stats().Read();
  emit StatsUpdated(stats);

  CheckDurationLimit(stats);
  CheckFreeSpace();
  CollectFinishedCapture(stats);

  // The pipeline stops on its own schedule: a requested stop still has to drain
  // the ring and finalise whatever sink is attached. Noticing here rather than
  // waiting for it is what keeps the window responsive while that happens.
  if (monitoring_ && !pipeline_->Running()) {
    FinishRun();
  }
}

void CaptureController::FinishRun() {
  stats_timer_.stop();
  monitoring_ = false;

  // A recorder that never became ready belongs to a capture that never
  // attached an RF sink; cancel it and discard the empty RF file before the
  // run is reported as over.
  if (starting_audio_capture_) {
    CancelPendingAudioCapture(true);
    emit AudioSyncStateChanged(false, tr("Audio capture cancelled."));
  }

  // A capture that was still running when the stream stopped. The pipeline has
  // already finished the sink — it does that after joining both workers,
  // however the run ended — so the file on disk is closed and readable. What is
  // left is to say so, and to say it before the failure below, so that the
  // panels are consistent by the time a message box takes over the event loop.
  const bool was_capturing = capturing_;
  const capture::CaptureStats final_stats = pipeline_->stats().Read();

  if (was_capturing) {
    capturing_ = false;
    emit CapturingChanged(false, QString());
  }
  pending_sink_change_ = 0;

  // First, and before the pipeline is touched: the next run builds a new
  // snapshot publisher, and this is what guarantees nothing is reading the old
  // one when it goes.
  analysis_->Stop();

  // Returns immediately — Running() is already false — and joins the threads.
  pipeline_->Wait();

  const capture::TransferResult result = pipeline_->Result();
  const std::string detail = pipeline_->ResultDetail();

  // Finish() has already been called by the pipeline; this only releases the
  // object.
  source_.reset();

  // After the streaming handle is released, so the request is not a second
  // opener competing with it. This hands U1/U2 back to the USB driver, which
  // the firmware needs for compliance once a capture is no longer relying on
  // the link staying awake. Failure is not reported: the run is already over,
  // the device restores this on reset and disconnect anyway, and a message box
  // about it would arrive on top of whatever ended the capture.
  device_->SetCollecting(settings_.preferred_device_path.toStdString(), false);

  if (monitor_ != nullptr) {
    monitor_->SetSuspended(false);
  }

  emit StatsUpdated(pipeline_->stats().Read());
  emit MonitoringChanged(false);

  if (was_capturing) {
    // The figures come from the statistics rather than from a retired sink,
    // because on this path the sink was never detached: the pipeline finished
    // it on its way out, with the counters still attached to it.
    //
    // The result is taken after the join rather than from the snapshot, so that
    // a run which ended in a failure records the failure rather than whatever
    // had been published a fiftieth of a second before it.
    capture::CaptureStats closing = final_stats;
    closing.result = result;

    if (pending_metadata_.audio_sync.requested) {
      HoldFinishForAudio(closing, final_stats.bytes_written,
                         final_stats.samples_written);
    } else {
      FinishCaptureFile(closing, final_stats.bytes_written,
                        final_stats.samples_written);
    }
  }

  if (capture::TransferFailed(result)) {
    // capture_path_ rather than the path the file was opened under: a capture
    // whose naming asks for the duration has just been renamed, and a message
    // naming the old path would send somebody to a file that is not there.
    const CaptureFailureView view = PresentCaptureFailure(
        result, ToQString(detail), was_capturing ? capture_path_ : QString());
    emit Failed(view.title, view.ToMessage());
  }
}

}  // namespace ddd::gui
