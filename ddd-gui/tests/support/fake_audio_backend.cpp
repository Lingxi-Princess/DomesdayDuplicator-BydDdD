/************************************************************************

    fake_audio_backend.cpp

    A deterministic stand-in for the FFmpeg sound-card recorder in unit tests
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

// Understands just enough of the FFmpeg recorder arguments: the last argument
// is the output path, the ready marker is the usual FFmpeg banner, and "q" on
// stdin asks it to finish. Bytes are deliberately not a real FLAC stream: the
// controller test is about ordering and lifecycle, not audio encoding.
int main(int argc, char** argv) {
#ifdef _WIN32
  _setmode(_fileno(stdout), _O_BINARY);
#endif
  if (argc < 2) {
    return 2;
  }
  for (int index = 1; index < argc; ++index) {
    if (std::string(argv[index]) == "-list_devices") {
      std::cout << "[in#0 @ test] \"Fake Sound Card (Test)\" (audio)\n";
      std::cout.flush();
      return 0;
    }
  }
  const std::string output = argv[argc - 1];
  const char* const behaviour = std::getenv("BYDDDD_FAKE_AUDIO_BEHAVIOR");
  const std::string mode = behaviour != nullptr ? behaviour : "ready";

  if (mode == "fail_before_ready") {
    std::cout << "fake ffmpeg: sound-card input could not be opened\n";
    std::cout.flush();
    return 4;
  }

  std::ofstream file(output, std::ios::binary | std::ios::trunc);
  if (!file.is_open()) {
    std::cout << "fake ffmpeg: could not create output\n";
    std::cout.flush();
    return 5;
  }
  file << "FAKE-AUDIO-RECORDING\n";
  file.flush();

  std::cout << "Output #0, flac, to '" << output << "'\n";
  std::cout << "Press [q] to stop, [?] for help\n";
  std::cout.flush();

  if (mode == "stop_early") {
    std::this_thread::sleep_for(std::chrono::milliseconds(150));
    file << "ended-early\n";
    file.close();
    return 0;
  }

  int character = 0;
  while ((character = std::cin.get()) != EOF) {
    if (character == 'q') {
      file << "more-audio\n";
      file.close();
      return 0;
    }
  }
  file.close();
  return 0;
}
