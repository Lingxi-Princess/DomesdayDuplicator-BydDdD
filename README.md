# BydDdD

Windows enhancement of the [Domesday Duplicator](https://github.com/Domesday86/DomesdayDuplicator)
capture application (GUI 3.2.0) — **unofficial**: synchronized audio capture
through FFmpeg or fmedia, the packed 10-bit `.lds` output format, a
Chinese/English interface, and a firmware downgrade tool.

BydDdD is an **unofficial** modified build. It is not affiliated with or
endorsed by Simon Inns or the Domesday86 project; see [NOTICE](NOTICE).

中文说明见 [README.zh-CN.md](README.zh-CN.md)。

## Features

Everything the upstream capture application does — 40 million samples per
second at 10-bit resolution over USB 3.0, monitoring mode, spectrum/waveform/
amplitude analysis, LaserDisc player control, firmware updates — plus:

| Feature | Detail |
|---|---|
| **Synchronized audio capture** | Record the disc's audio beside the RF capture, started and stopped with it, written next to the capture file as `.audio.flac` (or `.audio.wav`). Backend selectable: **FFmpeg** (dshow) or **fmedia** (WASAPI). |
| **Audio bit depth** | 16 / 24 / 32-bit (FLAC is capped at 24 so every decoder reads it; WAV carries all three). |
| **Audio sync offset** | −5000 … +5000 ms (default +500). Positive values **delay** the recorder — the audio file begins with the samples from that moment. Negative values **advance** it: the recorder starts at the capture's reference instant and the samples begin that many milliseconds later. |
| **Audio monitor** | Status, elapsed time, file size and path, plus fmedia's live left/right levels; a **Test recording** button proves the input chain without a capture. |
| **Packed 10-bit `.lds`** | RF capture may be written as `.ddd.flac` (default), `.ddd.lds` (4 samples in 5 bytes, the layout ld-decode's `unpack_data_4_40` reads) or `.ddd.s16` (uncompressed). `.lds` is also read back by the analysis panels. |
| **Chinese / English UI** | Switchable at run time (Settings → Language); every panel, dialog and wizard BydDdD owns switches in place. 1060 translated strings. |
| **Firmware downgrade tool** | So older software (below 3.2.0) can drive the board: install the signed 3.1.0 bundle, or write the original 3.0 FX3 image (plus Quartus instructions for its FPGA gateware). Console tool and an in-application dialog. |
| **Windows packaging** | Portable folder (Qt/MinGW runtime, bundled FFmpeg and fmedia, firmware sets), a WiX MSI, and an embedded executable icon. |

## Install

Two forms, both self-contained:

- **MSI** — `BydDdD-<version>-windows-x64.msi`. Installs to
  `Program Files\BydDdD`, creates a Start Menu shortcut. Per-machine, so
  Windows asks for elevation once.
- **Portable folder** — unzip `BydDdD-<version>-win64.zip` anywhere and run
  `BydDdD.exe`.

The device driver is not bundled: bind WinUSB to the Duplicator with
[Zadig](https://zadig.akeo.ie/), as for the upstream application.

## Quick start

1. Connect the Duplicator, start the application.
2. **Capture** panel: choose the RF format — FLAC, LDS 10-bit, or
   uncompressed s16 — and the rate (40 MSPS for LaserDisc, 20 MSPS for VHS).
3. **Audio** panel (optional): tick *Record audio in sync with the capture*,
   choose the backend and input device (the player's audio outputs wired to a
   line/mic input), the format, sample rate, channels, bit depth and sync
   offset. Use *Test recording* to check the chain first.
4. Press **Start capture**. The audio starts and stops with it.
5. Stop the capture; the RF file and its `.audio.*` companion are written
   side by side.

## Firmware downgrade

To use software older than 3.2.0, the board needs the matching firmware.
The package carries both sets and two ways to flash them:

- **In the application**: Tools → Firmware → **Firmware downgrade…**
- **From a shell**: `BydDdD-downgrade --list`, then
  `BydDdD-downgrade --3.1.0 --yes` or `BydDdD-downgrade --3.0 --yes`
  (`--dry-run` checks first; destructive steps need `--yes`).

Notes that matter:

- **3.1.0** is a signed release bundle; the ordinary update path verifies it
  and installs firmware and gateware together.
- **3.0** predates the update mechanism: its FX3 image is written through the
  firmware that is running now, and its FPGA gateware is a Quartus `.jic`
  programmed once over the DE0-Nano's on-board USB-Blaster (the tool runs
  `quartus_pgm` when it is installed and prints the exact command otherwise).
- Going back to 3.2.0 after a 3.0 downgrade needs **jumper J4 (PMODE)**
  fitted and the 3.2.0 bundle installed again.

Details: [docs/USAGE.md](docs/USAGE.md#5-firmware-downgrade).

## Building

Windows, MSYS2 UCRT64 toolchain (the same toolchain the upstream Windows
builds use). Short version:

```bash
pacman -S --noconfirm mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-cmake \
  mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-pkgconf mingw-w64-ucrt-x86_64-qt6-base \
  mingw-w64-ucrt-x86_64-qt6-serialport mingw-w64-ucrt-x86_64-qt6-tools \
  mingw-w64-ucrt-x86_64-libusb mingw-w64-ucrt-x86_64-flac mingw-w64-ucrt-x86_64-libogg \
  mingw-w64-ucrt-x86_64-spdlog mingw-w64-ucrt-x86_64-gtest

cmake -B build -S . -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --label-exclude hil
```

Full instructions, the packaging inputs and the release procedure are in
[docs/BUILD.md](docs/BUILD.md).

## Tests

The upstream suite plus BydDdD's own tests (LDS packing against ld-decode's
layout, audio command construction and parsing, the sync offset's delayed
start, the downgrade tool's command line, the audio panel and downgrade
dialog). Latest local run: **1316 tests passed** (363 engine, 24 golden,
495 GUI unit, 434 widget); the ten hardware-dependent tests are labelled
`hil` and are excluded without a device.

## Repository layout

```
CMakeLists.txt          build definition (engine / Qt layer / tools)
src/capture/            capture engine — Qt-free; includes the .lds writer,
                        audio command construction and parsing, the firmware
                        downgrade runner
src/analysis/           display mathematics
src/player/             LaserDisc player protocol
src/gui/                Qt layer: window, panels, dialogs, translations
src/downgrade-cli/      BydDdD-downgrade
src/update-cli/         BydDdD-update
src/jtag-cli/           BydDdD-jtag (bench tool)
tests/                  unit / golden / functional / widget tests
docs/                   user manual, build and publishing notes
```

## Licence

GPL-3.0-or-later, inherited from the upstream project. See
[LICENSE](LICENSE), [NOTICE](NOTICE) and
[THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md) (Qt, FFmpeg, fmedia and the
rest — the FFmpeg statement matters if you redistribute binaries).
