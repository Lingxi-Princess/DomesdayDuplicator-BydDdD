# BydDdD 3.2.0 — release notes

Windows enhancement of the Domesday Duplicator capture application
(GUI 3.2.0, upstream commit `bb2e11aa`).

## Highlights

- **Synchronized audio capture** through FFmpeg (dshow) or fmedia (WASAPI),
  16/24/32-bit depth, sample rate and channels, and a **signed sync offset**
  (−5000…+5000 ms, default +500).
- **Packed 10-bit `.lds` RF output** beside FLAC and uncompressed s16 — the
  exact inverse of ld-decode's `unpack_data_4_40`.
- **Chinese/English interface**, switchable at run time.
- **Firmware downgrade tool**: install the signed 3.1.0 bundle, or the
  original 3.0 FX3 image plus Quartus instructions for its FPGA gateware.
- **Portable folder and WiX MSI**, both self-contained (Qt/MinGW runtime,
  bundled FFmpeg and fmedia, the prepared firmware sets).

## Artifacts

| File | What it is |
|---|---|
| `BydDdD-3.2.0-win64.zip` | portable folder — unzip and run `BydDdD.exe` |
| `BydDdD-3.2.0-windows-x64.msi` | installer, `Program Files\BydDdD`, Start Menu shortcut |

SHA-256:

```
<zip sha256>
<msi sha256>
```

## Licence and compliance

GPL-3.0-or-later. This is an **unofficial build** of the upstream
application; see `NOTICE`. The bundled FFmpeg is a GPL-3.0 binary — its
corresponding source is available at `<link to the exact build and source>`.
Qt is LGPL-3.0 and dynamically linked; see `THIRD-PARTY-NOTICES.md`.

## Cautions

- Keep the device connected and powered during a firmware update; the update
  path commits atomically and reads back what it wrote.
- A 3.0 downgrade is one-way without physical access: returning to 3.2.0
  needs jumper J4 (PMODE) fitted and the 3.2.0 bundle installed again.
- The 3.0 FPGA gateware needs Quartus Programmer and the DE0-Nano's
  on-board USB-Blaster, one time; the tool prints the exact command.

## 中文说明

本次发布为 BydDdD 3.2.0（基于上游 GUI 3.2.0 / `bb2e11aa`）：新增
ffmpeg/fmedia 同步音频采集（位深 16/24/32 位、有符号同步偏移）、打包
10 位 `.lds`、中英文界面、固件降级工具（3.1.0 与 3.0），并提供绿色包与
MSI。本软件为非官方修改版，许可证 GPL-3.0-or-later；随包 FFmpeg 为
GPL-3.0 构建，其对应源码获取方式见上。降级到 3.0 后恢复 3.2.0 需插上
J4（PMODE）跳线。
