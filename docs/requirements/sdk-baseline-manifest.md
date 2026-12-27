# RV1126 SDK 参考基线来源与 commit hash 登记（manifest）

- 版本: v0.1（2026-12-27）—— 按用户批准的“参考基线方案”登记：官方内核仓库 + 社区 SDK 镜像两份，浅克隆到 `ref/sdk/rv1126/`（本地参考，不入库；`.gitignore` 规则 `ref/sdk/rv1126/*`）
- 检索与克隆日期: 2026-12-27（UTC+8）
- 说明: 本文件只记录实际执行克隆得到的事实（URL / 分支 / HEAD / 提交日期 / 体积 / 目录清单 / 内容佐证路径）；未取得的证据标“未核实”，不做推测。

## 基线一览

| # | 名称 | 来源 URL | 分支 | HEAD commit | 提交日期 | 最近提交标题 | 浅克隆 | 本地路径 | 磁盘占用（含 .git） |
|---|------|----------|------|-------------|----------|--------------|--------|----------|---------------------|
| 1 | Rockchip 官方内核（rockchip-linux/kernel） | https://github.com/rockchip-linux/kernel | `develop-6.1` | `77168c8d5ab82399f65a80e9f807b50ba37cf483` | 2026-07-29T01:57:14Z | `arm64: dts: rockchip: rv1126bp-evb-v14: switch Bluetooth to RK960 serdev` | 是（`--depth 1`，`git rev-parse --is-shallow-repository` = true） | `ref/sdk/rv1126/rockchip-linux-kernel` | 1658 MB（其中 `.git` 285 MB，工作树 1373 MB） |
| 2 | 社区 SDK 镜像（OpenHD/OpenHD-RV1126-OS） | https://github.com/OpenHD/OpenHD-RV1126-OS | `main` | `978fc46d9f0e8a41af857021f01fb5bec2c9fa28` | 2025-04-22T23:52:21+02:00 | `Update build_ohd.yml` | 是（`--depth 1`，`git rev-parse --is-shallow-repository` = true） | `ref/sdk/rv1126/OpenHD-RV1126-OS` | 4034 MB（其中 `.git` 1728 MB，工作树 2306 MB） |

体积口径：PowerShell 对目录下全部文件（含 `.git`）的 `Length` 求和，四舍五入到 MB；非 `du` 块占用值。

## 顶层目录清单（前 20 项）

### 1. rockchip-linux/kernel @ `77168c8d5`

目录（24 个，列前 20）：`arch`、`block`、`certs`、`crypto`、`Documentation`、`drivers`、`fs`、`include`、`init`、`io_uring`、`ipc`、`kernel`、`lib`、`LICENSES`、`mm`、`net`、`rust`、`samples`、`scripts`、`security`（其余：`sound`、`tools`、`usr`、`virt`）。顶层文件含 `Makefile`、`Kbuild`、`Kconfig`、`README`、`COPYING`、`boot.its`、`logo.bmp` 等。

### 2. OpenHD/OpenHD-RV1126-OS @ `978fc46d9`

目录（13 个）：`.github`、`app`、`buildroot`、`defconfig_old`、`device`、`docs`、`external`、`kernel`、`prebuilds`、`prebuilts`、`rkbin`、`tools`、`u-boot`。顶层文件：`.gitignore`、`build.sh`、`envsetup.sh`、`init_OHD.sh`、`LICENSE`、`Makefile`、`README.md`、`rkflash.sh`、`rockdev`。

## 内容佐证（实际存在路径）

### 1. rockchip-linux/kernel

- DTS（arm64）：`arch/arm64/boot/dts/rockchip/rv1126b-evb-4x-cam.dtsi`、`arch/arm64/boot/dts/rockchip/rv1126b-evb-cam-csi0.dtsi`、`arch/arm64/boot/dts/rockchip/rv1126b-aoa.dtsi` 等（`arch/arm64/boot/dts/rockchip/*rv1126*` 共 95 个文件）
- DTS（arm）：`arch/arm/boot/dts/rv1126-ai-cam-ddr3-v1.dts`、`arch/arm/boot/dts/rv1126-38x38-v10-emmc.dts` 等（`arch/arm/boot/dts/*rv1126*` 共 98 个文件）
- 内核配置：`arch/arm/configs/rv1126_defconfig`、`arch/arm/configs/rv1126_uvc-spi-nand.config`、`arch/arm/configs/rv1126b_ipc.config`（`arch/arm/configs/*rv1126*` 共 37 个文件）

### 2. OpenHD/OpenHD-RV1126-OS

- `buildroot/configs/rockchip_rv1126_battery_evb_defconfig`、`buildroot/configs/rockchip_rv1126_evb_dualcam_tb_defconfig`（实际文件）
- `rkbin/RKBOOT/RV1126MINIALL.ini`（内含 `NAME=RV1126`、`Path1=bin/rv11/rv1126_ddr_784MHz_v1.10.bin` 等）
- `u-boot/` 为实际源码目录（`api`、`arch`、`board`、`cmd`、`common`、`configs`、`disk`、`doc`、`Documentation`、`drivers` 等，约 182 MB）；`rkbin/` 为实际目录（`bin`、`doc`、`img`、`RKBOOT`、`RKTRUST`、`scripts`、`tools` 等，约 60 MB）
- **注意**：`kernel/` 在仓库中是 gitlink（`git ls-files -s kernel` = `160000 c61943753dacb9c7cdd9f2280493a902b6e75ca7 0 kernel`），且仓库无 `.gitmodules`，克隆后 `kernel/` 目录为空——该子模块内容未取得（见“未核实点”）

## 克隆限制与本地已知偏差（Windows / NTFS，不影响 HEAD 与对象库）

1. **内核 clone 首次检出失败**：`error: invalid path 'drivers/gpu/drm/nouveau/nvkm/subdev/i2c/aux.c'`（Windows 保留设备名）。处理：
   - 用 sparse-checkout（非 cone）排除 3 个保留名路径：`drivers/gpu/drm/nouveau/nvkm/subdev/i2c/aux.c`、`drivers/gpu/drm/nouveau/nvkm/subdev/i2c/aux.h`、`include/soc/arc/aux.h`；
   - 以 `git -c core.protectNTFS=false read-tree -mu HEAD` 完成检出，索引与对象库完整（`HEAD` = 上表 commit，与 `origin/develop-6.1` 一致）。
2. **NTFS 大小写不敏感冲突**：内核仓库有 13 组同目录仅大小写不同的路径对（如 `include/uapi/linux/netfilter/xt_CONNMARK.h` vs `xt_connmark.h`、`net/netfilter/xt_HL.c` vs `xt_hl.c`、`xt_TCPMSS.c` vs `xt_tcpmss.c`、`tools/memory-model/litmus-tests/Z6.0+pooncelock+poonceLock+pombonce.litmus` vs `Z6.0+pooncelock+pooncelock+pombonce.litmus`），工作树每个冲突组只保留一个变体，`git status` 显示 13 个文件 `M`（`git diff` 与对象库无关，索引 blob 与 HEAD 一致）。
3. **OpenHD 仓库大小写冲突**：`buildroot/board/rockchip/common/robot/fs-overlay-64/usr/lib/` 下 `libMali.so` 与 `libmali.so` 仅大小写不同，工作树只保留一个，`git status` 显示 1 个文件 `M`。
4. 上述 `M` 为检出路径限制造成的显示项，不表示 HEAD 被修改；两份仓库 `git rev-parse HEAD` 与上表一致。

## 未核实点

- **官方 RV1126 SDK 整包下载页未找到**：本次仅取得 GitHub 上的官方内核仓库与社区镜像，未定位 Rockchip 官方完整 SDK（buildroot/uboot/rknpu 等打包）的公开下载 URL；如需整包，待后续检索确认。
- **OpenHD `kernel/` 子模块来源未核实**：仓库无 `.gitmodules`，仅能见 gitlink commit `c61943753dacb9c7cdd9f2280493a902b6e75ca7`，其远端 URL 与内容本次未取得。
- **OpenHD 镜像时效性**：HEAD 日期 2025-04-22，落后于内核仓库 HEAD（2026-07-29），作为 SDK 构建脚本/配置参考而非内核来源；未验证其构建可用性。
- **体积数值**为本地磁盘文件长度求和（含 `.git`），与 `du -sh` 块占用可能有差异；未执行完整 diff/构建校验。

## 复现命令

```bash
git clone --depth 1 --branch develop-6.1 https://github.com/rockchip-linux/kernel ref/sdk/rv1126/rockchip-linux-kernel
git clone --depth 1 https://github.com/OpenHD/OpenHD-RV1126-OS ref/sdk/rv1126/OpenHD-RV1126-OS
```
