/************************************************************************

    test_audio_sync_capture.cpp

    T1 tests for the RF controller's synchronized sound-card lifecycle
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#include <gtest/gtest.h>

#include <QCoreApplication>
#include <QSettings>
#include <QSignalSpy>
#include <QString>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "capture_controller.h"
#include "capture_format.h"
#include "capture_metadata.h"
#include "capture_settings.h"
#include "fake_usb_device.h"
#include "synthetic_source.h"
#include "version.h"

namespace ddd::gui {
namespace {

using namespace std::chrono_literals;

constexpr size_t kTestSlotBytes = size_t{256} << 10;
constexpr size_t kTestSlotCount = 6;

template <typename Predicate>
bool PumpUntil(Predicate predicate, std::chrono::milliseconds limit = 5000ms) {
  const auto deadline = std::chrono::steady_clock::now() + limit;
  while (std::chrono::steady_clock::now() < deadline) {
    if (predicate()) {
      return true;
    }
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents();
    std::this_thread::sleep_for(1ms);
  }
  return predicate();
}

std::string ReadWholeFile(const std::filesystem::path& path) {
  std::ifstream file(path, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(file),
                     std::istreambuf_iterator<char>());
}

class AudioSyncCaptureTest : public ::testing::Test {
 protected:
  void SetUp() override {
    keep_directory_ = !qEnvironmentVariableIsEmpty("BYDDDD_KEEP_REAL_AUDIO");
    old_ffmpeg_ = qgetenv("BYDDDD_FFMPEG");
    old_behavior_ = qgetenv("BYDDDD_FAKE_AUDIO_BEHAVIOR");
    qputenv("BYDDDD_FFMPEG", QByteArray(DDD_FAKE_AUDIO_BACKEND_PATH));
    qunsetenv("BYDDDD_FAKE_AUDIO_BEHAVIOR");

    const ::testing::TestInfo* const info =
        ::testing::UnitTest::GetInstance()->current_test_info();
    QCoreApplication::setOrganizationName(QStringLiteral("BydDdDTest"));
    QCoreApplication::setApplicationName(
        QStringLiteral("ddd-gui-audio-sync-%1").arg(QLatin1String(info->name())));
    QSettings().clear();

    directory_ = std::filesystem::temp_directory_path() /
                 (std::string("ddd-audio-sync-test-") + info->name());
    std::filesystem::remove_all(directory_);
    std::filesystem::create_directories(directory_);

    device_ = std::make_unique<capture::FakeUsbDevice>();
    capture::SyntheticSource::Options options;
    options.slot_size_bytes = kTestSlotBytes;
    options.slot_count = kTestSlotCount;
    device_->SetSourceOptions(options);
    device_->SetSingleDevice("bus-1", capture::DeviceSpeed::kSuper,
                             "Domesday Duplicator (a1b2c3d4)");

    controller_ = std::make_unique<CaptureController>(device_.get(), nullptr);
    CaptureSettings settings = controller_->settings();
    settings.queue_size_bytes = capture::DiskBufferRing::kMinimumQueueSizeBytes;
    settings.preferred_device_path = QStringLiteral("bus-1");
    settings.capture_directory = QString::fromStdString(directory_.string());
    settings.output_format = capture::CaptureOutputFormat::kLds10Bit;
    settings.compression_level = 0;
    settings.audio_sync.enabled = true;
    settings.audio_sync.backend = capture::AudioCaptureBackend::kFfmpeg;
    settings.audio_sync.format = capture::AudioCaptureFormat::kFlac;
    settings.audio_sync.device = QStringLiteral("Line In (Fake Sound Card)");
    settings.audio_sync.sample_rate_hz = 48000;
    settings.audio_sync.channels = 2;
    controller_->SetSettings(settings);
  }

  void TearDown() override {
    controller_.reset();
    device_.reset();
    if (old_ffmpeg_.isNull()) {
      qunsetenv("BYDDDD_FFMPEG");
    } else {
      qputenv("BYDDDD_FFMPEG", old_ffmpeg_);
    }
    if (old_behavior_.isNull()) {
      qunsetenv("BYDDDD_FAKE_AUDIO_BEHAVIOR");
    } else {
      qputenv("BYDDDD_FAKE_AUDIO_BEHAVIOR", old_behavior_);
    }
    std::error_code ignored;
    if (!keep_directory_) {
      std::filesystem::remove_all(directory_, ignored);
    }
    QSettings().clear();
  }

  std::vector<std::filesystem::path> FilesWithExtension(
      const std::string& extension) const {
    std::vector<std::filesystem::path> files;
    for (const auto& entry :
         std::filesystem::directory_iterator(directory_)) {
      if (entry.path().extension() == extension) {
        files.push_back(entry.path());
      }
    }
    return files;
  }

  std::vector<std::filesystem::path> WrittenCaptures() const {
    std::vector<std::filesystem::path> files;
    for (const auto& entry :
         std::filesystem::directory_iterator(directory_)) {
      if (!capture::MatchedCaptureFileSuffix(entry.path().string()).empty()) {
        files.push_back(entry.path());
      }
    }
    return files;
  }

  QByteArray old_ffmpeg_;
  QByteArray old_behavior_;
  std::filesystem::path directory_;
  std::unique_ptr<capture::FakeUsbDevice> device_;
  std::unique_ptr<CaptureController> controller_;
  bool keep_directory_ = false;
};

TEST_F(AudioSyncCaptureTest, LdsRfAndSoundCardAudioStartAndStopAsOneCapture) {
  QSignalSpy capturing(controller_.get(),
                       &CaptureController::CapturingChanged);
  QSignalSpy finished(controller_.get(),
                      &CaptureController::CaptureFinished);
  QSignalSpy audio_state(controller_.get(),
                         &CaptureController::AudioSyncStateChanged);

  controller_->StartCapture();
  EXPECT_TRUE(controller_->monitoring());
  // RF must wait for the recorder's ready marker rather than start ahead of it.
  EXPECT_TRUE(controller_->starting_audio_capture());
  EXPECT_FALSE(controller_->capturing());
  EXPECT_FALSE(controller_->audio_capture_path().isEmpty());

  ASSERT_TRUE(PumpUntil([this] { return controller_->capturing(); }))
      << "the recorder never became ready and RF never attached";
  EXPECT_FALSE(controller_->starting_audio_capture());
  EXPECT_TRUE(controller_->monitoring());
  EXPECT_EQ(capturing.count(), 1);
  EXPECT_TRUE(capturing.front().at(0).toBool());
  EXPECT_TRUE(controller_->capture_path().endsWith(QStringLiteral(".lds")));
  const QString audio_path = controller_->audio_capture_path();
  ASSERT_TRUE(audio_path.endsWith(QStringLiteral(".audio.flac")));

  ASSERT_TRUE(PumpUntil([&] {
    const auto lds = FilesWithExtension(".lds");
    const auto audio = FilesWithExtension(".flac");
    return lds.size() == 1 && audio.size() == 1 &&
           std::filesystem::file_size(lds.front()) > 0 &&
           std::filesystem::file_size(audio.front()) > 0;
  }));

  controller_->StopCapture();
  EXPECT_FALSE(controller_->capturing());
  // Orderly shutdown is asynchronous: finalization waits for the recorder to
  // close its file, and only then reports the RF capture finished.
  ASSERT_TRUE(PumpUntil([&] { return finished.count() == 1; }));
  EXPECT_FALSE(controller_->AudioSyncBusy());

  const auto lds = FilesWithExtension(".lds");
  const auto audio = FilesWithExtension(".flac");
  const auto metadata = FilesWithExtension(".yaml");
  ASSERT_EQ(lds.size(), 1u);
  ASSERT_EQ(audio.size(), 1u);
  ASSERT_EQ(metadata.size(), 1u);
  EXPECT_EQ(QString::fromStdString(audio.front().string()), audio_path);
  EXPECT_EQ(std::filesystem::file_size(lds.front()) % 5, 0u);
  EXPECT_GT(std::filesystem::file_size(lds.front()), 0u);
  EXPECT_GT(std::filesystem::file_size(audio.front()), 0u);

  const std::string yaml = ReadWholeFile(metadata.front());
  EXPECT_NE(yaml.find("\"format\": \"packed 10-bit .lds\""),
            std::string::npos);
  EXPECT_NE(yaml.find("\"audio_sync\":\n"), std::string::npos) << yaml;
  EXPECT_NE(yaml.find("\"backend\": \"ffmpeg\""), std::string::npos);
  EXPECT_NE(yaml.find("\"file\": \"" + audio.front().filename().string() + "\""),
            std::string::npos);
  EXPECT_NE(yaml.find("\"device\": \"Line In (Fake Sound Card)\""),
            std::string::npos);
  EXPECT_NE(yaml.find("\"sample_rate_hz\": 48000"), std::string::npos);
  EXPECT_NE(yaml.find("\"channels\": 2"), std::string::npos);
  EXPECT_NE(yaml.find("\"started\": true"), std::string::npos);
  EXPECT_NE(yaml.find("\"completed\": true"), std::string::npos);
  EXPECT_NE(yaml.find("\"status\": \"captured\""), std::string::npos);
  EXPECT_NE(yaml.find("\"rf_started_after_audio_ready_ms\":"),
            std::string::npos);
  EXPECT_NE(yaml.find("\"stop_requested_unix_ms\":"), std::string::npos);
  EXPECT_NE(yaml.find("\"finished_unix_ms\":"), std::string::npos);

  ASSERT_GE(audio_state.count(), 2);
  EXPECT_TRUE(audio_state.first().at(0).toBool());
  EXPECT_FALSE(audio_state.last().at(0).toBool());

  controller_->StopMonitoring();
  ASSERT_TRUE(PumpUntil([this] { return !controller_->monitoring(); }));
}

TEST_F(AudioSyncCaptureTest, NoSoundCardInputMeansNoEmptyRfFileIsLeftBehind) {
  CaptureSettings settings = controller_->settings();
  settings.audio_sync.device.clear();
  controller_->SetSettings(settings);

  QSignalSpy failed(controller_.get(), &CaptureController::Failed);
  QSignalSpy finished(controller_.get(),
                      &CaptureController::CaptureFinished);
  controller_->StartCapture();

  EXPECT_TRUE(controller_->monitoring());
  EXPECT_FALSE(controller_->capturing());
  EXPECT_FALSE(controller_->starting_audio_capture());
  ASSERT_EQ(failed.count(), 1);
  EXPECT_TRUE(failed.first().at(1).toString().contains(
      QStringLiteral("sound-card")));
  EXPECT_FALSE(controller_->AudioSyncBusy());
  EXPECT_TRUE(WrittenCaptures().empty());
  EXPECT_TRUE(FilesWithExtension(".yaml").empty());
  EXPECT_EQ(finished.count(), 0);

  controller_->StopMonitoring();
  ASSERT_TRUE(PumpUntil([this] { return !controller_->monitoring(); }));
}

TEST_F(AudioSyncCaptureTest, UnicodeCaptureFolderAndNameSurviveTheNewFormats) {
  // Chinese Windows accounts routinely use Chinese folder names. The .lds
  // writer is given a filesystem path, and the capture controller displays it
  // back through Qt, so this path must stay UTF-8 end to end.
  const std::filesystem::path unicode_directory =
      directory_ / std::filesystem::u8path(u8"采集 目录");
  std::filesystem::create_directories(unicode_directory);
  CaptureSettings settings = controller_->settings();
  settings.capture_directory = QString::fromUtf8(
      capture::AudioPathText(unicode_directory).c_str());
  settings.capture_name = QString::fromUtf8("中文名称");
  controller_->SetSettings(settings);

  QSignalSpy finished(controller_.get(),
                      &CaptureController::CaptureFinished);
  controller_->StartCapture();
  ASSERT_TRUE(PumpUntil([this] { return controller_->capturing(); }));
  ASSERT_TRUE(PumpUntil([&] {
    for (const auto& entry :
         std::filesystem::directory_iterator(unicode_directory)) {
      if (entry.path().extension() == ".lds" &&
          std::filesystem::file_size(entry.path()) > 0) {
        return true;
      }
    }
    return false;
  }));
  controller_->StopCapture();
  ASSERT_TRUE(PumpUntil([&] { return finished.count() == 1; }));

  int lds_count = 0;
  for (const auto& entry :
       std::filesystem::directory_iterator(unicode_directory)) {
    const std::string filename = capture::AudioPathText(entry.path().filename());
    EXPECT_NE(filename.find("中文名称"), std::string::npos) << filename;
    if (entry.path().extension() == ".lds") {
      ++lds_count;
      EXPECT_EQ(std::filesystem::file_size(entry.path()) % 5, 0u);
    }
  }
  EXPECT_EQ(lds_count, 1);
  EXPECT_NE(controller_->capture_path().toStdString().find("中文名称"),
            std::string::npos);
  controller_->StopMonitoring();
  ASSERT_TRUE(PumpUntil([this] { return !controller_->monitoring(); }));
}

TEST_F(AudioSyncCaptureTest, ARecorderThatFailsBeforeReadyAbortsTheWholeCapture) {
  qputenv("BYDDDD_FAKE_AUDIO_BEHAVIOR", QByteArray("fail_before_ready"));
  QSignalSpy failed(controller_.get(), &CaptureController::Failed);
  QSignalSpy finished(controller_.get(),
                      &CaptureController::CaptureFinished);
  QSignalSpy capturing(controller_.get(),
                       &CaptureController::CapturingChanged);

  controller_->StartCapture();
  EXPECT_TRUE(controller_->starting_audio_capture());
  ASSERT_TRUE(PumpUntil([&] { return failed.count() == 1; }));

  EXPECT_FALSE(controller_->capturing());
  EXPECT_FALSE(controller_->starting_audio_capture());
  EXPECT_FALSE(controller_->AudioSyncBusy());
  EXPECT_EQ(capturing.count(), 0);
  EXPECT_EQ(finished.count(), 0);
  EXPECT_TRUE(WrittenCaptures().empty());
  EXPECT_TRUE(FilesWithExtension(".yaml").empty());

  controller_->StopMonitoring();
  ASSERT_TRUE(PumpUntil([this] { return !controller_->monitoring(); }));
}

TEST_F(AudioSyncCaptureTest, ARecorderThatStopsEarlyAlsoStopsRfAndMarksThePair) {
  qputenv("BYDDDD_FAKE_AUDIO_BEHAVIOR", QByteArray("stop_early"));
  QSignalSpy failed(controller_.get(), &CaptureController::Failed);
  QSignalSpy finished(controller_.get(),
                      &CaptureController::CaptureFinished);

  controller_->StartCapture();
  ASSERT_TRUE(PumpUntil([this] { return controller_->capturing(); }));
  ASSERT_TRUE(PumpUntil([&] { return finished.count() == 1; }));

  EXPECT_FALSE(controller_->capturing());
  EXPECT_FALSE(controller_->AudioSyncBusy());
  EXPECT_GE(failed.count(), 1);
  const auto metadata = FilesWithExtension(".yaml");
  ASSERT_EQ(metadata.size(), 1u);
  const std::string yaml = ReadWholeFile(metadata.front());
  EXPECT_NE(yaml.find("\"status\": \"stopped_early\""), std::string::npos);
  EXPECT_NE(yaml.find("\"completed\": true"), std::string::npos);

  controller_->StopMonitoring();
  ASSERT_TRUE(PumpUntil([this] { return !controller_->monitoring(); }));
}

// Not part of the always-green suite: it deliberately opens the machine's real
// sound-card input. The packager runs it explicitly with
// BYDDDD_REAL_AUDIO_EXE, BYDDDD_REAL_AUDIO_BACKEND and
// BYDDDD_REAL_AUDIO_DEVICE, which is how both bundled backends were checked
// against the capture controller on this build. Without that setup the test is
// skipped and every other test remains deterministic.
TEST_F(AudioSyncCaptureTest, RealBackendRecordsAlongsideRfWhenRequested) {
  const QString executable = qEnvironmentVariable("BYDDDD_REAL_AUDIO_EXE");
  const QString device = qEnvironmentVariable("BYDDDD_REAL_AUDIO_DEVICE");
  const QString backend_name =
      qEnvironmentVariable("BYDDDD_REAL_AUDIO_BACKEND", "ffmpeg");
  if (executable.isEmpty() || device.isEmpty()) {
    GTEST_SKIP() << "set BYDDDD_REAL_AUDIO_EXE and BYDDDD_REAL_AUDIO_DEVICE";
  }
  const auto backend = capture::AudioBackendFromName(backend_name.toStdString());
  ASSERT_TRUE(backend.has_value()) << backend_name.toStdString();

  if (*backend == capture::AudioCaptureBackend::kFfmpeg) {
    qputenv("BYDDDD_FFMPEG", executable.toLocal8Bit());
  } else {
    qputenv("BYDDDD_FMEDIA", executable.toLocal8Bit());
  }
  CaptureSettings settings = controller_->settings();
  settings.audio_sync.backend = *backend;
  settings.audio_sync.device = device;
  settings.audio_sync.format = capture::AudioCaptureFormat::kFlac;
  settings.audio_sync.sample_rate_hz = 48000;
  settings.audio_sync.channels = 2;
  controller_->SetSettings(settings);

  QSignalSpy finished(controller_.get(),
                      &CaptureController::CaptureFinished);
  QSignalSpy failed(controller_.get(), &CaptureController::Failed);
  controller_->StartCapture();
  ASSERT_TRUE(PumpUntil([this] { return controller_->capturing(); }, 15000ms))
      << "real audio backend did not become ready";
  // Let a few RF buffers and real audio samples flow, pumping the Qt event
  // loop just as the window does while the capture runs.
  PumpUntil([] { return false; }, 900ms);
  controller_->StopCapture();
  ASSERT_TRUE(PumpUntil([&] { return finished.count() == 1; }, 15000ms))
      << (failed.isEmpty() ? "no failure detail"
                           : failed.first().at(1).toString().toStdString());
  EXPECT_FALSE(controller_->AudioSyncBusy());
  EXPECT_EQ(failed.count(), 0);

  const auto metadata = FilesWithExtension(".yaml");
  ASSERT_EQ(metadata.size(), 1u);
  const std::string yaml = ReadWholeFile(metadata.front());
  EXPECT_NE(yaml.find("\"status\": \"captured\""), std::string::npos) << yaml;
  EXPECT_NE(yaml.find("\"completed\": true"), std::string::npos) << yaml;
  EXPECT_NE(yaml.find("\"backend\": \"" + backend_name.toStdString() + "\""),
            std::string::npos);
  const auto audio = FilesWithExtension(".flac");
  ASSERT_EQ(audio.size(), 1u);
  EXPECT_GT(std::filesystem::file_size(audio.front()), 1000u);
  std::cout << "REAL_AUDIO_DIR=" << directory_.string() << "\n";

  controller_->StopMonitoring();
  ASSERT_TRUE(PumpUntil([this] { return !controller_->monitoring(); }));
}

}  // namespace
}  // namespace ddd::gui
