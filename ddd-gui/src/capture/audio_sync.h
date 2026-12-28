/************************************************************************

    audio_sync.h

    Sound-card capture commands and device listings for synchronized audio
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ddd::capture {

// The two command-line recorders this Windows edition can drive. FFmpeg uses
// DirectShow on Windows; fmedia uses WASAPI. Nothing here opens a device or
// starts a process — the GUI layer owns the QProcess — so the command lines and
// listing parsers can be tested without audio hardware.
enum class AudioCaptureBackend {
  kFfmpeg,
  kFmedia,
};

// The containers the synchronized-audio panel offers. Every one is supported
// by both backends. The extension selects the encoder when fmedia records; the
// FFmpeg arguments below name the encoder explicitly.
enum class AudioCaptureFormat {
  kFlac,
  kWav,
  kMp3,
  kM4a,
};

struct AudioDevice {
  AudioCaptureBackend backend = AudioCaptureBackend::kFfmpeg;

  // What the backend expects after its device option: the DirectShow device
  // name for FFmpeg, the numeric capture number for fmedia.
  std::string id;

  // The human-readable name, with fmedia's trailing " - Default" removed.
  std::string name;
  bool is_default = false;
  int default_channels = 0;
  int default_sample_rate_hz = 0;
};

struct AudioCaptureRequest {
  AudioCaptureBackend backend = AudioCaptureBackend::kFfmpeg;
  AudioCaptureFormat format = AudioCaptureFormat::kFlac;

  // Full path to the bundled ffmpeg.exe or fmedia.exe.
  std::filesystem::path executable;

  // DirectShow device name for FFmpeg, numeric capture id for fmedia. fmedia
  // uses "0" for the system default input and 1..N for its --list-dev entries.
  std::string device;

  // fmedia is stopped through its global-command named pipe. This name is
  // chosen by the caller per capture so an unrelated fmedia instance on the
  // machine can neither receive the command nor be affected by it.
  std::string control_pipe;

  // Zero leaves the device's own rate/channels alone. One and two are the only
  // explicit channel counts the interface offers.
  int sample_rate_hz = 0;
  int channels = 0;

  std::filesystem::path output_path;
};

// A stable word for settings, sidecars and logs. Never localised.
std::string AudioBackendName(AudioCaptureBackend backend);
std::string AudioFormatName(AudioCaptureFormat format);
std::optional<AudioCaptureBackend> AudioBackendFromName(const std::string& name);
std::optional<AudioCaptureFormat> AudioFormatFromName(const std::string& name);

// The file extension without its dot: flac, wav, mp3 or m4a.
const char* AudioFormatExtension(AudioCaptureFormat format);

// The audio file that belongs beside an RF capture: the capture stem with
// ".audio" and the chosen format's extension, e.g.
// "Side 1.ddd.lds" -> "Side 1.audio.flac". Collision handling belongs to the
// caller, which can see the filesystem.
std::filesystem::path AudioOutputPath(const std::filesystem::path& rf_capture,
                                      AudioCaptureFormat format);

// UTF-8 text of a path, for passing to the recorder's argv. Qt converts argv
// back to UTF-16 for CreateProcess, so non-ASCII capture folders survive the
// trip through the Qt-free command builder.
std::string AudioPathText(const std::filesystem::path& path);

// The inverse for paths assembled from UTF-8 command or settings text.
std::filesystem::path AudioPathFromUtf8(std::string_view utf8);

// The complete argument vector (without argv[0]) for the recording process.
std::vector<std::string> BuildAudioRecorderArguments(
    const AudioCaptureRequest& request);

// fmedia's graceful stop command, with argv[0] first. The FFmpeg recorder is
// stopped by writing "q\n" to its standard input and has no separate command.
std::vector<std::string> BuildFmediaStopArguments(
    const AudioCaptureRequest& request);

// Parse the complete merged stdout+stderr of `ffmpeg -list_devices true -f dshow
// -i dummy`, keeping the audio devices only. DirectShow device names are
// returned exactly, including non-ASCII text, because that is what must be
// passed back in `-i audio=<name>`.
std::vector<AudioDevice> ParseFfmpegDshowAudioDevices(
    const std::string& listing);

// Parse `fmedia --list-dev`, keeping the Capture section. The parser does not
// add a default entry: the interface prepends one with id "0" so its label can
// be translated and so the choice is visible even on a machine whose backend
// reports no named endpoints.
std::vector<AudioDevice> ParseFmediaAudioDevices(const std::string& listing);

}  // namespace ddd::capture
