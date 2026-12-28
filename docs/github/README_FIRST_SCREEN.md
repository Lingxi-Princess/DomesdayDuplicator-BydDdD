<!-- 把本文件内容复制到仓库根目录的 README.md 即可作为 GitHub 首屏。 -->

# BydDdD 3.2.0 Windows 增强版

> **Domesday Duplicator GUI 3.2.0 的非官方 Windows x64 增强分支。**
> 与 Domesday86 官方项目无隶属关系。原版项目：
> [Domesday86/DomesdayDuplicator](https://github.com/Domesday86/DomesdayDuplicator)。

**10-bit `.lds` RF 采集 · FFmpeg / fmedia 声卡音频同步采集（仅音频）· English / 简体中文**

**Build `bb2e11aa`**（与原版 3.2.0 对齐） · **参考固件** FX3 Firmware Build `0062` / `bb2e11a` · **License** GPL-3.0-or-later

[下载最新 Windows 发布包](https://github.com/OWNER/BydDdD-3.2.0-Enhanced/releases/latest) · [完整说明](README-Windows-Enhanced.md) · [Build 与固件对齐记录](REFERENCE-BUILD.md) · [第三方许可](THIRD-PARTY-NOTICES.md)

> 发布前把上方下载链接中的 `OWNER` 改为实际 GitHub 用户名或组织名。

![BydDdD 3.2.0 增强版中文界面](docs/windows-enhanced/main-window-zh.png)

## 三个主要增强

- **10-bit 打包 `.lds` RF 采集**  
  在“采集 → 格式”选择 `10-bit packed — .lds`，直接写出 ld-decode 使用的
  4 样本 / 5 字节格式：无压缩、无量化损失；离线测试数据检查也支持 `.lds`，
  命令行可用 `--output-format lds`。
- **声卡音频与 RF 采集同步启停**  
  点采集面板里醒目的全宽“音频同步设置…”按钮（或“工具 → 音频 → 音频同步”），
  选用 **FFmpeg（DirectShow）** 或 **fmedia（WASAPI）**、声卡输入和
  FLAC / WAV / MP3 / M4A。只录音频、**不打开视频设备**；录音程序就绪后才接入 RF，
  RF 文件关闭后再有序停止录音。
- **完整中英文界面**  
  “视图 → 语言”可选跟随系统 / English / 简体中文，也可用
  `--language en|zh_CN|auto`。应用内置中文翻译与 Qt 标准按钮语言包，无需另装。

## 音频同步文件与时间锚点

音频文件保存在 RF 文件旁，例如：

```text
Side 1.lds
Side 1.audio.flac
Side 1.ddd.yaml
```

`.ddd.yaml` 的 `audio_sync` 段记录所用后端、文件、设备、启停状态以及
`audio_ready_unix_ms`、`rf_started_unix_ms`、`stop_requested_unix_ms`、
`finished_unix_ms` 等墙钟锚点。RF 与声卡时钟独立：这是**同步启停 + 墙钟对账**，
不是共享采样时钟，也不等于硬件逐采样同步；启动缓冲与长期时钟漂移的说明见完整文档。

![音频同步设置](docs/windows-enhanced/ui-audio-sync-zh.png)

## 版本已与原版 3.2.0 对齐

| 项目 | 版本 / 构建标识 |
| --- | --- |
| 原版 `ddd-gui.exe --version` | `ddd-gui bb2e11aa` |
| 增强版 `BydDdD.exe --version` | `BydDdD bb2e11aa` |
| 关于对话框 Build | **`bb2e11aa`** |
| 参考固件 | `Domesday Duplicator FX3 Firmware - Build 0062` / USB 描述符 `(bb2e11a)` |
| 参考 FPGA 位流 | `bb2e11a` |

7 位固件标识 `bb2e11a` 与 8 位应用构建标识 `bb2e11aa` 是同一提交前缀，
应用中的 `CommitsMatch()` 会将它们判为匹配。详见 [REFERENCE-BUILD.md](REFERENCE-BUILD.md)。

![关于对话框](docs/windows-enhanced/ui-about-zh.png)

## 下载与运行

前往仓库的 **Releases** 页面下载 `BydDdD-3.2.0-Enhanced-win64.zip`
（约 113 MB，完整包内含 Qt 运行库、FFmpeg 与 fmedia）。
解压后保持目录结构，运行 `BydDdD.exe`。

1. 在“采集 → 格式”选择 `10-bit packed — .lds`；
2. 点“音频同步设置…”，勾选启用并选择录音程序、声卡输入与音频格式；
3. 接好设备后点“开始采集”，结束时点“停止采集”。

当前发布包 SHA-256：
`6d21bc6c621f13937588aa26ef3811db1e106cc8982d243e5ed5d302fd9c9f83`。

## 验证范围

- 非 HIL 回归：1932 项中 1929 项通过，3 项按设计需要额外环境变量而跳过；另 3 项
  合成 RF 满速吞吐测试通过。
- 已用真实声卡分别验证 FFmpeg（DirectShow）与 fmedia（WASAPI）的同步采集流程。
- 未在真实 Domesday Duplicator USB 硬件上执行 HIL 采集；硬件在环验证仍应按
  上游 `TESTING.md` 进行。

## 构建与文档

- [完整使用与同步时序说明](README-Windows-Enhanced.md)
- [Build / 固件对齐证据](REFERENCE-BUILD.md)
- [第三方组件声明](THIRD-PARTY-NOTICES.md)
- [GitHub 发布文案与清单](GITHUB-PUBLISHING.md)

## 署名与许可

Windows 增强版由 **灵希公主（Lingxi-Princess）使用 DeepSeek Harness 编译并修改**。

原版 Domesday Duplicator 的版权与署名归 Simon Inns 及贡献者所有。
本增强分支遵循 **GPL-3.0-or-later**；随包 FFmpeg、fmedia、Qt 等组件遵循各自许可。
