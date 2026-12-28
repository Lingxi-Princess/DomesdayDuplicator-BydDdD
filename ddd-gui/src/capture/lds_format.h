/************************************************************************

    lds_format.h

    Packed 10-bit LaserDisc RF sample groups
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace ddd::capture {

// The packed 10-bit format consumed by ld-decode and written by the original
// Domesday Duplicator capture application. Four unsigned 10-bit samples fill
// five bytes, high bits first:
//
//   byte 0  s0[9:2]
//   byte 1  s0[1:0] s1[9:4]
//   byte 2  s1[3:0] s2[9:6]
//   byte 3  s2[5:0] s3[9:8]
//   byte 4  s3[7:0]
//
// These are the same bit positions as ld-decode's lddecode/lds.py. They are
// written out here rather than inferred from the old converter so that the
// writer and reader in this tree can be tested against one another and
// against fixed vectors without any external tool.
inline constexpr size_t kLdsSamplesPerGroup = 4;
inline constexpr size_t kLdsBytesPerGroup = 5;

inline std::array<uint8_t, kLdsBytesPerGroup> PackLdsGroup(
    const std::array<uint16_t, kLdsSamplesPerGroup>& samples) {
  const uint16_t s0 = samples[0] & 0x3FF;
  const uint16_t s1 = samples[1] & 0x3FF;
  const uint16_t s2 = samples[2] & 0x3FF;
  const uint16_t s3 = samples[3] & 0x3FF;

  return {
      static_cast<uint8_t>((s0 >> 2) & 0xFF),
      static_cast<uint8_t>(((s0 & 0x03) << 6) | ((s1 >> 4) & 0x3F)),
      static_cast<uint8_t>(((s1 & 0x0F) << 4) | ((s2 >> 6) & 0x0F)),
      static_cast<uint8_t>(((s2 & 0x3F) << 2) | ((s3 >> 8) & 0x03)),
      static_cast<uint8_t>(s3 & 0xFF),
  };
}

inline std::array<uint16_t, kLdsSamplesPerGroup> UnpackLdsGroup(
    const uint8_t* bytes) {
  return {
      static_cast<uint16_t>((static_cast<uint16_t>(bytes[0]) << 2) |
                            (static_cast<uint16_t>(bytes[1]) >> 6)),
      static_cast<uint16_t>(
          ((static_cast<uint16_t>(bytes[1]) & 0x3F) << 4) |
          (static_cast<uint16_t>(bytes[2]) >> 4)),
      static_cast<uint16_t>(
          ((static_cast<uint16_t>(bytes[2]) & 0x0F) << 6) |
          (static_cast<uint16_t>(bytes[3]) >> 2)),
      static_cast<uint16_t>(
          ((static_cast<uint16_t>(bytes[3]) & 0x03) << 8) |
          static_cast<uint16_t>(bytes[4])),
  };
}

}  // namespace ddd::capture
