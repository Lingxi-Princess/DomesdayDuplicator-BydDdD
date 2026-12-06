# 发布到 GitHub 的步骤与文案

本文件是发布清单：仓库/分支策略、不能提交的东西、各文档在哪、以及可直接
粘贴到 GitHub 的文案（仓库描述、Topics、Release 标题与说明、校验值）。

## 1. 仓库与分支策略

两种都可行，按你的目标选：

**A. 独立仓库（推荐，最简单）**

把本项目目录（`bydddd/` 的全部内容）作为仓库根提交：

```bash
cd bydddd
git init
git add .
git commit -m "BydDdD 3.2.0: synchronized audio capture, LDS output, Chinese UI, firmware downgrade tool"
git branch -M main
git remote add origin https://github.com/<账号>/BydDdD.git
git push -u origin main
```

**B. 上游 fork 的分支**

从 `https://github.com/Domesday86/DomesdayDuplicator` fork，在分支（例如
`bydddd`）中把本项目作为 `bydddd/` 目录提交，保留上游历史与根目录的
`LICENSE`、`AGENTS.md`。这样 GPL 源码溯源最清晰，也方便日后与上游同步。

要求（两种都要）：

- `LICENSE`（GPL-3.0 全文）、`NOTICE`、`THIRD-PARTY-NOTICES.md` 在仓库中；
- 提交信息只描述改动（**不出现任何工具/厂商署名**，遵守上游 AGENTS.md
  Rule 2）；
- 不强行推送、不改写历史、不删除分支，除非明确要求。

## 2. 不要提交的内容

- 上游成品程序与 DLL（`Domesday Duplicator/` 参考包）、`dd dfw` 之类二进制；
- 构建产物：`build/`、`dist/`、`wix-build/`、`*.wixpdb`、`*.obj`；
- 打包输入：`ffmpeg-*/`、`fmedia/`、`wix/`、`旧固件/`（这些放在 Release
  资产或构建机本地，不入库）；
- 个人配置、采集样张、截图草稿。

`.gitignore` 已放在项目根，覆盖以上目录。

## 3. 仓库 About 文案

GitHub 的 Description 是纯文本、上限 350 字符，会出现在仓库标题下与搜索结果里。
好的写法是：**是什么 + 给谁用 + 3–4 个差异点 + 非官方**，不写营销词、不写版本
承诺、不写工具名。

**Description（英文，推荐，217 字符）**

> Unofficial Windows enhancement of the Domesday Duplicator capture application (GUI 3.2.0): synchronized audio capture via FFmpeg or fmedia, packed 10-bit .lds output, Chinese/English UI, and a firmware downgrade tool.

备选：

- **短版（181 字符）**，用于 GitHub 个人主页、论坛签名等空间紧张处：

  > Unofficial Windows build of the Domesday Duplicator GUI 3.2.0 with synchronized audio capture (FFmpeg/fmedia), packed 10-bit .lds output, a Chinese UI and a firmware downgrade tool.

- **差异点前置（186 字符）**，用于搜索结果里先亮出能力：

  > Synchronized audio capture, packed 10-bit .lds output, a Chinese UI and a firmware downgrade tool for the Domesday Duplicator LaserDisc RF sampler. Unofficial Windows build of GUI 3.2.0.

- **极短（151 字符）**：

  > Unofficial Windows build of the Domesday Duplicator GUI 3.2.0 with synchronized audio capture, .lds output, a Chinese UI and a firmware downgrade tool.

**Description（中文，放在 README 首段与中文发布页）**

> Domesday Duplicator 采集程序（GUI 3.2.0）的 Windows 增强版：ffmpeg/fmedia
> 同步音频采集、打包 10 位 `.lds`、中英文界面，以及能把固件降级到 3.1.0/3.0
> 的工具。非官方构建，详见 NOTICE。

**Website（About 的链接字段）**：留空，或指向本仓库的 Releases 页面——
它比任何产品页都更能回答"在哪里下载"。**不建议**指向第三方网盘。

**README 第一行**：与 Description 保持一致（搜索引擎与访客看到的是同一句话），
紧接着一段写"非官方"与 NOTICE 链接。

**Topics（逐个添加）**

```
laserdisc  ld-decode  domesday-duplicator  rf-capture  usb3  qt6  windows
flac  lds  audio-capture  ffmpeg  fmedia  firmware-downgrade  preservation
```

## 4. Release 文案

**标题**：`BydDdD 3.2.0（基于上游 GUI 3.2.0 / bb2e11aa）`

**说明正文（英文 + 中文，可直接粘贴）**

```markdown
BydDdD 3.2.0 — Windows enhancement of the Domesday Duplicator capture
application (GUI 3.2.0, upstream commit bb2e11aa).

### Highlights
- Synchronized audio capture through FFmpeg (dshow) or fmedia (WASAPI),
  16/24/32-bit depth, and a signed sync offset (−5000…+5000 ms).
- Packed 10-bit `.lds` RF output (exact inverse of ld-decode's
  `unpack_data_4_40`) beside FLAC and uncompressed s16.
- Chinese/English interface, switchable at run time.
- Firmware downgrade tool: signed 3.1.0 bundle, or the original 3.0 FX3
  image plus Quartus instructions for its FPGA gateware.
- Portable folder and WiX MSI, both self-contained (Qt/MinGW runtime,
  bundled FFmpeg and fmedia, prepared firmware sets).

### Artifacts
- `BydDdD-3.2.0-win64.zip` — portable folder
- `BydDdD-3.2.0-windows-x64.msi` — installer

SHA-256:
    <填写 zip 的 SHA-256>
    <填写 msi 的 SHA-256>

### Licence and compliance
GPL-3.0-or-later. This is an unofficial build; see NOTICE. The bundled
FFmpeg is a GPL-3.0 binary: its corresponding source is <填写构建来源与
源码链接>. Qt is LGPL-3.0 and dynamically linked; see THIRD-PARTY-NOTICES.md.

### Cautions
- The firmware upgrade path commits atomically, but keep the device powered
  during an update.
- A 3.0 downgrade is one-way without physical access: returning to 3.2.0
  needs jumper J4 (PMODE) fitted.
```

中文摘要（放在同一 Release 说明末尾）：

```markdown
### 中文说明
本次发布为 BydDdD 3.2.0（基于上游 GUI 3.2.0 / bb2e11aa）：新增
ffmpeg/fmedia 同步音频采集（位深 16/24/32 位、有符号同步偏移）、打包
10 位 .lds、中英文界面、固件降级工具（3.1.0 与 3.0），并提供绿色包与 MSI。
本软件为非官方修改版，许可证 GPL-3.0-or-later；随包 FFmpeg 为 GPL-3.0
构建，其对应源码获取方式见发布说明。降级到 3.0 后恢复 3.2.0 需插上
J4（PMODE）跳线。
```

## 5. 发布前检查

- [ ] `LICENSE`、`NOTICE`、`THIRD-PARTY-NOTICES.md` 在仓库中，且 About 里
      注明"非官方"；
- [ ] 所有新文件带 SPDX 头（见 CONTRIBUTING.md）；
- [ ] `CHANGELOG.md` 有本次版本条目；
- [ ] `ctest --test-dir build --label-exclude hil` 全绿；
- [ ] 二进制 Release 附 SHA-256，且 FFmpeg 源码义务已落实
      （THIRD-PARTY-NOTICES.md 的三种做法之一）；
- [ ] Release 资产只有 zip、msi（以及可选的 `firmware/` 单独压缩包），
      不含调试符号与 obj；
- [ ] 文案中没有工具/厂商署名，没有"官方""授权"等误导性措辞；
- [ ] 截图（可选）：主窗口中文界面、音频面板、固件降级对话框，放入
      `docs/screenshots/` 并在 README 引用。

## 6. 生成校验值

```powershell
Get-FileHash .\dist\BydDdD-3.2.0-win64.zip -Algorithm SHA256
Get-FileHash .\dist\BydDdD-3.2.0-windows-x64.msi -Algorithm SHA256
```

把结果填进 Release 说明的 SHA-256 段落。发布命令（安装并登录 `gh` 后）：

```bash
gh release create v3.2.0 \
  dist/BydDdD-3.2.0-win64.zip dist/BydDdD-3.2.0-windows-x64.msi \
  --title "BydDdD 3.2.0" --notes-file RELEASE-NOTES.md
```
