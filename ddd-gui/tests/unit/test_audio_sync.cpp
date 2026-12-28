/************************************************************************

    test_audio_sync.cpp

    Command lines and device listings for sound-card capture
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <vector>

#include "audio_sync.h"
#include "capture_format.h"

namespace ddd::capture {
namespace {

bool Contains(const std::vector<std::string>& values,
              const std::string& wanted) {
  return std::find(values.begin(), values.end(), wanted) != values.end();
}

AudioCaptureRequest FfmpegRequest(AudioCaptureFormat format) {
  AudioCaptureRequest request;
  request.backend = AudioCaptureBackend::kFfmpeg;
  request.format = format;
  request.executable = "C:/bundle/ffmpeg/bin/ffmpeg.exe";
  request.device = "Line In (High Definition Audio Device)";
  request.sample_rate_hz = 48000;
  request.channels = 2;
  request.output_path = "C:/captures/Side 1.audio.flac";
  return request;
}

TEST(AudioSyncTest, NamesRoundTripThroughSettingsTokens) {
  EXPECT_EQ(AudioBackendName(AudioCaptureBackend::kFfmpeg), "ffmpeg");
  EXPECT_EQ(AudioBackendName(AudioCaptureBackend::kFmedia), "fmedia");
  for (const AudioCaptureBackend backend :
       {AudioCaptureBackend::kFfmpeg, AudioCaptureBackend::kFmedia}) {
    EXPECT_EQ(AudioBackendFromName(AudioBackendName(backend)), backend);
  }
  EXPECT_FALSE(AudioBackendFromName("anything-else").has_value());

  for (const AudioCaptureFormat format :
       {AudioCaptureFormat::kFlac, AudioCaptureFormat::kWav,
        AudioCaptureFormat::kMp3, AudioCaptureFormat::kM4a}) {
    EXPECT_EQ(AudioFormatFromName(AudioFormatName(format)), format);
  }
  EXPECT_EQ(AudioFormatFromName("AAC"), AudioCaptureFormat::kM4a);
  EXPECT_FALSE(AudioFormatFromName("ogg").has_value());
}

TEST(AudioSyncTest, TheAudioFileSitsBesideEveryRfFormatWithoutChangingItsStem) {
  EXPECT_EQ(AudioOutputPath("C:/captures/Side 1.lds",
                            AudioCaptureFormat::kFlac)
                .filename()
                .string(),
            "Side 1.audio.flac");
  EXPECT_EQ(AudioOutputPath("C:/captures/Side 1.ddd.flac",
                            AudioCaptureFormat::kWav)
                .filename()
                .string(),
            "Side 1.audio.wav");
  EXPECT_EQ(AudioOutputPath("C:/captures/Side 1.ddd.s16",
                            AudioCaptureFormat::kMp3)
                .filename()
                .string(),
            "Side 1.audio.mp3");
}

TEST(AudioSyncTest, FfmpegRecordsTheChosenDirectShowInputWithNoVideo) {
  const AudioCaptureRequest request = FfmpegRequest(AudioCaptureFormat::kFlac);
  const std::vector<std::string> args = BuildAudioRecorderArguments(request);
  EXPECT_TRUE(Contains(args, "-f"));
  EXPECT_TRUE(Contains(args, "dshow"));
  EXPECT_TRUE(Contains(args, "audio=Line In (High Definition Audio Device)"));
  EXPECT_TRUE(Contains(args, "-ar"));
  EXPECT_TRUE(Contains(args, "48000"));
  EXPECT_TRUE(Contains(args, "-ac"));
  EXPECT_TRUE(Contains(args, "2"));
  EXPECT_TRUE(Contains(args, "-vn"));
  EXPECT_TRUE(Contains(args, "flac"));
  EXPECT_TRUE(Contains(args, "-c:a"));
  EXPECT_EQ(args.back(), "C:/captures/Side 1.audio.flac");
  // FFmpeg is stopped by "q" on stdin, so -nostdin must never be present.
  EXPECT_FALSE(Contains(args, "-nostdin"));
  EXPECT_TRUE(Contains(args, "-y"));
}

TEST(AudioSyncTest, FfmpegChoosesTheEncoderFromTheChosenFormat) {
  const std::vector<std::string> flac =
      BuildAudioRecorderArguments(FfmpegRequest(AudioCaptureFormat::kFlac));
  EXPECT_TRUE(Contains(flac, "flac"));

  const std::vector<std::string> wav =
      BuildAudioRecorderArguments(FfmpegRequest(AudioCaptureFormat::kWav));
  EXPECT_TRUE(Contains(wav, "pcm_s16le"));

  const std::vector<std::string> mp3 =
      BuildAudioRecorderArguments(FfmpegRequest(AudioCaptureFormat::kMp3));
  EXPECT_TRUE(Contains(mp3, "libmp3lame"));
  EXPECT_TRUE(Contains(mp3, "-q:a"));

  const std::vector<std::string> m4a =
      BuildAudioRecorderArguments(FfmpegRequest(AudioCaptureFormat::kM4a));
  EXPECT_TRUE(Contains(m4a, "aac"));
  EXPECT_TRUE(Contains(m4a, "192k"));
  EXPECT_TRUE(Contains(m4a, "+faststart"));
}

TEST(AudioSyncTest, FfmpegLeavesRateAndChannelsAloneWhenNotSpecified) {
  AudioCaptureRequest request = FfmpegRequest(AudioCaptureFormat::kFlac);
  request.sample_rate_hz = 0;
  request.channels = 0;
  const std::vector<std::string> args = BuildAudioRecorderArguments(request);
  EXPECT_FALSE(Contains(args, "-ar"));
  EXPECT_FALSE(Contains(args, "-ac"));
}

TEST(AudioSyncTest, FmediaRecordsByExtensionAndListensOnItsPrivatePipe) {
  AudioCaptureRequest request;
  request.backend = AudioCaptureBackend::kFmedia;
  request.format = AudioCaptureFormat::kWav;
  request.executable = "C:/bundle/fmedia/fmedia.exe";
  request.device = "1";
  request.control_pipe = "bydddd_audio_42";
  request.sample_rate_hz = 96000;
  request.channels = 1;
  request.output_path = "C:/captures/Side 1.audio.wav";

  const std::vector<std::string> args = BuildAudioRecorderArguments(request);
  EXPECT_TRUE(Contains(args, "--record"));
  EXPECT_TRUE(Contains(args, "--dev-capture=1"));
  EXPECT_TRUE(Contains(args, "--out=C:/captures/Side 1.audio.wav"));
  EXPECT_TRUE(Contains(args, "--rate=96000"));
  EXPECT_TRUE(Contains(args, "--channels=mono"));
  EXPECT_TRUE(Contains(args, "--globcmd=listen"));
  EXPECT_TRUE(Contains(args, "--globcmd.pipe-name=bydddd_audio_42"));

  const std::vector<std::string> stop = BuildFmediaStopArguments(request);
  ASSERT_EQ(stop.size(), 3u);
  EXPECT_EQ(stop[0], "C:/bundle/fmedia/fmedia.exe");
  EXPECT_EQ(stop[1], "--globcmd=stop");
  EXPECT_EQ(stop[2], "--globcmd.pipe-name=bydddd_audio_42");
}

TEST(AudioSyncTest, FmediaFallsBackToTheDefaultCaptureWhenNoIdIsSet) {
  AudioCaptureRequest request;
  request.backend = AudioCaptureBackend::kFmedia;
  request.executable = "C:/bundle/fmedia/fmedia.exe";
  request.control_pipe = "pipe";
  request.output_path = "C:/captures/test.audio.flac";
  const std::vector<std::string> args = BuildAudioRecorderArguments(request);
  EXPECT_TRUE(Contains(args, "--dev-capture=0"));
  EXPECT_FALSE(Contains(args, "--channels=mono"));
  EXPECT_FALSE(Contains(args, "--channels=stereo"));
}

TEST(AudioSyncTest, FfmpegDshowListingKeepsOnlyAudioDevicesVerbatim) {
  const std::string listing =
      "[in#0 @ 000001] \"Dazzle DVC100 Video Device\" (video)\r\n"
      "[in#0 @ 000001]   Alternative name \"@device_pnp_xyz\"\r\n"
      "[in#0 @ 000001] \"麦克风 (USB Audio Device)\" (audio)\r\n"
      "[in#0 @ 000001]   Alternative name \"@device_cm_xyz\"\r\n"
      "[in#0 @ 000001] \"Line In (High Definition Audio Device)\" (audio)\r\n"
      "[in#0 @ 000001] \"线路 (Dazzle DVC100 Audio Device)\" (audio)\r\n"
      "[in#0 @ 000001] \"Line In (High Definition Audio Device)\" (audio)\r\n"
      "dummy: Immediate exit requested\r\n";

  const std::vector<AudioDevice> devices =
      ParseFfmpegDshowAudioDevices(listing);
  ASSERT_EQ(devices.size(), 3u);
  EXPECT_EQ(devices[0].id, "麦克风 (USB Audio Device)");
  EXPECT_EQ(devices[1].id, "Line In (High Definition Audio Device)");
  EXPECT_EQ(devices[2].id, "线路 (Dazzle DVC100 Audio Device)");
  for (const AudioDevice& device : devices) {
    EXPECT_EQ(device.backend, AudioCaptureBackend::kFfmpeg);
    EXPECT_EQ(device.id, device.name);
  }
}

TEST(AudioSyncTest, FmediaListingKeepsOnlyTheCaptureSectionAndItsNumbers) {
  const std::string listing =
      "Playback/Loopback:\r\n"
      "device #1: 扬声器 (USB Audio Device) - Default\r\n"
      " Default Format: 2 channel, 48000 Hz\r\n"
      "Capture:\r\n"
      "device #1: Line In (High Definition Audio Device)\r\n"
      " Default Format: 2 channel, 192000 Hz\r\n"
      "device #2: 麦克风 (USB Audio Device) - Default\r\n"
      " Default Format: 1 channel, 48000 Hz\r\n"
      "device #3: 线路 (Dazzle DVC100 Audio Device)\r\n"
      " Default Format: 2 channel, 48000 Hz\r\n";

  const std::vector<AudioDevice> devices = ParseFmediaAudioDevices(listing);
  ASSERT_EQ(devices.size(), 3u);
  EXPECT_EQ(devices[0].id, "1");
  EXPECT_EQ(devices[0].name, "Line In (High Definition Audio Device)");
  EXPECT_FALSE(devices[0].is_default);
  EXPECT_EQ(devices[0].default_channels, 2);
  EXPECT_EQ(devices[0].default_sample_rate_hz, 192000);

  EXPECT_EQ(devices[1].id, "2");
  EXPECT_EQ(devices[1].name, "麦克风 (USB Audio Device)");
  EXPECT_TRUE(devices[1].is_default);
  EXPECT_EQ(devices[1].default_channels, 1);
  EXPECT_EQ(devices[1].default_sample_rate_hz, 48000);

  EXPECT_EQ(devices[2].id, "3");
  EXPECT_EQ(devices[2].name, "线路 (Dazzle DVC100 Audio Device)");
  EXPECT_EQ(devices[2].default_channels, 2);
  EXPECT_EQ(devices[2].default_sample_rate_hz, 48000);
}

TEST(AudioSyncTest, EmptyOrProgressOnlyListingsYieldNoDevices) {
  EXPECT_TRUE(ParseFfmpegDshowAudioDevices("").empty());
  EXPECT_TRUE(ParseFmediaAudioDevices("").empty());
  EXPECT_TRUE(ParseFmediaAudioDevices("Capture:\r\n").empty());
  EXPECT_TRUE(
      ParseFfmpegDshowAudioDevices("\"A Video Camera\" (video)\r\n").empty());
}

}  // namespace
}  // namespace ddd::capture
