# Changelog

All notable changes to BydDdD are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/); the project is
versioned as the upstream release it is built from (GUI 3.2.0), with the
build stamped by the upstream commit `bb2e11aa`.

## [3.2.0] — first BydDdD release

Built from the Domesday Duplicator capture application GUI 3.2.0
(upstream commit `bb2e11aa`). Everything upstream does is unchanged; the
entries below are what BydDdD adds or alters.

### Added

- **Synchronized audio capture** beside the RF capture, through FFmpeg
  (`-f dshow`) or fmedia (`--record`, WASAPI), started and stopped with the
  capture and named from the RF capture's stem (`.audio.flac` / `.audio.wav`).
- **Audio bit depth** 16 / 24 / 32-bit, with FLAC capped at 24 so the file is
  readable by ordinary decoders, and WAV carrying all three
  (`pcm_s16le` / `pcm_s24le` / `pcm_s32le`; fmedia `int16/24/32`).
- **Signed audio sync offset** (−5000…+5000 ms, default +500): positive
  delays the recorder, negative advances the audio by holding the samples
  back, using a new `CaptureStarting` reference signal in the capture
  controller. A capture cancelled inside the advance window leaves no file
  behind.
- **Audio monitor panel**: recording state, elapsed time, file size and path,
  the recorder's last message, and fmedia's live left/right levels; a
  **Test recording** button that runs the chain without a capture.
- **Packed 10-bit `.lds` RF output** (`.ddd.lds`): four 10-bit samples in five
  bytes, exactly the inverse of ld-decode's `unpack_data_4_40`; the reader
  gained `.lds` support so the analysis panels and the test-data analyser
  accept it.
- **Chinese/English interface**, switchable at run time (Settings →
  Language), covering every panel, dialog and wizard BydDdD owns — 1060
  translated strings across 39 contexts.
- **Firmware downgrade tool** (`BydDdD-downgrade.exe` and an in-application
  dialog under Tools → Firmware → Firmware downgrade…):
  - 3.1.0: verifies and installs the signed release bundle (firmware and
    gateware together) through the ordinary update path;
  - 3.0: writes the original FX3 boot image through the running firmware,
    then programs the 3.0 FPGA gateware with Quartus Programmer when it is
    installed (and prints the exact command when it is not);
  - `--reset` restarts a device whose capture was left streaming by a host
    that went away; `--dry-run` checks without touching the device; every
    destructive step requires `--yes`.
- **Windows packaging**: a portable folder and a WiX v3 MSI
  (`Program Files\BydDdD`, Start Menu shortcut), both self-contained with the
  Qt/MinGW runtime, FFmpeg, fmedia and the prepared 3.0 / 3.1.0 firmware sets.
- **Executable icon** compiled into `BydDdD.exe`, `BydDdD-update.exe`,
  `BydDdD-jtag.exe` and `BydDdD-downgrade.exe` from the project artwork.
- **Bundled 3.2.0 firmware update set** (`update.dddfw`) beside the
  executable, with the upstream release key pinned at build time.

### Changed

- The window title is `Domesday Duplicator (BydDdD) 3.2.0`; the About dialog
  names BydDdD, credits the upstream author and keeps the original build
  stamp line.
- The RF capture format selector offers FLAC, LDS 10-bit and uncompressed s16;
  settings persist the choice as `flac` / `lds` / `s16`.
- `BydDdD-downgrade.exe` sets the Windows console to UTF-8 so its Chinese
  output is readable in cmd and Windows Terminal.

### Fixed

- None yet — this is the first release.

### Notes

- BydDdD is an unofficial build; see `NOTICE`.
- The bundled FFmpeg is a GPL-3.0 binary; publishing a package that contains
  it requires the corresponding-source statement in
  `THIRD-PARTY-NOTICES.md`.
- The 3.0 downgrade is one-way without physical access: going back to 3.2.0
  needs jumper J4 (PMODE) fitted.
