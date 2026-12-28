/************************************************************************

    test_lds_round_trip.cpp

    The packed 10-bit .lds writer and reader, and the bit layout they share
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <vector>

#include "capture_format.h"
#include "capture_reader.h"
#include "lds_format.h"
#include "lds_sink.h"
#include "sample_format.h"

namespace ddd::capture {
namespace {

class TemporaryFile {
 public:
  explicit TemporaryFile(const std::string& suffix) {
    static int counter = 0;
    path_ = std::filesystem::temp_directory_path() /
            ("ddd-lds-test-" + std::to_string(++counter) + suffix);
    std::error_code ignored;
    std::filesystem::remove(path_, ignored);
  }
  ~TemporaryFile() {
    std::error_code ignored;
    std::filesystem::remove(path_, ignored);
  }
  const std::filesystem::path& path() const { return path_; }

 private:
  std::filesystem::path path_;
};

std::vector<uint8_t> ToWire(const std::vector<uint16_t>& samples) {
  std::vector<uint8_t> wire;
  wire.reserve(samples.size() * 2);
  for (const uint16_t value : samples) {
    wire.push_back(static_cast<uint8_t>(value & 0xFF));
    wire.push_back(static_cast<uint8_t>((value >> 8) & 0xFF));
  }
  return wire;
}

std::vector<uint16_t> ReadEverything(CaptureReader& reader,
                                     size_t chunk = 1024) {
  std::vector<uint16_t> all;
  std::vector<uint16_t> buffer;
  bool end = false;
  while (!end) {
    EXPECT_TRUE(reader.Read(buffer, chunk, end)) << reader.LastError();
    all.insert(all.end(), buffer.begin(), buffer.end());
  }
  return all;
}

TEST(LdsFormatTest, ThePackingIsTheDocumentedFourSamplesInFiveBytes) {
  const std::array<uint16_t, 4> samples = {1, 2, 3, 4};
  const std::array<uint8_t, 5> packed = PackLdsGroup(samples);
  EXPECT_EQ(packed, (std::array<uint8_t, 5>{0, 64, 32, 12, 4}));
  EXPECT_EQ(UnpackLdsGroup(packed.data()), samples);

  EXPECT_EQ(PackLdsGroup({0, 0, 0, 0}), (std::array<uint8_t, 5>{0, 0, 0, 0, 0}));
  EXPECT_EQ(PackLdsGroup({1023, 1023, 1023, 1023}),
            (std::array<uint8_t, 5>{255, 255, 255, 255, 255}));
}

TEST(LdsFormatTest, EveryTenBitValueSurvivesBothDirections) {
  for (uint16_t value = 0; value <= 1023; ++value) {
    const std::array<uint16_t, 4> samples = {value,
                                             static_cast<uint16_t>(1023 - value),
                                             value, 512};
    EXPECT_EQ(UnpackLdsGroup(PackLdsGroup(samples).data()), samples)
        << "value " << value;
  }
}

TEST(LdsSinkTest, WhatItWritesIsWhatTheReaderReadsBack) {
  TemporaryFile file(".lds");
  std::vector<uint16_t> values;
  for (uint16_t value = 0; value < 5000; ++value) {
    values.push_back(static_cast<uint16_t>(value & 0x3FF));
  }
  const std::vector<uint8_t> wire = ToWire(values);

  {
    LdsSink sink;
    ASSERT_TRUE(sink.Open(file.path())) << sink.LastError();
    // Odd-sized writes prove that a four-sample group can straddle calls.
    size_t offset = 0;
    for (const size_t chunk : {size_t{1}, size_t{2}, size_t{3}, size_t{7},
                               size_t{4096}}) {
      if (offset >= values.size()) {
        break;
      }
      const size_t count = std::min(chunk, values.size() - offset);
      ASSERT_TRUE(sink.Write(wire.data() + (offset * 2), count))
          << sink.LastError();
      offset += count;
    }
    while (offset < values.size()) {
      const size_t count = std::min(size_t{1001}, values.size() - offset);
      ASSERT_TRUE(sink.Write(wire.data() + (offset * 2), count))
          << sink.LastError();
      offset += count;
    }
    ASSERT_TRUE(sink.Finish()) << sink.LastError();
    EXPECT_EQ(sink.SamplesWritten(), values.size());
    EXPECT_EQ(sink.BytesWritten(), (values.size() / 4) * 5);
    EXPECT_EQ(sink.PaddedSamples(), 0u);
  }

  EXPECT_EQ(std::filesystem::file_size(file.path()), 5000 / 4 * 5);

  CaptureReader reader;
  std::string error;
  ASSERT_TRUE(reader.Open(file.path(), CaptureReader::Format::kLds10Bit, error))
      << error;
  EXPECT_EQ(reader.TotalSamples(), std::optional<uint64_t>(values.size()));
  EXPECT_EQ(ReadEverything(reader), values);
  EXPECT_EQ(CaptureReader::FormatFromExtension("capture.LDS"),
            CaptureReader::Format::kLds10Bit);
  EXPECT_EQ(CaptureReader::FormatName(CaptureReader::Format::kLds10Bit),
            std::string("packed 10-bit (.lds)"));
}

TEST(LdsSinkTest, APartialFinalGroupIsPaddedWithMidScaleNotDropped) {
  TemporaryFile file(".lds");
  const std::vector<uint16_t> values = {0, 1, 2, 3, 4};
  const std::vector<uint8_t> wire = ToWire(values);

  LdsSink sink;
  ASSERT_TRUE(sink.Open(file.path())) << sink.LastError();
  ASSERT_TRUE(sink.Write(wire.data(), values.size())) << sink.LastError();
  ASSERT_TRUE(sink.Finish()) << sink.LastError();
  EXPECT_EQ(sink.SamplesWritten(), 5u);
  EXPECT_EQ(sink.PaddedSamples(), 3u);
  EXPECT_EQ(sink.BytesWritten(), 10u);

  std::ifstream bytes(file.path(), std::ios::binary);
  std::vector<uint8_t> packed(10);
  bytes.read(reinterpret_cast<char*>(packed.data()), 10);
  EXPECT_EQ(UnpackLdsGroup(packed.data() + 5),
            (std::array<uint16_t, 4>{4, 512, 512, 512}));

  CaptureReader reader;
  std::string error;
  ASSERT_TRUE(reader.Open(file.path(), CaptureReader::Format::kLds10Bit, error))
      << error;
  EXPECT_EQ(reader.TotalSamples(), std::optional<uint64_t>(8u));
  EXPECT_EQ(ReadEverything(reader),
            (std::vector<uint16_t>{0, 1, 2, 3, 4, 512, 512, 512}));
}

TEST(LdsFormatTest, CaptureFormatAndSuffixesKnowTheNewFormat) {
  EXPECT_EQ(std::string(CaptureFileSuffix(CaptureOutputFormat::kLds10Bit)),
            ".lds");
  EXPECT_EQ(AddCaptureFileSuffix("side one", CaptureOutputFormat::kLds10Bit)
                .string(),
            "side one.lds");
  EXPECT_EQ(AddCaptureFileSuffix("side one.lds",
                                 CaptureOutputFormat::kLds10Bit)
                .string(),
            "side one.lds");
  EXPECT_EQ(MatchedCaptureFileSuffix("side one.lds"), ".lds");
  EXPECT_EQ(StripCaptureFileSuffix("side one.lds"), "side one");
}

TEST(LdsSinkTest, ATrailingFragmentShorterThanAGroupIsIgnoredByTheReader) {
  TemporaryFile file(".lds");
  {
    std::ofstream out(file.path(), std::ios::binary);
    const std::array<uint8_t, 5> group = PackLdsGroup({10, 20, 30, 40});
    out.write(reinterpret_cast<const char*>(group.data()), 5);
    const char extra[2] = {static_cast<char>(0xFF), static_cast<char>(0xFF)};
    out.write(extra, 2);
  }

  CaptureReader reader;
  std::string error;
  ASSERT_TRUE(reader.Open(file.path(), CaptureReader::Format::kLds10Bit, error))
      << error;
  EXPECT_EQ(reader.TotalSamples(), std::optional<uint64_t>(4u));
  EXPECT_EQ(ReadEverything(reader), (std::vector<uint16_t>{10, 20, 30, 40}));
}

}  // namespace
}  // namespace ddd::capture
