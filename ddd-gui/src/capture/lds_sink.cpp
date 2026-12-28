/************************************************************************

    lds_sink.cpp

    Writing a capture as packed 10-bit LaserDisc RF samples
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#include "lds_sink.h"

#include "lds_format.h"
#include "sample_format.h"

namespace ddd::capture {
namespace {

// Large enough that the per-write overhead disappears, small enough to stay
// in cache. Four-byte groups make this exactly 65,536 captured samples.
constexpr size_t kWriteChunkGroups = 16'384;
constexpr uint16_t kLdsMidScale = 512;

}  // namespace

LdsSink::LdsSink() = default;

LdsSink::~LdsSink() { Finish(); }

bool LdsSink::Open(const std::filesystem::path& file_path) {
  file_path_ = file_path;
  file_.open(file_path, std::ios::out | std::ios::binary | std::ios::trunc);
  if (!file_.is_open()) {
    last_error_ = "LdsSink::Open(): Failed to create the capture file";
    return false;
  }

  bytes_written_ = 0;
  samples_written_ = 0;
  padded_samples_ = 0;
  pending_count_ = 0;
  packed_bytes_ = 0;
  finished_ = false;
  scratch_.resize(kWriteChunkGroups * kLdsBytesPerGroup);
  return true;
}

bool LdsSink::FlushPacked() {
  if (packed_bytes_ == 0) {
    return true;
  }

  file_.write(reinterpret_cast<const char*>(scratch_.data()),
              static_cast<std::streamsize>(packed_bytes_));
  if (!file_.good()) {
    last_error_ = "LdsSink::Write(): Failed to write to the capture file";
    return false;
  }

  bytes_written_ += packed_bytes_;
  packed_bytes_ = 0;
  return true;
}

void LdsSink::AppendPacked() {
  const std::array<uint8_t, kLdsBytesPerGroup> packed =
      PackLdsGroup(pending_);
  for (const uint8_t byte : packed) {
    scratch_[packed_bytes_++] = byte;
  }
  pending_count_ = 0;
}

bool LdsSink::Write(const uint8_t* wire_data, size_t sample_count) {
  if (!file_.is_open()) {
    last_error_ = "LdsSink::Write(): The capture file is not open";
    return false;
  }
  if (finished_) {
    last_error_ = "LdsSink::Write(): The capture file is already finished";
    return false;
  }

  for (size_t index = 0; index < sample_count; ++index) {
    // The wire word is little-endian and carries the converter's ten-bit code
    // in its low ten bits; the marker bits are stripped before a sink sees it.
    const uint8_t* const read_pointer = wire_data + (index * kBytesPerSample);
    const uint16_t value = static_cast<uint16_t>(
        static_cast<uint16_t>(read_pointer[0]) |
        static_cast<uint16_t>(static_cast<uint16_t>(read_pointer[1]) << 8));
    pending_[pending_count_++] = static_cast<uint16_t>(value & 0x3FF);
    ++samples_written_;

    if (pending_count_ == kLdsSamplesPerGroup) {
      AppendPacked();
      if (packed_bytes_ == scratch_.size() && !FlushPacked()) {
        return false;
      }
    }
  }

  return FlushPacked();
}

bool LdsSink::Finish() {
  if (finished_) {
    return last_error_.empty();
  }
  if (!file_.is_open()) {
    return true;
  }

  finished_ = true;

  // Complete the final group without discarding a real sample. Mid-scale is the
  // value a decoder already treats as silence, so the padding does not add an
  // edge to the RF waveform at the end of the file.
  if (pending_count_ > 0) {
    while (pending_count_ < kLdsSamplesPerGroup) {
      pending_[pending_count_++] = kLdsMidScale;
      ++padded_samples_;
    }
    AppendPacked();
  }

  if (!FlushPacked()) {
    return false;
  }

  file_.flush();
  const bool good = file_.good();
  file_.close();
  if (!good) {
    last_error_ = "LdsSink::Finish(): Failed to flush the capture file";
    return false;
  }
  return true;
}

}  // namespace ddd::capture
