/************************************************************************

    lds_sink.h

    Writing a capture as packed 10-bit LaserDisc RF samples
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "sample_sink.h"

namespace ddd::capture {

// The 10-bit packed capture sink. Four unsigned converter codes (0..1023) are
// packed into each five-byte group, with no container or header, in the layout
// ld-decode and the original Domesday Duplicator GUI call .lds. Unlike the
// s16 sink this keeps the converter's ten-bit values exactly as they arrived:
// there is no widening to signed 16-bit and therefore no rounding or scale to
// undo.
//
// The format has no room for a partial group. A capture whose final buffer ends
// in one to three samples is padded with mid-scale codes (512) at Finish(), so
// no real sample is dropped. The extra codes are at most three samples long
// and are only ever needed at the end of the stream.
//
// Thread-safety: as ISampleSink — the processing thread writes; the counters
// may be read from elsewhere.
class LdsSink : public ISampleSink {
 public:
  LdsSink();
  ~LdsSink() override;

  // Create the file. Returns false with the reason in LastError().
  bool Open(const std::filesystem::path& file_path);

  const char* Name() const override { return "lds"; }

  bool Write(const uint8_t* wire_data, size_t sample_count) override;
  bool Finish() override;

  uint64_t BytesWritten() const override { return bytes_written_; }
  uint64_t SamplesWritten() const override { return samples_written_; }
  uint64_t SamplesPending() const override { return 0; }

  // Number of mid-scale padding samples appended at Finish(). Zero unless the
  // captured stream did not end on a four-sample boundary.
  uint64_t PaddedSamples() const { return padded_samples_; }

  const std::string& LastError() const override { return last_error_; }

  const std::filesystem::path& file_path() const { return file_path_; }

 private:
  bool FlushPacked();
  void AppendPacked();

  std::ofstream file_;
  std::filesystem::path file_path_;
  std::string last_error_;

  // Four samples make one packed group. A group can straddle two Write() calls
  // even though the device buffer is normally a multiple of four, so it is
  // carried here rather than assumed.
  std::array<uint16_t, 4> pending_{};
  size_t pending_count_ = 0;

  // Packed groups ready for one write. Sized once in Open() and reused on the
  // capture path.
  std::vector<uint8_t> scratch_;
  size_t packed_bytes_ = 0;

  bool finished_ = false;
  uint64_t bytes_written_ = 0;
  uint64_t samples_written_ = 0;
  uint64_t padded_samples_ = 0;
};

}  // namespace ddd::capture
