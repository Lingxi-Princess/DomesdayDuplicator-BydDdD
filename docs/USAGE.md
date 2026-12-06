# BydDdD user manual

For BydDdD 3.2.0 (build stamp `bb2e11aa`). 中文版见
[USAGE.zh-CN.md](USAGE.zh-CN.md).

## 1. Setup

1. **Driver**: bind WinUSB to the Domesday Duplicator with
   [Zadig](https://zadig.akeo.ie/), as for the upstream application. No
   driver ships with this software.
2. **Audio input**: wire the player's audio outputs to a sound card's line
   or microphone input (or a USB capture device).
3. **Player control** (optional): connect the player's serial cable and set
   it up in Settings → Player.

## 2. Capturing

The **Capture** panel:

- **Format**: `FLAC` (default, lossless), `LDS 10-bit` (`.ddd.lds`) or
  `Uncompressed s16` (`.ddd.s16`).
  - `.lds` is the exact inverse of ld-decode's
    `unpack_data_4_40`; the application's own spectrum/waveform analysis and
    the offline test-data analyser read it back too.
  - `.s16` is headerless 16-bit little-endian signed PCM, the DdD 16-bit
    format.
- **Sample rate**: `40 MSPS` for LaserDisc, `20 MSPS` for tape (the
  gateware low-passes at 10 MHz with a half-band filter before decimating).
- **Name / Naming…**: the disc's title, type, standard, audio, side and notes
  build the file name.
- **Duration limit / Low-space warning**: configured in Settings.
- **Start monitoring** streams without writing, to check the signal and the
  device first.

## 3. Audio capture

The **Audio** panel:

| Control | Meaning |
|---|---|
| Record audio in sync with the capture | The audio starts and stops with the RF capture |
| Backend | `ffmpeg` (dshow input) or `fmedia` (WASAPI input); both are bundled |
| Refresh devices / Device | The backend's list of inputs; pick the one the player is wired to |
| Format | `FLAC` (lossless, compressed) or `WAV` (uncompressed PCM) |
| Sample rate | 44.1 / 48 / 96 / 192 kHz |
| Channels | Mono / stereo |
| Bit depth | 16 / 24 / 32-bit (FLAC is capped at 24; WAV carries 32) |
| FLAC level | 0–8, only for FLAC; level 8 costs almost nothing extra |
| **Sync offset** | −5000 … +5000 ms, default **+500** — see below |

The audio file is written beside the RF capture with the same stem and the
`.audio.flac` / `.audio.wav` suffix. A capture named
`RF-Sample_2026-12-06_03-00-00.ddd.flac` gets
`RF-Sample_2026-12-06_03-00-00.audio.flac`.

**Test recording** records for a few seconds without a capture; stop it and
check the status, elapsed time, size, path and last message. With fmedia the
live left/right levels are shown as well.

### Calibrating the sync offset (advance / delay)

- **Positive = delay**: the recorder starts N ms into the capture, so the
  audio file begins with the samples from that moment — the audio lags the
  samples by N ms.
- **Negative = advance**: the recorder starts at the capture's reference
  instant and the samples begin N ms later — the audio leads the samples by
  N ms.
- Compare a known signal (e.g. audio decoded from the RF capture against the
  recorded audio). If the recorded audio is *early*, increase the positive
  offset; if *late*, go negative. Adjust in 50–100 ms steps.
- The offset only applies to capture-synchronized recording; **Test
  recording** ignores it.

## 4. Language

Settings → Language: **System default / English / 中文**, applied at once.
The main window, its menus, panels and the dialogs BydDdD owns re-translate
immediately; a few deeply embedded upstream dialogs switch when reopened.

## 5. Firmware downgrade

Software older than 3.2.0 needs the matching firmware on the board. Both
sets ship with the release and there are two entry points.

### 5.1 In the application (recommended)

Tools → Firmware → **Firmware downgrade…**

1. Choose the target: **3.1.0** (signed bundle, firmware + gateware) or
   **3.0** (original firmware: FX3 image + FPGA gateware).
2. **Check the files** verifies the 3.1.0 signature/manifest or the 3.0 FX3
   image structure.
3. **Start downgrade** runs it after a confirmation; progress and stages
   appear in the dialog.

### 5.2 From a shell

```
BydDdD-downgrade --list                  # the sets and what each does
BydDdD-downgrade --3.1.0 --dry-run       # check without touching the device
BydDdD-downgrade --3.1.0 --yes           # install 3.1.0
BydDdD-downgrade --3.0 --dry-run
BydDdD-downgrade --3.0 --yes             # write 3.0 FX3 (and the gateware when Quartus is installed)
BydDdD-downgrade --fpga-30 --yes         # only the 3.0 FPGA gateware step
BydDdD-downgrade --reset                 # restart the device (clears a stale capture)
```

The package root also has `downgrade-to-3.1.0.cmd` and
`downgrade-to-3.0.cmd` for double-click use.

### 5.3 How the two paths differ

| | 3.1.0 | 3.0 |
|---|---|---|
| Firmware | Signed release bundle through the ordinary update path | Original CY boot image written to the EEPROM through the running firmware |
| Gateware | Installed from the same bundle | Quartus `.jic`; needs the USB-Blaster and Quartus Programmer, one time |
| Downgrade from 3.2.0 | Yes (verified) | Yes, for the FX3 |
| Returning to 3.2.0 | Install the 3.2.0 bundle | **Fit jumper J4 (PMODE)** first, then install the 3.2.0 bundle |

The 3.0 gateware step (the tool finds an installed `quartus_pgm`
automatically):

1. Connect the DE0-Nano's mini-USB connector and make sure the USB-Blaster
   driver is bound.
2. Run
   `quartus_pgm -c "USB-Blaster" -m jtag -o "p;<package>\firmware\3.0\DomesdayDuplicator.jic"`
   or open `DomesdayDuplicator_write_jic.cdf` in Quartus Programmer.

### 5.4 Cautions

- Keep the device connected and powered while a downgrade runs. The update
  path commits atomically and reads its writes back; a power cut leaves the
  device in a recoverable state (boot ROM or recovery gateware) that the
  3.2.0 bundle can program again.
- The firmware refuses updates while the device is capturing. Stop the
  capture; if no host is capturing, `BydDdD-downgrade --reset` clears the
  stale stream.
- The 3.0 firmware has no update mechanism: after a 3.0 downgrade the 3.2.0
  application no longer recognises the device, which is expected.

## 6. Troubleshooting

| Symptom | Remedy |
|---|---|
| No device found | Bind WinUSB with Zadig; try another USB 3.0 port and a data cable; check Device Manager |
| Update refused as "capturing" | Stop the capture; or `--reset` / power-cycle the device |
| Audio file empty or the recorder fails | Refresh the device list and reselect; check the input level; confirm `tools\ffmpeg` / `tools\fmedia` exist |
| Audio out of sync | Calibrate the sync offset (section 3); make sure the sample rate and channels match the input |
| A recording stopped by force from outside is unreadable | Stop recordings through the application — it closes fmedia through its command pipe and ffmpeg through stdin |
| 3.0 gateware not written | Install Quartus Prime Lite (Programmer) and follow section 5.3 |
| Wrong interface language | Settings → Language; or delete the `language` value under `HKCU\Software\Domesday86\BydDdD\ui` to follow the system again |
