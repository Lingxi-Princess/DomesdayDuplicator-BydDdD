/************************************************************************

    test_reference_build.cpp

    The Windows build stamp must agree with the supplied 3.2.0 bench material
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#include <gtest/gtest.h>

#include <QString>
#include <string>

#include "about_text.h"
#include "bench_reference.h"
#include "firmware_version.h"
#include "version.h"

namespace ddd::gui {
namespace {

TEST(ReferenceBuildTest, ApplicationBuildIsTheOriginalReferenceStamp) {
  EXPECT_EQ(std::string(capture::Commit()),
            std::string(capture::kReferenceApplicationCommit));
}

TEST(ReferenceBuildTest, ApplicationBuildMatchesBenchFirmwareAndGateware) {
  EXPECT_TRUE(
      capture::CommitsMatch(capture::Commit(), capture::kReferenceFirmwareCommit))
      << "application build " << capture::Commit()
      << " does not match the firmware stamp "
      << capture::kReferenceFirmwareCommit;
  EXPECT_TRUE(
      capture::CommitsMatch(capture::Commit(), capture::kReferenceGatewareCommit));
}

TEST(ReferenceBuildTest, AboutBoxShowsTheAlignedBuildAndTheFirmwareReference) {
  const QString text = AboutText();
  EXPECT_TRUE(text.contains(QStringLiteral("Build: bb2e11aa")))
      << text.toStdString();
  EXPECT_TRUE(text.contains(QString::fromLatin1(
      capture::kReferenceFirmwareBanner.data(),
      static_cast<qsizetype>(capture::kReferenceFirmwareBanner.size()))));
  EXPECT_TRUE(text.contains(QStringLiteral("bb2e11a")));
}

}  // namespace
}  // namespace ddd::gui
