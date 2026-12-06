# Building BydDdD

BydDdD builds with the **MSYS2 UCRT64** toolchain — the same toolchain the
upstream Windows packages use — and CMake/Ninja.

## 1. Toolchain

Install MSYS2 (https://www.msys2.org/), then in a UCRT64 shell:

```bash
pacman -S --noconfirm \
  mingw-w64-ucrt-x86_64-toolchain \
  mingw-w64-ucrt-x86_64-cmake \
  mingw-w64-ucrt-x86_64-ninja \
  mingw-w64-ucrt-x86_64-pkgconf \
  mingw-w64-ucrt-x86_64-qt6-base \
  mingw-w64-ucrt-x86_64-qt6-serialport \
  mingw-w64-ucrt-x86_64-qt6-tools \
  mingw-w64-ucrt-x86_64-libusb \
  mingw-w64-ucrt-x86_64-flac \
  mingw-w64-ucrt-x86_64-libogg \
  mingw-w64-ucrt-x86_64-spdlog \
  mingw-w64-ucrt-x86_64-gtest
```

`qt6-tools` provides `lrelease` (the interface translations) and the Qt
Linguist CMake package. `libusb` is needed only by the non-Windows backend;
the Windows build uses WinUSB/Win32 APIs.

## 2. Configure and build

```bash
cmake -B build -S . -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build
```

The executables land in `build/bin`:

| Binary | Purpose |
|---|---|
| `BydDdD.exe` | the application |
| `BydDdD-update.exe` | headless bundle installer (`--dry-run` included) |
| `BydDdD-jtag.exe` | SVF/JTAG bench tool |
| `BydDdD-downgrade.exe` | firmware downgrade tool |

Useful configure options:

| Option | Meaning |
|---|---|
| `-DDDD_COMMIT=<hash>` | the build stamp shown in About and `--version`; releases use `bb2e11aa` |
| `-DBUILD_TESTING=OFF` | skip the test targets |
| `-DDDD_ENABLE_CLANG_FORMAT=OFF` / `-DDDD_ENABLE_CLANG_TIDY=OFF` | skip the style gates on machines without clang tools (they are skipped automatically when not installed) |
| `-DDDD_RELEASE_UPDATE_KEY_FILE=<pem>` | pin a release update-signing key (see below) |
| `-DDDD_BUNDLED_UPDATE_FILE=<dddfw>` | copy an update bundle beside the executable as `update.dddfw` |

The release key is the upstream `tools/keys/release.pub`; without it the
build accepts development bundles only and the update page says so.

## 3. Tests

```bash
ctest --test-dir build --output-on-failure --label-exclude hil
```

`hil` marks the ten tests that need a device attached. The suite covers the
engine (LDS packing against ld-decode's layout, audio command construction
and parsing, the sync offset, the downgrade command line), the golden
formats, the GUI unit layer and the widget layer.

## 4. Packaging (portable folder and MSI)

The packaging scripts live in the development tree **beside** this project,
not in it, because they stage third-party binaries and firmware that this
repository does not carry. Expected layout:

```
<workspace>/
├── bydddd/                                   this project
├── ffmpeg-master-latest-win64-gpl-shared/    FFmpeg (gpl-shared layout), bin/ used
├── fmedia/                                   fmedia, BSD-2
├── 旧固件/                                    the 3.0 and 3.1.0 firmware sets
├── wix/                                      WiX Toolset v3 binaries (wix311-binaries.zip)
├── build-bydddd.ps1                          configure, build, test, stage, zip, MSI
└── stage-bydddd.sh                           the staging half
```

Then, from a PowerShell prompt in the workspace:

```powershell
powershell -ExecutionPolicy Bypass -File .\build-bydddd.ps1
# or, to re-stage what is already built:
powershell -ExecutionPolicy Bypass -File .\build-bydddd.ps1 -SkipBuild -SkipTests
```

Outputs, under `dist/`:

- `BydDdD-3.2.0-win64/` — the portable folder: executable, Qt/MinGW runtime,
  `tools/ffmpeg`, `tools/fmedia`, `firmware/3.0`, `firmware/3.1`,
  `update.dddfw`, the two downgrade `.cmd` wrappers and a README.
- `BydDdD-3.2.0-win64.zip` — the same, zipped.
- `BydDdD-3.2.0-windows-x64.msi` — WiX v3 installer (`Program Files\BydDdD`,
  Start Menu shortcut, per-machine).

The MSI is built from `packaging/windows/bydddd.wxs` with heat/candle/light;
see the script for the exact arguments. `-InstallTest` performs an
install → launch → uninstall cycle and needs an elevated shell.

## 5. Translations

The Chinese translation lives in `src/gui/translations/bydddd_zh_CN.ts` and
is compiled by `lrelease` at build time into the executable's resources
(`qt_add_translations` in `src/gui/CMakeLists.txt`). Add new entries there;
Qt 6.9 uses the fully qualified class name as the context
(`ddd::gui::MyDialog`). Strings translated through the local `Translate()`
helpers in `update_text.cpp`, `bringup_text.cpp`, `firmware_text.cpp`,
`update_steps.cpp`, `statistics_presenter.cpp` and
`capture_failure_presenter.cpp` are not visible to `lupdate` — their
contexts are maintained by hand in the `.ts` file and must not be removed.
