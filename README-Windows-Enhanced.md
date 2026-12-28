# BydDdD 3.2.0 Windows 增强版

本项目以 **Domesday Duplicator GUI 3.2.0** 的参考源码（`DomesdayDuplicator-gui-v3.2.0.zip`）
为基础，面向 Windows x64 增加了三项功能，并保留原版的 RF 监听、FLAC / 无压缩采集、
自动采集、播放器遥控、固件更新与启动向导等功能。

程序文件名为 **BydDdD.exe**，窗口标题为“BydDdD 3.2.0 Enhanced / BydDdD 3.2.0 增强版”，
设置保存在独立的 `BydDdD` 配置下，可与原版程序并存。软件许可证仍为 GPLv3。

**Windows 增强版编译与修改署名：** 灵希公主（Lingxi-Princess）使用 DeepSeek Harness
编译并修改（同样显示在“关于”对话框中）。

## 界面预览

中文主窗口（“音频同步”位于采集面板）：
![BydDdD 3.2.0 增强版中文界面](docs/windows-enhanced/main-window-zh.png)

音频同步设置（FFmpeg / fmedia、声卡输入、格式、采样率、声道数）：
![音频同步设置](docs/windows-enhanced/ui-audio-sync-zh.png)

英文主窗口见 [main-window-en.png](docs/windows-enhanced/main-window-en.png)。
截图来自程序自身的 `--ui-snapshot` 渲染，不是合成图片。

## 1. 10-bit 打包 `.lds` RF 采集

“采集”面板的“格式”列表现在有三种输出：

| 格式 | 默认后缀 | 说明 |
| --- | --- | --- |
| FLAC | `.ddd.flac` | 原版默认格式，标签中带采集溯源信息 |
| **10-bit packed** | `.lds` | **新增**：ld-decode 使用的 4 个 10-bit 样本 / 5 字节格式 |
| Uncompressed | `.ddd.s16` | 原版无压缩有符号 16-bit 格式 |

`.lds` 的位布局与 ld-decode 的
[`lddecode/lds.py`](https://github.com/happycube/ld-decode/blob/main/lddecode/lds.py)
一致：每个无符号 10-bit 转换器码（0–1023）占 10 位，四个码连续低位优先装入 5 个字节，
没有文件头、没有压缩、没有量化损失。写入器 `LdsSink` 直接从设备数据流取低 10 位，
不经过 s16 的 16 倍缩放；处理 40 MSPS 数据时每 65,536 个样本批量写盘。

一个 `.lds` 文件要求样本数为 4 的倍数。采集在非 4 的倍数处结束时，`Finish()` 最多补
3 个中位值 512 的样本以凑满最后一组，绝不丢弃真实样本；“已写样本数”和 `.ddd.yaml`
中的 `samples` 仍只计真实采集样本。文件字节数因此总是 5 的倍数。

离线测试数据检查（“工具 → 测试数据 → 分析测试数据…”以及
`--analyse-test-data`）现在也识别并读取 `.lds`。FLAC、s16 的读写保持不变。
命令行可使用 `--output-format lds`。

格式实现位于：

- `ddd-gui/src/capture/lds_format.h`：打包/解包位操作
- `ddd-gui/src/capture/lds_sink.h/.cpp`：流式写入器
- `ddd-gui/src/capture/capture_reader.h/.cpp`：`.lds` 读取
- `ddd-gui/tests/golden/test_lds_round_trip.cpp`：固定向量、全 10-bit 值、跨缓冲区边界、
  末尾补齐与读取测试

## 2. 用声卡同步采集音频（FFmpeg 或 fmedia，仅音频）

**不采集视频。** 程序不会打开摄像头、视频采集卡或任何视频设备；发送给 FFmpeg 的命令行含
`-vn`，fmedia 只按音频输入启动。这里的“同步”是 **同一次 RF 采集的同步启停**，不是把声卡
变成共享采样时钟。

在“采集”面板点击全宽的 **“音频同步设置…”** 按钮（英文界面
**Audio sync settings…**），或从菜单 **工具 → 音频 → 音频同步**（英文界面
**Tools → Audio → Synchronized audio…**）进入。该按钮现在位于“开始采集 / 自动采集”
按钮下方，不再缩在表单的“音频同步”一行里；启用音频同步后按钮会高亮，
表单中的“音频同步”状态行显示当前录音程序、输入与格式：

1. 勾选“每次 RF 采集时同时采集声卡音频”；
2. 选择录音程序：
   - **FFmpeg — DirectShow**：设备列表来自 `ffmpeg -list_devices true -f dshow -i dummy`，
     输入为 `audio=<设备名>`；
   - **fmedia — WASAPI**：设备列表来自 `fmedia --list-dev`，`#1`、`#2`… 对应
     `--dev-capture=N`，`0` 是系统默认输入；
3. 选择输入设备（FFmpeg 也可手动输入设备名）；点击“刷新”重新枚举；
4. 选择音频格式：FLAC（默认，无损）、WAV、MP3 或 M4A（AAC 192 kbit/s）；
5. 可选采样率（设备默认 / 44.1k / 48k / 96k / 192k Hz）和声道数（设备默认 / 单声道 / 立体声）；
6. 点击“确定”保存。之后每次开始 RF 采集都会同时录下声卡音频；关闭勾选则只采 RF。

音频文件放在 RF 文件旁，名为 `<RF 文件名去掉 .ddd.flac/.ddd.s16/.lds>.audio.<扩展名>`；
例如 `Side 1.lds` → `Side 1.audio.flac`。若同名文件已存在，自动改用 `Side 1 (1).audio.flac`，
不覆盖旧文件。`.ddd.yaml` 的 `audio_sync.file` 记录实际文件名。

### 同步生命周期

1. 开始采集时先创建 RF 文件，再启动 FFmpeg 或 fmedia；
2. 录音程序真正报告就绪后才接入 RF 数据写盘：
   - FFmpeg：看到 `Output #0` / `Press [q] to stop`；
   - fmedia：看到 `Recording... Source:`；
3. 手动停止、到达“时长限制”或 RF 流结束/失败时：
   - 等 RF sink 在缓冲区边界完成并关闭；
   - 让录音程序有序结束——FFmpeg 向 stdin 写 `q`，fmedia 在本次采集独有的命名管道上
     发送 `--globcmd=stop`；5 秒内不退出才强制结束；
   - 等音频文件写完后才写 `.ddd.yaml` 并发出 `CaptureFinished`。
4. 若录音程序在就绪前失败：不开始 RF 采集，删除空的 RF 文件并报告错误；
5. 若录音程序在 RF 采集途中意外退出：同时停止 RF 采集，报告“音频采集已停止”，
   并把 `status: stopped_early`（正常退出但提前结束）或 `status: failed` 写入侧车。

`.ddd.yaml` 新增的 `audio_sync` 段示例：

```yaml
"audio_sync":
  "backend": "ffmpeg"                # ffmpeg 或 fmedia
  "format": "flac"                   # flac / wav / mp3 / m4a
  "file": "Side 1.audio.flac"
  "device": "Line In (High Definition Audio Device)"  # ffmpeg：设备名；fmedia：数字 id
  "sample_rate_hz": 48000            # 仅显式指定时出现
  "channels": 2                      # 仅显式指定时出现
  "started": true                    # 录音就绪且 RF sink 已接入
  "completed": true                  # 录音程序正常退出且有非空文件
  "status": "captured"               # captured / stopped_early / failed
  "detail": "Audio recording finished."
  "launched_unix_ms": 1797785904229
  "audio_ready_unix_ms": 1797785904881
  "rf_started_unix_ms": 1797785904881
  "rf_started_after_audio_ready_ms": 0
  "stop_requested_unix_ms": 1797785905856
  "finished_unix_ms": 1797785905910
  "wall_duration_seconds": 1.029
```

### 时序的准确含义

- RF 转换器（40 MHz）和声卡（通常 44.1/48/96 kHz）有各自的时钟。本程序保证两者的
  **启动/停止顺序**并记录墙钟（Unix 毫秒）锚点；不会声称两个文件拥有同一个采样时钟，
  也不会做重采样来“锁定”声卡时钟。
- `rf_started_after_audio_ready_ms = rf_started_unix_ms - audio_ready_unix_ms`，是“录音程序
  报告就绪”到“RF sink 接入”的间隔。它不包含录音程序自身输入缓冲的延迟；FFmpeg 的
  DirectShow 与 fmedia 的 WASAPI 都可能有数十到数百毫秒的启动缓冲。需要精确对齐时，
  请以实际声卡与播放器的回环校准（例如在镜头/画面同步点打标记），不要把它当作逐采样
  同步的硬件时间码。
- 停止时 RF 先完成，音频随后关闭；`wall_duration_seconds` 是录音就绪到录音结束的墙钟差，
  RF 时长以 `.lds` 的样本数 / 40 MSPS（或对应降采样率）为准。声卡时钟相对 RF 的长期漂移
  需在下游解码/编辑时处理。
- 本功能只采集声卡的录音输入。若要用“立体声混音 / loopback”录制系统播放，请先在
  Windows 声音设置中启用相应输入设备（FFmpeg/DirectShow 或 fmedia/WASAPI 以各自列出的
  设备为准）。

代码位置：

- `ddd-gui/src/capture/audio_sync.h/.cpp`：FFmpeg/fmedia 参数、设备列表解析（纯 C++，可单元测试）
- `ddd-gui/src/gui/audio_tool.cpp`：从程序旁 `ffmpeg/bin/ffmpeg.exe`、`fmedia/fmedia.exe`
  查找可执行文件（也可用环境变量 `BYDDDD_FFMPEG` / `BYDDDD_FMEDIA` 覆盖，或 PATH）
- `ddd-gui/src/gui/audio_device_probe.*`：异步设备枚举
- `ddd-gui/src/gui/audio_capture_session.*`：QProcess 生命周期、就绪标记、有序停止、超时
- `ddd-gui/src/gui/audio_sync_dialog.*`：设置界面
- `ddd-gui/src/gui/capture_controller.*`：与 RF 采集状态机的同步集成

## 3. 简体中文 / English 双语

- 默认 **跟随系统**：系统界面语言为中文时使用简体中文，否则英文；
- **视图 → 语言**（View → Language）可显式选择“跟随系统 / English / 简体中文”，设置会保存，
  下次启动生效（界面会提示重启）；
- 命令行 `--language en|zh_CN|auto` 可指定本次并保存为下次的界面语言；
- 主程序内嵌自己的 `bydddd_zh_CN.qm` 和 Qt 标准按钮的 `qtbase_zh_CN.qm`，不依赖系统是否
  安装了 Qt 语言包；窗口、面板、对话框、错误消息、播放器控制与更新向导均已翻译。
- 翻译源文件：`ddd-gui/translations/bydddd_zh_CN.ts`；编译后的 `.qm` 在
  `ddd-gui/src/gui/resources/i18n/`，由资源文件编译进 `ddd-gui.exe`。

实现：

- `ddd-gui/src/gui/interface_language.h/.cpp`：语言解析、QSettings 保存、QTranslator 加载
- `ddd-gui/tests/gui/unit/test_interface_language.cpp`：语言选择与内嵌词典测试
- `ddd-gui/src/gui/translation_catalog.cpp`：让 lupdate 能提取 `Translate()` 包装后的消息；
  实际运行时仍走原有翻译函数

## 快速使用

1. 解压 `BydDdD-3.2.0-Enhanced-win64.zip` 到不含受保护系统目录的位置（建议普通文件夹，
   不要单独移动 exe——`ffmpeg/`、`fmedia/` 和 DLL 需与它同目录）；
2. 双击 `BydDdD.exe`；
3. 在“采集”面板的“格式”中选择 **10-bit packed — .lds**；
4. 点击“采集”面板中的全宽“音频同步设置…”按钮（或“工具 → 音频 → 音频同步”），
   选择 FFmpeg 或 fmedia、声卡输入和音频格式，勾选启用后确定；
5. 接好 Domesday Duplicator 和声卡线路，点击“开始采集”；结束时点击“停止采集”；
6. 采集目录中出现三个文件：
   - `名称.lds`（4 样本/5 字节的 10-bit RF）
   - `名称.audio.flac`（或其他所选格式）
   - `名称.ddd.yaml`（采集元数据，含 `audio_sync` 锚点）

没有 Duplicator 硬件时，可先用现有测试中的合成 RF 源验证软件路径；真实硬件采集仍需
按原项目 `TESTING.md` 的硬件在环流程在装有设备的机器上验证。

## 构建（Windows x64，MSYS2 UCRT64）

与参考仓库的 Windows CI 相同，使用 MSYS2 **UCRT64** 工具链和 Qt 6：

```bash
pacman -S --needed --noconfirm \
  mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake \
  mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-pkgconf \
  mingw-w64-ucrt-x86_64-qt6-base mingw-w64-ucrt-x86_64-qt6-serialport \
  mingw-w64-ucrt-x86_64-qt6-tools mingw-w64-ucrt-x86_64-qt6-translations \
  mingw-w64-ucrt-x86_64-flac mingw-w64-ucrt-x86_64-libogg \
  mingw-w64-ucrt-x86_64-spdlog mingw-w64-ucrt-x86_64-gtest

cd ddd-gui
cmake -B build-ucrt -S . -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DDDD_ENABLE_CLANG_FORMAT=OFF -DDDD_ENABLE_CLANG_TIDY=OFF \
  -DDDD_COMMIT=bb2e11aa
cmake --build build-ucrt --parallel 8
```

本增强版的发布包把 `ddd-gui/build-ucrt/bin` 的 `ddd-gui.exe` 复制/改名为 `BydDdD.exe`，
附带 `ddd-update.exe`、`ddd-jtag.exe`、Qt 运行库与插件、`ffmpeg/`（`ffmpeg.exe` 与
分发的 DLL）、`fmedia/`（完整目录）。配置 `CMake` 时 `DDD_COMMIT` 可替换为实际提交号。
本源码副本不含 `.git`；若没有显式传入 `DDD_COMMIT`，CMake 会回退到参考构建
`bb2e11aa`（而不是 `unknown`），所以普通配置也会与原版 Build 保持对齐。

重新生成翻译（需要 Qt 的 `lupdate`/`lrelease`，例如 Qt 安装包中的工具）：

```powershell
lupdate -locations relative -no-obsolete ddd-gui\src\gui -ts ddd-gui\translations\bydddd_zh_CN.ts
lrelease ddd-gui\translations\bydddd_zh_CN.ts -qm ddd-gui\src\gui\resources\i18n\bydddd_zh_CN.qm
cmake --build ddd-gui\build-ucrt --parallel 8
```

翻译源里新增的 `QT_TRANSLATE_NOOP` 包装见 `translation_catalog.cpp`；只修改 UI 文本时，
先更新该目录再按上面两步重生成 `.qm`。发布包中不包含 `src/` 的构建临时文件，但源码完整
保存在本仓库副本中。

完整打包使用项目根目录的 `package-windows.ps1`（把 `-MSYS2Root`、`-FfmpegSource`、
`-FmediaSource` 指向你的安装位置；默认按同级 `deps/`、`dist/` 目录查找）。

## 验证记录

验证环境：Windows 10 22H2 x64；MSYS2 UCRT64，GCC 16.2.0，CMake 4.5.2，Qt 6.12.1，
FLAC 1.5.0，spdlog 1.17.0，GoogleTest 1.18.0。

- 软件测试（版本对齐、UI 调整及关于对话框署名更新后的构建）：在 `ddd-gui/build-ucrt` 串行运行
  `ctest --test-dir build-ucrt --output-on-failure -LE "hil|functional" --parallel 1`：
  **1932 项中 1929 项通过，3 项按设计在未设置环境变量时跳过（真实声卡后端测试与
  中文对话框/关于框快照），0 失败**；再运行 `ctest -L functional --parallel 3`：
  3 项合成 RF 满速吞吐测试全部通过。合计 **1935 项：1932 通过、3 跳过、0 失败**。
  其中 `ReferenceBuildTest` 校验 `Build = bb2e11aa` 并与参考固件/门阵列的 `bb2e11a` 匹配。
  并行运行时 Windows 上偶有测试临时文件被占用导致的清理失败，单独重跑即通过；这是原测试
  套件既有的文件锁竞争，未改动这些测试的语义。
- 真实声卡（仅音频）集成验证：
  - FFmpeg：麦克风 `麦克风 (USB Audio Device)`，48 kHz / 2 声道 / FLAC；与合成 RF 同时启停，
    产出 10-bit `.lds`、`.audio.flac`（ffprobe：FLAC 48 kHz/2ch，1.0 s）与含 `audio_sync` 的
    `.ddd.yaml`；
  - fmedia：`--dev-capture=1`（Line In），48 kHz / 2 声道 / FLAC；同样产出可读 FLAC 与侧车。
  - 两条路径均验证了录音程序就绪前不接 RF、停止顺序、元数据锚点和无残留录音进程。
- 没有真实 Domesday Duplicator USB 设备可用于硬件在环测试；合成 RF 的 USB 接口测试与
  原有 HIL 测试保留，硬件在环仍按上游流程执行。上述真实声卡测试不能替代 DDD 实机验证。
- 界面渲染通过程序自身的 `--ui-snapshot`（Qt `QWidget::grab()`）和 offscreen 平台验证，
  截图保存在 [docs/windows-enhanced](docs/windows-enhanced/)；英文、中文、自动语言、
  音频同步对话框与关于对话框均已检查，发布目录中的 `BydDdD.exe` 也实际启动并写出快照、
  `--version` 返回 `BydDdD bb2e11aa`。

## 构建版本对齐（Build / 固件）

按 `bench-material-3.2.0.zip` 中的参考材料对齐：

| 项目 | 版本 / 构建标识 |
| --- | --- |
| 原版 `ddd-gui.exe --version` | `ddd-gui bb2e11aa` |
| 参考 `firmware.img` / `firmware.elf` USB 描述符 | `Domesday Duplicator (bb2e11a)` |
| 参考固件调试启动信息 | `Domesday Duplicator FX3 Firmware - Build 0062` |
| 参考 FPGA 位流 `bitstream-provenance.txt` | `bb2e11a` |
| **本增强版 Build** | **`bb2e11aa`** |

本版以 `-DDDD_COMMIT=bb2e11aa` 构建。关于对话框显示 `Build: bb2e11aa`；
`BydDdD.exe --version` 输出 `BydDdD bb2e11aa`；日志和 `.ddd.yaml` 的
`application_version` 同为 `bb2e11aa`。参考固件与 FPGA 逻辑的 7 位 `bb2e11a`
与之是同一提交的前缀，现有 `CommitsMatch()` 会按共享前缀判为匹配。
详细证据、固件文件摘要与验证入口见
[REFERENCE-BUILD.md](REFERENCE-BUILD.md)。

![关于对话框：Build bb2e11aa 与参考固件 Build 0062 / bb2e11a](docs/windows-enhanced/ui-about-zh.png)

## 第三方组件与许可

- FFmpeg：GPLv3 构建（见随附 `ffmpeg/LICENSE.txt`；版本为参考材料中的
  `ffmpeg-master-latest-win64-gpl-shared`）。随包的分发 DLL 与 `ffmpeg.exe` 来自用户提供的
  原压缩包；FFmpeg 源代码可从 ffmpeg.org 获取，或向提供者索取对应版本源码。
- fmedia 1.23.1：BSD-2-Clause（见随附 `fmedia/LICENSE`）。
- Qt 6.12.1、libFLAC、libogg、spdlog、GoogleTest：各自原许可证；主程序遵循 GPLv3
  （见随附 `LICENSE.txt`）。
- 原有 Domesday Duplicator 源码版权归 Simon Inns 和贡献者；本项目保留原许可证与署名。
