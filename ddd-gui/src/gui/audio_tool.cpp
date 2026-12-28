/************************************************************************

    audio_tool.cpp

    Locating the bundled FFmpeg and fmedia executables
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#include "audio_tool.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

namespace ddd::gui {
namespace {

QString ExistingExecutable(const QString& candidate) {
  if (candidate.isEmpty()) {
    return {};
  }
  QString cleaned = candidate.trimmed();
  if (cleaned.size() >= 2 &&
      ((cleaned.startsWith('"') && cleaned.endsWith('"')) ||
       (cleaned.startsWith('\'') && cleaned.endsWith('\'')))) {
    cleaned = cleaned.mid(1, cleaned.size() - 2);
  }
  const QFileInfo info(cleaned);
  return info.exists() && info.isFile() ? info.canonicalFilePath() : QString();
}

}  // namespace

QString FindAudioTool(capture::AudioCaptureBackend backend) {
  const QString app_dir = QCoreApplication::applicationDirPath();
  const QDir dir(app_dir);

  if (backend == capture::AudioCaptureBackend::kFfmpeg) {
    if (const QString found =
            ExistingExecutable(qEnvironmentVariable("BYDDDD_FFMPEG"));
        !found.isEmpty()) {
      return found;
    }
    for (const QString& relative :
         {QStringLiteral("ffmpeg/bin/ffmpeg.exe"),
          QStringLiteral("ffmpeg/ffmpeg.exe"),
          QStringLiteral("ffmpeg.exe")}) {
      if (const QString found = ExistingExecutable(dir.filePath(relative));
          !found.isEmpty()) {
        return found;
      }
    }
    return QStandardPaths::findExecutable(QStringLiteral("ffmpeg"));
  }

  if (const QString found =
          ExistingExecutable(qEnvironmentVariable("BYDDDD_FMEDIA"));
      !found.isEmpty()) {
    return found;
  }
  for (const QString& relative :
       {QStringLiteral("fmedia/fmedia.exe"), QStringLiteral("fmedia.exe")}) {
    if (const QString found = ExistingExecutable(dir.filePath(relative));
        !found.isEmpty()) {
      return found;
    }
  }
  return QStandardPaths::findExecutable(QStringLiteral("fmedia"));
}

}  // namespace ddd::gui
