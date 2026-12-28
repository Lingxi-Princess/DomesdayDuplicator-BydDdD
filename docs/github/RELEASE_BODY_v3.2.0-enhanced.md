> **Domesday Duplicator GUI 3.2.0 的非官方 Windows x64 增强版**
> 把 10-bit 打包 `.lds` RF 采集、声卡音频同步录制和中英文界面带进 3.2.0 的日常采集流程。

**Build:** `bb2e11aa`（对齐原版 3.2.0）  
**参考固件:** `Domesday Duplicator FX3 Firmware - Build 0062` · USB 描述符 `bb2e11a` · FPGA 位流 `bb2e11a`  
**许可证:** GPL-3.0-or-later · **平台:** Windows 10/11 x64

## 本版亮点

### 1. 10-bit 打包 `.lds` RF 采集

- “采集 → 格式”新增 `10-bit packed — .lds`：与 ld-decode 相同的 **4 个 10-bit 样本 / 5 字节**布局，无压缩、无量化损失。
- 直接取设备低 10 位，不经过 s16 放大；非 4 的倍数结尾最多补 3 个中位值 512 的样本，不丢真实样本。
- 离线测试数据检查（“工具 → 测试数据 → 分析测试数据…”及 `--analyse-test-data`）现在能读取 `.lds`。
- 命令行：`--output-format lds`。原 FLAC 与无压缩 `.ddd.s16` 保持可用。

### 2. 声卡音频与 RF 同步采集（仅音频，不带视频）

- 选择 **FFmpeg（DirectShow）** 或 **fmedia（WASAPI）**，选择声卡输入与 FLAC / WAV / MP3 / M4A 输出。
- 支持 44.1 / 48 / 96 / 192 kHz 采样率与单声道 / 立体声；默认沿用设备格式。
- 录音程序报告就绪后才接入 RF；停止时先等 RF sink 关闭，再有序停止录音程序（FFmpeg stdin `q`；fmedia 私有命名管道 `--globcmd=stop`）。
- 录音程序就绪前失败：不开始 RF，删除空的 RF 文件并报错；录音中途意外退出：停止 RF 并写入失败状态。
- 输出位于 RF 文件旁：`名称.lds`、`名称.audio.flac`、`名称.ddd.yaml`。
- `.ddd.yaml` 的 `audio_sync` 段记录 `backend`、`file`、`status`、`completed` 以及启动/就绪/RF 开始/停止请求/结束的 Unix 毫秒锚点。
- **只采集声卡音频，不打开任何视频设备。**
- 同步是“进程级同步启停 + 墙钟锚点”，RF 和声卡有独立时钟；它不是共享采样时钟，也不声称逐采样硬件同步。

### 3. English / 简体中文

- “视图 → 语言”可选跟随系统 / English / 简体中文，设置下次启动生效；也可用 `--language en|zh_CN|auto`。
- 主窗口、面板、采集/录音设置、错误消息、更新向导、播放器控制与关于对话框均已翻译；应用内嵌中文 `.qm` 与 Qt 标准按钮中文包。

### 4. 界面与 Build 对齐

- “音频同步设置…”改为采集面板内的**全宽按钮**（位于“开始采集 / 自动采集”下方），并增加“工具 → 音频 → 音频同步”菜单；启用后按钮高亮。
- Build 与原版对齐：关于对话框显示 `Build: bb2e11aa`，`BydDdD.exe --version` 输出 `BydDdD bb2e11aa`。
- 关于对话框同时显示参考固件 `FX3 Firmware - Build 0062` 与 `bb2e11a`（USB 描述符与 FPGA 位流溯源一致）。
- 关于对话框署名：**灵希公主（Lingxi-Princess）使用 DeepSeek Harness 编译并修改**。

## 下载

- **`BydDdD-3.2.0-Enhanced-win64.zip`** — 118,624,456 字节（约 113.1 MiB）
- **SHA-256:** `6d21bc6c621f13937588aa26ef3811db1e106cc8982d243e5ed5d302fd9c9f83`
- 发布页同时附 `SHA256SUMS.txt`。

PowerShell 校验：

```powershell
(Get-FileHash .\BydDdD-3.2.0-Enhanced-win64.zip -Algorithm SHA256).Hash
```

压缩包包含：`BydDdD.exe`、`ddd-update.exe`、`ddd-jtag.exe`、Qt 6.12.1 运行库与插件、
`ffmpeg/bin/ffmpeg.exe` + 所需 DLL、完整 `fmedia/`、中文/英文截图、说明文档与许可证。
源码可通过本仓库的 **Code → Download ZIP** 获取，或使用 GitHub 自动生成的源码归档。

## 快速开始

1. 解压整个发布包，保持 `ffmpeg/`、`fmedia/`、DLL 与 `BydDdD.exe` 同目录；双击 `BydDdD.exe`。
2. 在“采集 → 格式”选择 **10-bit packed — .lds**。
3. 点全宽的 **“音频同步设置…”**（或“工具 → 音频 → 音频同步”），勾选启用，选择 FFmpeg 或 fmedia、声卡输入、格式后确定。
4. 连接 Domesday Duplicator 与声卡线路，点“开始采集”；结束时点“停止采集”。
5. 在采集目录查看 `.lds`、`.audio.*` 与 `.ddd.yaml`。

## 验证记录

- 最终非 HIL、非吞吐测试串行运行：1932 项中 1929 项通过，3 项按设计在未设置环境变量时跳过，0 失败。
- 3 项合成 RF 满速吞吐测试全部通过。
- 已用真实声卡验证 FFmpeg（DirectShow）与 fmedia（WASAPI）两条录音链路：48 kHz / 2 声道 / FLAC、与合成 RF 同步启停，并检查生成文件与 `audio_sync` 元数据。
- 中文、英文、自动语言、音频同步对话框与关于对话框均通过程序自身渲染检查。
- **未在真实 Domesday Duplicator USB 硬件上执行 HIL 采集**；硬件在环流程仍需按上游 `TESTING.md` 在接有设备的机器上执行。

## 说明与边界

- 本发布是 **Domesday Duplicator GUI 3.2.0 的非官方 Windows 增强分支**，与 Domesday86 官方项目无隶属关系。
- Build 标识 `bb2e11aa` 按 `bench-material-3.2.0.zip` 对齐原版与参考固件（固件 7 位前缀 `bb2e11a` 由 `CommitsMatch()` 匹配）。增强源码在此之上有功能修改。
- 声卡与 RF 时钟独立；需要精确对齐时，请结合实际声卡/播放器回环延迟校准，并在下游处理长期漂移。
- 原版 Domesday Duplicator 源码、固件与文档署名归 Simon Inns 及贡献者；本分支遵循 GPL-3.0-or-later，并保留原许可证与第三方声明。
