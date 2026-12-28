/************************************************************************

    audio_tool.h

    Locating the bundled FFmpeg and fmedia executables
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#pragma once

#include <QString>

#include "audio_sync.h"

namespace ddd::gui {

// Where this edition finds the two audio command-line tools. An explicit
// environment override comes first (BYDDDD_FFMPEG / BYDDDD_FMEDIA), then the
// layout of the Windows distribution (ffmpeg/bin/ffmpeg.exe and
// fmedia/fmedia.exe beside the application), then PATH for a developer build.
// Returns an empty string when the tool is not there; callers show that state
// instead of failing at capture time.
QString FindAudioTool(capture::AudioCaptureBackend backend);

}  // namespace ddd::gui
