# 3.2.0 构建版本对齐记录

参考材料：`bench-material-3.2.0.zip`

- 大小：1,062,479 字节
- SHA-256：`57b9848ef6ae0bb1aaa9e326f0ab07a3f280b924d91c4548b52f6db11cd03ae2`

## 参考材料里的版本信息

| 来源 | 观察到的版本/构建信息 |
| --- | --- |
| 原版预构建程序 `Domesday Duplicator\ddd-gui.exe --version` | `ddd-gui bb2e11aa` |
| 参考固件 `firmware.img` / `firmware.elf` 的调试启动信息 | `Domesday Duplicator FX3 Firmware - Build 0062` |
| 参考固件的 USB 产品字符串（UTF-16LE） | `Domesday Duplicator (bb2e11a)` |
| `bitstream-provenance.txt` 的 `Source / commit` | `bb2e11a`（application 与 factory 同一提交） |
| `fx3-programmer-3.2.0-linux-x64` 文件名 | `3.2.0` |

参考固件文件摘要：

| 文件 | SHA-256 |
| --- | --- |
| `firmware.img` | `d1f6488a8eea2ae4bf6aeda009e2ece3bb2ad4eb06a7156574b1b1949125dbf7` |
| `firmware.elf` | `d435afd6496cf2a378c9b1487f0e22c6bd40f6826e5fdd2dde3dfe3b4c74cc86` |
| `DomesdayDuplicatorProvisioning.jic` | `d704dc7c5412b224acf7f973a9a1d663ccec79d5144eaaabbab254172884b83b` |

## 对齐方式

Windows 增强版以 `-DDDD_COMMIT=bb2e11aa` 配置和构建，因此：

- 关于对话框的 `Build:` 为 **`bb2e11aa`**；
- `BydDdD.exe --version` 输出 `BydDdD bb2e11aa`（与原版 `ddd-gui bb2e11aa` 使用同一构建标识；
  程序显示名仍为 BydDdD 3.2.0 Enhanced）；
- 启动日志、更新与启动向导显示的应用版本，以及 `.ddd.yaml` 的
  `application_version` 都是 `bb2e11aa`；
- 参考固件用 7 位前缀 `bb2e11a`，参考 FPGA 逻辑也是 `bb2e11a`。现有
  `CommitsMatch()` 按双方最长公共前缀（最多 8 位、至少 7 位）比较，所以
  `bb2e11aa` 与 `bb2e11a` 被视为同一构建，固件/门阵列不会被误报为不匹配。

增强源码是在参考 3.2.0 源码之上修改的；此构建标识按任务要求与原版
及参考烧录材料对齐，不表示工作树逐字节等同于上游 `bb2e11aa`。附带功能的
差异见 [README-Windows-Enhanced.md](README-Windows-Enhanced.md)。

## 回归约束

- `ddd-gui/src/capture/bench_reference.h` 固定了参考标识；
- `ddd-gui/tests/gui/unit/test_reference_build.cpp` 校验应用 Build 等于
  `bb2e11aa`、`CommitsMatch()` 对参考固件/门阵列的 `bb2e11a` 返回 true，
  以及关于对话框同时显示对齐后的 Build 和固件参考信息；
- 本源码副本不带 `.git`；CMake 在无法从 git 取得提交时回退到
  `DDD_COMMIT=bb2e11aa`，因此普通配置也保持对齐。仍建议按
  [README-Windows-Enhanced.md](README-Windows-Enhanced.md) 的构建命令显式传入
  `-DDDD_COMMIT=bb2e11aa`；有真实 git 历史时 git 提交优先。

参考材料中的固件原文件仍位于工作区根目录的 `bench-material-3.2.0.zip`，
未修改；其中的 `.jic`/`.rpd`/`.sof` 与固件可用于配置与参考设备。
