/************************************************************************

    audio_sync.cpp

    Sound-card capture commands and device listings for synchronized audio
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#include "audio_sync.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <regex>
#include <sstream>

#include "capture_format.h"

namespace ddd::capture {
namespace {

std::string Trim(std::string text) {
  while (!text.empty() &&
         std::isspace(static_cast<unsigned char>(text.front())) != 0) {
    text.erase(text.begin());
  }
  while (!text.empty() &&
         std::isspace(static_cast<unsigned char>(text.back())) != 0) {
    text.pop_back();
  }
  return text;
}

std::string Lower(std::string text) {
  std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) {
    return static_cast<char>(std::tolower(c));
  });
  return text;
}

std::vector<std::string> SplitLines(const std::string& text) {
  std::vector<std::string> lines;
  std::istringstream stream(text);
  std::string line;
  while (std::getline(stream, line)) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    lines.push_back(std::move(line));
  }
  return lines;
}

}  // namespace

std::string AudioBackendName(AudioCaptureBackend backend) {
  return backend == AudioCaptureBackend::kFmedia ? "fmedia" : "ffmpeg";
}

std::string AudioFormatName(AudioCaptureFormat format) {
  switch (format) {
    case AudioCaptureFormat::kFlac:
      return "flac";
    case AudioCaptureFormat::kWav:
      return "wav";
    case AudioCaptureFormat::kMp3:
      return "mp3";
    case AudioCaptureFormat::kM4a:
      return "m4a";
  }
  return "flac";
}

std::optional<AudioCaptureBackend> AudioBackendFromName(const std::string& name) {
  const std::string lower = Lower(name);
  if (lower == "ffmpeg") {
    return AudioCaptureBackend::kFfmpeg;
  }
  if (lower == "fmedia") {
    return AudioCaptureBackend::kFmedia;
  }
  return std::nullopt;
}

std::optional<AudioCaptureFormat> AudioFormatFromName(const std::string& name) {
  const std::string lower = Lower(name);
  if (lower == "flac") {
    return AudioCaptureFormat::kFlac;
  }
  if (lower == "wav") {
    return AudioCaptureFormat::kWav;
  }
  if (lower == "mp3") {
    return AudioCaptureFormat::kMp3;
  }
  if (lower == "m4a" || lower == "aac") {
    return AudioCaptureFormat::kM4a;
  }
  return std::nullopt;
}

const char* AudioFormatExtension(AudioCaptureFormat format) {
  switch (format) {
    case AudioCaptureFormat::kFlac:
      return "flac";
    case AudioCaptureFormat::kWav:
      return "wav";
    case AudioCaptureFormat::kMp3:
      return "mp3";
    case AudioCaptureFormat::kM4a:
      return "m4a";
  }
  return "flac";
}

std::filesystem::path AudioOutputPath(const std::filesystem::path& rf_capture,
                                      AudioCaptureFormat format) {
  const std::string text = AudioPathText(rf_capture);
  const std::string base = StripCaptureFileSuffix(text);
  return AudioPathFromUtf8(base + ".audio." + AudioFormatExtension(format));
}

std::string AudioPathText(const std::filesystem::path& path) {
  const std::u8string utf8 = path.u8string();
  return std::string(utf8.begin(), utf8.end());
}

std::filesystem::path AudioPathFromUtf8(std::string_view utf8) {
  const std::u8string text(reinterpret_cast<const char8_t*>(utf8.data()),
                           utf8.size());
  return std::filesystem::path(text);
}

std::vector<std::string> BuildAudioRecorderArguments(
    const AudioCaptureRequest& request) {
  std::vector<std::string> arguments;

  if (request.backend == AudioCaptureBackend::kFfmpeg) {
    arguments = {
        "-hide_banner",
        "-loglevel",
        "info",
        "-y",
        "-f",
        "dshow",
        "-i",
        "audio=" + request.device,
    };

    if (request.sample_rate_hz > 0) {
      arguments.emplace_back("-ar");
      arguments.push_back(std::to_string(request.sample_rate_hz));
    }
    if (request.channels > 0) {
      arguments.emplace_back("-ac");
      arguments.push_back(std::to_string(request.channels));
    }

    // An audio-only input is already just one stream; -vn makes the no-video
    // contract explicit and costs nothing.
    arguments.emplace_back("-vn");
    switch (request.format) {
      case AudioCaptureFormat::kFlac:
        arguments.insert(arguments.end(),
                         {"-c:a", "flac", "-compression_level", "8"});
        break;
      case AudioCaptureFormat::kWav:
        arguments.insert(arguments.end(), {"-c:a", "pcm_s16le"});
        break;
      case AudioCaptureFormat::kMp3:
        arguments.insert(arguments.end(),
                         {"-c:a", "libmp3lame", "-q:a", "2"});
        break;
      case AudioCaptureFormat::kM4a:
        arguments.insert(arguments.end(),
                         {"-c:a", "aac", "-b:a", "192k", "-movflags",
                          "+faststart"});
        break;
    }
    arguments.push_back(AudioPathText(request.output_path));
    return arguments;
  }

  // fmedia writes from its recorded source to the encoder selected by the
  // output extension. --globcmd=listen is what makes an orderly stop possible:
  // the controller sends --globcmd=stop on this capture's private pipe, and
  // fmedia updates the header before exiting. Terminating the process would
  // leave the file's container length patchy.
  arguments = {
      "--record",
      "--dev-capture=" + (request.device.empty() ? "0" : request.device),
      "--out=" + AudioPathText(request.output_path),
      "--globcmd=listen",
      "--globcmd.pipe-name=" + request.control_pipe,
  };

  if (request.sample_rate_hz > 0) {
    arguments.push_back("--rate=" + std::to_string(request.sample_rate_hz));
  }
  if (request.channels == 1) {
    arguments.emplace_back("--channels=mono");
  } else if (request.channels == 2) {
    arguments.emplace_back("--channels=stereo");
  }
  return arguments;
}

std::vector<std::string> BuildFmediaStopArguments(
    const AudioCaptureRequest& request) {
  return {AudioPathText(request.executable), "--globcmd=stop",
          "--globcmd.pipe-name=" + request.control_pipe};
}

std::vector<AudioDevice> ParseFfmpegDshowAudioDevices(
    const std::string& listing) {
  std::vector<AudioDevice> devices;
  const std::regex audio_line("\"([^\"]+)\"\\s*\\(audio\\)\\s*$");

  for (const std::string& raw_line : SplitLines(listing)) {
    const std::string line = Trim(raw_line);
    std::smatch match;
    if (!std::regex_search(line, match, audio_line)) {
      continue;
    }

    const std::string name = match[1].str();
    const bool already_present =
        std::any_of(devices.begin(), devices.end(),
                    [&name](const AudioDevice& device) {
                      return device.id == name;
                    });
    if (already_present) {
      continue;
    }

    AudioDevice device;
    device.backend = AudioCaptureBackend::kFfmpeg;
    device.id = name;
    device.name = name;
    devices.push_back(std::move(device));
  }
  return devices;
}

std::vector<AudioDevice> ParseFmediaAudioDevices(const std::string& listing) {
  std::vector<AudioDevice> devices;
  bool in_capture_section = false;
  bool have_current = false;
  AudioDevice current;

  const std::regex device_line("device\\s+#([0-9]+):\\s*(.*)$",
                               std::regex::icase);
  const std::regex format_line(
      "Default Format:\\s*([0-9]+)\\s*channel[s]?,\\s*([0-9]+)\\s*Hz",
      std::regex::icase);

  const auto finish_current = [&devices, &have_current, &current]() {
    if (have_current) {
      devices.push_back(current);
      have_current = false;
    }
  };

  for (const std::string& raw_line : SplitLines(listing)) {
    const std::string line = Trim(raw_line);
    const std::string lower = Lower(line);

    if (lower == "capture:" || lower.rfind("capture:", 0) == 0) {
      finish_current();
      in_capture_section = true;
      continue;
    }
    if (lower == "playback/loopback:" || lower == "playback:") {
      finish_current();
      in_capture_section = false;
      continue;
    }
    if (!in_capture_section) {
      continue;
    }

    std::smatch match;
    if (std::regex_match(line, match, device_line)) {
      finish_current();
      current = AudioDevice{};
      current.backend = AudioCaptureBackend::kFmedia;
      current.id = match[1].str();
      std::string name = Trim(match[2].str());
      const std::string default_suffix = " - Default";
      if (name.size() >= default_suffix.size() &&
          name.compare(name.size() - default_suffix.size(),
                       default_suffix.size(), default_suffix) == 0) {
        current.is_default = true;
        name.erase(name.size() - default_suffix.size());
      }
      current.name = Trim(name);
      have_current = true;
      continue;
    }

    if (have_current && std::regex_search(line, match, format_line)) {
      const std::string channels = match[1].str();
      const std::string rate = match[2].str();
      int parsed_channels = 0;
      int parsed_rate = 0;
      const auto channels_end =
          std::from_chars(channels.data(), channels.data() + channels.size(),
                          parsed_channels);
      const auto rate_end =
          std::from_chars(rate.data(), rate.data() + rate.size(), parsed_rate);
      if (channels_end.ec == std::errc() && rate_end.ec == std::errc()) {
        current.default_channels = parsed_channels;
        current.default_sample_rate_hz = parsed_rate;
      }
    }
  }
  finish_current();
  return devices;
}

}  // namespace ddd::capture
