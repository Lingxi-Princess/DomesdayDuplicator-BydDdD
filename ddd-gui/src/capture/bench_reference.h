/************************************************************************

    bench_reference.h

    The original 3.2.0 build and the device firmware it was benchmarked with
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#pragma once

#include <string_view>

namespace ddd::capture {

// The original `Domesday Duplicator/ddd-gui.exe --version` in the supplied
// reference material prints "ddd-gui bb2e11aa". The enhanced Windows build
// keeps that eight-character build stamp so the About dialog, --version, logs
// and .ddd.yaml application_version identify the same upstream build.
inline constexpr std::string_view kReferenceApplicationCommit = "bb2e11aa";

// bench-material-3.2.0.zip carries two binary identities that agree with it:
//   * firmware.img / firmware.elf USB product string:
//       Domesday Duplicator (bb2e11a)
//     and the debug banner "Domesday Duplicator FX3 Firmware - Build 0062";
//   * bitstream-provenance.txt commit: bb2e11a (application and factory).
// The firmware chooses a seven-character prefix where this application uses
// eight. CommitsMatch() compares the shared prefix, so bb2e11aa and bb2e11a
// are deliberately the same build rather than a mismatch.
inline constexpr std::string_view kReferenceFirmwareCommit = "bb2e11a";
inline constexpr std::string_view kReferenceGatewareCommit = "bb2e11a";
inline constexpr std::string_view kReferenceFirmwareBanner =
    "Domesday Duplicator FX3 Firmware - Build 0062";

}  // namespace ddd::capture
