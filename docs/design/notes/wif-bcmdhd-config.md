# WIF-05 bcmdhd 配置建议（PoC 文档，不改内核树）

- 状态: 文档级建议（WP-S3-WIF-05）；未改 `ref/**`、未改 defconfig、未编译内核/模块、未编 DTB → 构建/上板结果 **NOT_RUN**
- 上游: `docs/design/design.md` v0.4 §7 / ADR-09、`docs/design/unknowns.md`（UNK-WIF-05）、`docs/design/shared-resources.md`（SR-03/SR-06、CR-W1-03）、基线 `K:arch/arm/configs/rv1126_defconfig`、`K:drivers/net/wireless/rockchip_wlan/rkwifi/bcmdhd/`
- 口径: 只记录基线实测值与配置级建议；bcmdhd 驱动目录仅确认存在，**内部内容未审阅**（不再推导其 Kconfig 选项、固件文件名、芯片型号映射等）

## 1. 基线事实（实测）

| 项 | 基线 | 值 |
|---|---|---|
| 内核配置 | `K:arch/arm/configs/rv1126_defconfig:150` | `CONFIG_WL_ROCKCHIP=y` |
| 内核配置 | `K:arch/arm/configs/rv1126_defconfig:151` | `CONFIG_WIFI_BUILD_MODULE=y` |
| 内核配置 | `K:arch/arm/configs/rv1126_defconfig:152` | `# CONFIG_BCMDHD is not set` |
| 驱动目录 | `K:drivers/net/wireless/rockchip_wlan/rkwifi/bcmdhd/` | 存在（含 `include/` 与源码文件）；内容未审阅 |
| 主机接口 | `K:arch/arm/boot/dts/rv1126.dtsi:2415`（`sdio: dwmmc@ffc70000`） | `status = "disabled"`（`:2427`）；alias `mmc2 = &sdio`（`:35`） |

## 2. 启用建议（仅建议，合入走 CR 队列）

defconfig 属共享文件（SR-06），只能由共享 writer 经 CR 队列修改（REQ-SHR-05、ADR-14）。本文件不修改任何基线文件，也不声称任何构建结果。

1. `CONFIG_BCMDHD`：将 `rv1126_defconfig:152` 的 `# CONFIG_BCMDHD is not set` 改为启用。取 `=y` 还是 `=m`、所依赖的 Kconfig 选项与提示符，须由共享 writer 在审阅 `bcmdhd` 目录 Kconfig/Makefile 后据实决定（本次未审阅，不给结论）。
2. 同处 `:150` 的 `CONFIG_WL_ROCKCHIP=y` 与 `:151` 的 `CONFIG_WIFI_BUILD_MODULE=y` 已存在；它们与 `CONFIG_BCMDHD` 的依赖/互斥关系未审阅，建议合入前连同 `CONFIG_BCMDHD` 一并核对，不得在未核对前改动这两项。
3. 模组固件/NVRAM 文件与 `wifi_chip_type` 的对应（`rv1126-evb-v10.dtsi:197` 的 `"ap6255"`、`rv1126-bat-ipc-v10.dts:151` 的 `"ap6203"` 均为样例，P-WIF-01）属模组选型范围（UNK-WIF-05）且依赖未审阅的驱动内部，本建议不写具体文件名或型号结论。
4. 建议的关闭条件：模组选定（UNK-WIF-05 关闭）+ 共享 writer 审阅 `bcmdhd` 目录 Kconfig/Makefile 后的 CR 合入记录；在此之前依据仅限 `rv1126_defconfig:150-152` 的实测三行。

## 3. SDIO 节点引用清单（只读引用，PoC 不改内核树）

| 引用 | 基线位置 | 说明 |
|---|---|---|
| SDIO 控制器节点 | `K:arch/arm/boot/dts/rv1126.dtsi:2415-2428` | clocks `:2419-2420`；`fifo-depth` `:2422`；`max-frequency = <200000000>` `:2423`（基线样例值，不改写）；pinctrl `sdio_clk/sdio_cmd/sdio_bus4` `:2425`；`power-domains` `:2426`；`status = "disabled"` `:2427` |
| alias | `K:arch/arm/boot/dts/rv1126.dtsi:35` | `mmc2 = &sdio` |
| SDIO 使能例 | `K:arch/arm/boot/dts/rv1126-evb-v10.dtsi:1248-1261` | `bus-width = <4>` `:1250`、`cap-sdio-irq` `:1252`、`non-removable` `:1254`、`mmc-pwrseq = <&sdio_pwrseq>` `:1259`、`status = "okay"` `:1260`；仅形状样例 |
| SDIO 上电序列例 | `K:arch/arm/boot/dts/rv1126-evb-v10.dtsi:120-132` | `sdio_pwrseq`（`mmc-pwrseq-simple`），`reset-gpios` 在 `:131` |
| wireless_wlan 例 | `K:arch/arm/boot/dts/rv1126-evb-v10.dtsi:190-201` | `wifi_chip_type = "ap6255"` `:197`、`WIFI,host_wake_irq` `:199`、`status = "okay"` `:200`；样例非选型（P-WIF-01） |
| wireless_wlan 另例 | `K:arch/arm/boot/dts/rv1126-bat-ipc-v10.dts:146-151` | `wifi_chip_type = "ap6203"` `:151`；样例非选型（P-WIF-01） |
| PoC 草稿 | `dts/rv1126-poc-wif.dtsi` | WP-S3-WIF-06（W1）草稿：`status = "disabled"`、值全部待 UNK-WIF-05 关闭 |
| 占用冲突登记 | `docs/design/shared-resources.md` §3.2 CR-W1-03 | SDIO pinmux 组（`rv1126.dtsi:2425`）+ USB `vup-gpios` 引脚占用，待裁决；裁决前 SR-03 占用表维持 UNK-SHR-07 |

## 4. 明确不做

- 不修改 `ref/sdk/**` 与 defconfig；不执行内核/模块编译；不生成 DTB；不上板 → 均为 NOT_RUN。
- 不引用 `bcmdhd` 目录内部符号、Kconfig 选项名或固件文件名（未审阅）。
- 不把 `ap6255` / `ap6203` 样例写成选型结论（UNK-WIF-05）。
