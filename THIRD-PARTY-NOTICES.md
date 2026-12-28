# Third-party notices / 第三方组件声明

This package includes the following third-party components in addition to the
BydDdD 3.2.0 Enhanced source (GPL-3.0-or-later):

| Component | Version | Licence | Included files |
| --- | --- | --- | --- |
| FFmpeg | `ffmpeg-master-latest-win64-gpl-shared` build provided with the reference material (2026-11-20) | GPL-3.0-or-later | `ffmpeg/ffmpeg.exe`, `ffmpeg/ffprobe.exe`, `ffmpeg/*.dll`, `ffmpeg/LICENSE.txt` |
| fmedia | 1.23.1 win-x64 | BSD-2-Clause | `fmedia/` as supplied, including `fmedia/LICENSE` |
| Qt | 6.12.1 (UCRT64) | LGPL-3.0 / GPL-3.0 (Qt modules used under GPLv3 in this GPLv3 application) | Qt6*.dll, `platforms/`, `styles/`, `imageformats/`, `tls/`, `networkinformation/`, `generic/` |
| libFLAC | 1.5.0 | BSD-3-Clause | `libFLAC.dll`, `libogg-0.dll` |
| spdlog | 1.17.0 | MIT | `libspdlog-1.17.dll` |
| GoogleTest | 1.18.0 | BSD-3-Clause | test binaries only; not in the end-user package |
| libusb | — | LGPL-2.1-or-later | not required on Windows; WinUSB comes from Windows |

FFmpeg is a trademark of Fabrice Bellard, originator of the FFmpeg project.
The FFmpeg binary remains under its own GPLv3 licence as stated in
`ffmpeg/LICENSE.txt`. Source code for the exact FFmpeg build is available from
the FFmpeg project and the distributor of the supplied reference archive; the
reference archive used for this build is preserved in the project workspace.

The Domesday Duplicator name, original application source and documentation
are by Simon Inns and contributors, under GPLv3 / CC BY-SA 4.0 as applicable.
The original source and licence are preserved in the project tree.
