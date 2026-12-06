# Third-party notices

BydDdD itself is GPL-3.0-or-later (see `LICENSE`). It links against, or its
portable distribution carries, the following third-party components. Each
keeps its own licence.

## Linked at build time

| Component | Licence | Notes |
|---|---|---|
| Qt 6 (Core, Gui, Widgets, Network, SerialPort) | LGPL-3.0 (with the Qt Company's LGPL exception where applicable) | Dynamically linked. The Qt DLLs are shipped beside the executable and are replaceable by the user; Qt's source is at https://code.qt.io/. The build used the MSYS2 UCRT64 Qt 6 packages. |
| libFLAC | BSD-3-Clause | Static/dynamic per toolchain; used for RF capture output and read-back. |
| libusb-1.0 | LGPL-2.1-or-later | Used only on platforms with the libusb USB backend; the Windows build uses WinUSB/Win32 APIs instead. |
| spdlog | MIT | Logging; header-only/static. |

## Carried in the portable distribution (`tools/`)

| Component | Licence | Notes |
|---|---|---|
| FFmpeg (`ffmpeg-master-latest-win64-gpl-shared` layout) | **GPL-3.0** (gpl-shared build) | The audio capture backend. The complete corresponding source of this build must be made available with any binary distribution — see the statement below. |
| fmedia | BSD-2-Clause, © 2020 Simon Zolin | The alternative audio capture backend. The licence text travels with the binary at `tools/fmedia/LICENSE`. |

## Staged by `windeployqt` and the ldd sweep

Qt's deployment tool and the MinGW runtime copy the following DLLs beside the
executable. They are redistributable under their own licences:

- Qt platform/style/imageformat/network/TLS plugins (LGPL-3.0, as above)
- ICU 78 (`libicudt78.dll`, `libicuin78.dll`, `libicuuc78.dll`) — Unicode
  licence / ICU licence
- zlib (`zlib1.dll`) — zlib licence
- bzip2, Brotli, zstd, libpng, libjpeg, freetype, harfbuzz, graphite2, glib,
  pcre2 — the respective BSD/LGPL/MIT-style licences of those projects
- MinGW-w64 runtime (`libstdc++-6.dll`, `libgcc_s_seh-1.dll`,
  `libwinpthread-1.dll`) — GPL-3.0 with the GCC Runtime Library Exception

## FFmpeg binary distribution statement

A binary distribution of this project (the portable folder or the MSI) carries
an FFmpeg binary built from the FFmpeg project and licenced under GPL-3.0.
Distributing that binary obliges the distributor to provide the complete
corresponding source code of that exact build, or a written offer to do so.

Before publishing binaries, do one of the following and say which in the
release notes:

1. **State the exact build and link its source.** The folder name follows the
   convention of the BtbN FFmpeg-Builds project
   (https://github.com/BtbN/FFmpeg-Builds). If the bundled binaries come from
   that project, link the matching release and its source archive.
2. **Build FFmpeg yourself** from a pinned source and publish that source (or
   a link to the exact upstream tarball plus the configure line used), and
   replace the bundled copy with your build.
3. **Do not bundle FFmpeg.** Ship only `fmedia` (BSD-2-Clause) and document
   how a user points the application at their own FFmpeg on `PATH`.

This repository does not carry the FFmpeg binaries; the packaging script
expects them beside the project when an installer is built.

---

# 第三方许可说明（中文摘要）

- **Qt 6**：LGPL-3.0，动态链接，DLL 随程序分发且用户可替换；Qt 源码见
  https://code.qt.io/ 。
- **FFmpeg**：随包为 **GPL-3.0** 的 gpl-shared 构建；发布含它的二进制包时，
  必须在发布说明中给出该构建对应源码的获取方式（见上文的三种做法），否则
  不要随包分发 FFmpeg。
- **fmedia**：BSD-2-Clause（© 2020 Simon Zolin），许可文本随包位于
  `tools/fmedia/LICENSE`。
- **libFLAC**（BSD-3）、**libusb**（LGPL-2.1+，仅非 Windows 后端）、
  **spdlog**（MIT）、ICU/zlib/其他 MinGW 运行库：各自许可证，均可再分发；
  MinGW 运行库适用 GCC Runtime Library Exception。
