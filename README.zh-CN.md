# BydDdD

[Domesday Duplicator](https://github.com/Domesday86/DomesdayDuplicator)
采集程序（GUI 3.2.0）的 Windows 增强版：**ffmpeg / fmedia 同步音频采集**、
**打包 10 位 `.lds`** 输出、**中英文界面**，以及**固件降级工具**。

BydDdD 是**非官方**修改版，与 Simon Inns 及 Domesday86 项目无隶属关系、
未获背书，详见 [NOTICE](NOTICE)。

English: [README.md](README.md)

## 功能

保留上游采集程序的全部能力（USB 3.0 上 4000 万采样/秒、10 位分辨率的
LaserDisc 射频采集，监视模式，频谱/波形/幅度分析，LD 播放机控制，固件更新），
并新增：

| 功能 | 说明 |
|---|---|
| **同步音频采集** | 与 RF 采集同起同停，文件写在采集文件旁（`.audio.flac` / `.audio.wav`）。后端可选 **ffmpeg**（dshow）或 **fmedia**（WASAPI）。 |
| **音频位深** | 16 / 24 / 32 位（FLAC 上限 24 位以保证通读；WAV 支持全部三种）。 |
| **同步偏移** | −5000 … +5000 毫秒（默认 +500）。正值**延后**：录音器在采集开始后等待该时长才启动，音频从那一刻的采样开始；负值**提前**：录音器在采集基准时刻立即启动，采样随后延迟同样时长才开始。 |
| **音频监视** | 状态、时长、文件大小与路径；fmedia 后端另有左右声道实时电平。**测试录音**按钮可免采集验证输入链路。 |
| **打包 10 位 `.lds`** | RF 采集可选 `.ddd.flac`（默认）、`.ddd.lds`（4 样本/5 字节，与 ld-decode 的 `unpack_data_4_40` 严格互逆）或 `.ddd.s16`（无压缩）。`.lds` 亦被分析面板读回。 |
| **中英文界面** | 设置 → 语言即时切换；BydDdD 自有的面板、对话框与向导全部即时重译，共 1060 条翻译。 |
| **固件降级工具** | 为使用 3.2.0 以下的软件而刷回旧固件：安装签名的 3.1.0 包，或写入原始 3.0 FX3 镜像（FPGA 门阵列程序给 Quartus 步骤）。提供命令行工具与应用内对话框。 |
| **Windows 打包** | 绿色包（Qt/MinGW 运行库、ffmpeg 与 fmedia、固件包）、WiX MSI，以及可执行文件内嵌图标。 |

## 安装

两种方式，均为自包含：

- **MSI**——`BydDdD-<版本>-windows-x64.msi`，安装到 `Program Files\BydDdD`，
  创建开始菜单快捷方式；perMachine，安装时 Windows 会请求一次提权。
- **绿色包**——解压 `BydDdD-<版本>-win64.zip` 到任意目录，运行 `BydDdD.exe`。

不含设备驱动：请用 [Zadig](https://zadig.akeo.ie/) 给 Duplicator 绑定
WinUSB 驱动（与上游相同）。

## 快速开始

1. 连接 Duplicator，启动程序。
2. **采集**面板选择 RF 格式（FLAC / LDS 10 位 / 无压缩 s16）与速率
   （LaserDisc 40 MSPS，VHS 20 MSPS）。
3. **音频**面板（可选）：勾选「与采集同步录制音频」，选择后端与输入设备
   （播放机音频输出接线路/麦克风输入）、格式、采样率、声道、位深与同步偏移；
   可先点「测试录音」验证链路。
4. 点「开始采集」，音频随之开始与停止。
5. 停止后，RF 文件与其 `.audio.*` 音频文件并列生成。

## 固件降级

要使用 3.2.0 以下的软件，板子需要刷入对应固件。发行包同时携带两套固件与
两种刷写入口：

- **应用内**：工具 → 固件 → **固件降级…**
- **命令行**：`BydDdD-downgrade --list`，然后
  `BydDdD-downgrade --3.1.0 --yes` 或 `BydDdD-downgrade --3.0 --yes`
  （先加 `--dry-run` 预演；破坏性操作必须加 `--yes`）。

要点：

- **3.1.0** 是签名发布包，常规升级通道会验证并同时安装固件与门阵列程序。
- **3.0** 早于更新机制：FX3 镜像经由当前运行的固件写入；FPGA 门阵列程序是
  Quartus 的 `.jic`，需通过 DE0-Nano 板载 USB-Blaster 一次性写入（工具会
  自动调用已安装的 `quartus_pgm`，否则打印确切命令）。
- 从 3.0 恢复 3.2.0：需插上 **J4（PMODE）跳线**并重新安装 3.2.0 包。

详见 [docs/USAGE.zh-CN.md](docs/USAGE.zh-CN.md#5-固件降级)。

## 构建

Windows + MSYS2 UCRT64（与上游 Windows 构建相同的工具链）。简短版：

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

打包输入与发布流程见 [docs/BUILD.md](docs/BUILD.md)。

## 测试

上游测试套件以及 BydDdD 自有测试（.lds 打包与 ld-decode 布局对照、音频命令
构造与解析、同步偏移的延迟启动、降级工具命令行、音频面板与降级对话框）。
最近一次本机运行：**1316 项通过**（引擎 363、金标 24、GUI 单元 495、
Widget 434）；10 项依赖硬件的测试标记为 `hil`，无设备时排除。

## 目录结构

```
CMakeLists.txt          构建定义（引擎 / Qt 层 / 工具）
src/capture/            采集引擎——Qt-free；含 .lds 写入器、音频命令构造与
                        解析、固件降级 Runner
src/analysis/           显示数学
src/player/             LaserDisc 播放机协议
src/gui/                Qt 层：窗口、面板、对话框、翻译
src/downgrade-cli/      BydDdD-downgrade
src/update-cli/         BydDdD-update
src/jtag-cli/           BydDdD-jtag（调试工具）
tests/                  单元 / 金标 / 功能 / Widget 测试
docs/                   用户手册、构建与发布说明
```

## 许可

GPL-3.0-or-later，继承自上游项目。见 [LICENSE](LICENSE)、
[NOTICE](NOTICE) 与 [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md)
（Qt、FFmpeg、fmedia 等；若再分发二进制，FFmpeg 的源码义务尤其重要）。
