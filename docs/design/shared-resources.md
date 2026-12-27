# S2 共享资源登记（shared-resources）· PoC 口径

- 版本: v0.2（2026-12-27；M2 通过后状态同步——**M2 于 2026-12-27 签批通过（`Franke`），S3 可派发**；SR 表内容未改，`proposed` 列指“无基线依据、待验证”的来源状态，不表示未获批准）；owner: embedded-architect（#high）；唯一写者约束由 lead/共享 writer 执行
- 上游: `docs/design/design.md` v0.1（§1 基线、§10 摘要）、`docs/requirements-assessment.md` v0.5（REQ-SHR-01…13）、`docs/multi-agent-firmware-plan.md` §2.5（单一 writer、初始化顺序、运行时权威源、CR 批量窗口）
- 规则: 每个资源必须有唯一 writer、串行顺序/约束、依据；无依据写 `UNK-*`（不填数值）。共享文件（DTS/pinmux/时钟电源初始化/defconfig/顶层构建）只经 CR 队列由共享 writer 修改，模块 owner 一律提交 CR（REQ-SHR-05）。
- 依据来源约定: 基线样例 = 参考 DTS 样例（非选型结论）；`proposed` = 无基线依据、待验证；`UNK-*` = 无数值来源。

## 1. 共享资源表（SR-01…SR-12）

| 资源 ID | 资源 | 关联 REQ / 模块 | 依据（基线路径:行） | 唯一 writer | 顺序 / 约束 | 状态 |
|---|---|---|---|---|---|---|
| SR-01 | 电源轨（PMIC/regulator、上/下电） | REQ-SHR-01、SHR-02、BAT、CAM、USB、WIF | 例: `K:arch/arm/boot/dts/rv1126-evb-v10.dtsi:590`（rk809）、`:623-791`（DCDC/LDO 树：`vdd_logic` :623、`vdd_arm` :637、`vcc_ddr` :650、`vcc3v3_sys` :660、`vcc_dovdd` :732、`vcc_dvdd` :742、`vcc_avdd` :751、`vcc5v0_host` :782、`vcc_3v3` :786）、`:142`（`vcc5v0_sys`）、`:151-153`（`vdd_npu` pwm-regulator，pwm0）；`K:arch/arm/boot/dts/rv1126-bat-ipc-v10.dts:41-52`（gpio-charger 例） | 共享 writer（CR）；模块 owner 只读提议 | 上电顺序: 先主电源轨后外设轨，各轨 timings 与顺序数值 = UNK-SHR-05；**轨清单/电压/电流能力为 UNK-SHR-05/SHR-06**（EVB 例非产品结论） | proposed |
| SR-02 | 时钟（cru/pmucru、门控、MCLK） | REQ-SHR-03、CAM、AUD、WIF、LED（pwm） | `K:arch/arm/boot/dts/rv1126.dtsi:1105`（`cru: clock-controller@ff490000`）、`:1097`（`pmucru`）；consumers 例: `rv1126-evb-v10.dtsi:840`/`:869`（`CLK_MIPICSI_OUT`）、`:799`（`MCLK_I2S0_TX_OUT2IO`）、`rv1126.dtsi:998`（pwm2 用 pmucru `CLK_PWM0`/`PCLK_PWM0`） | 共享 writer（CR） | 时钟频率/父子/门控值 = UNK-SHR-08；不在切片写频率数值；`assigned-clocks` 例见 `rv1126-evb-v10.dtsi:572`（gmac，仅样例） | proposed |
| SR-03 | pinmux / pinctrl | REQ-SHR-04、全模块 | `K:arch/arm/boot/dts/rv1126.dtsi:2693`（`#include "rv1126-pinctrl.dtsi"`）；用法例: `rv1126.dtsi:907-917`（`i2c0` 节点，pinctrl `:915-916`）、`rv1126.dtsi:2425`（sdio）；`K:arch/arm/boot/dts/rv1126-pinctrl.dtsi`（存在） | 共享 writer（CR） | 每个引脚/组仅一个功能；占用表 = UNK-SHR-07（冲突检查在 CR 合入时做）；禁止模块直接改 pinctrl | proposed |
| SR-04 | 复位/上电时序（release 顺序） | REQ-SHR-06、CAM-06、USB、BAT | 无基线“时序数值”；仅样例: `rv1126-evb-v10.dtsi:1279`（`vup-gpios`）、`rv1126.dtsi:2578-2579`（dwc3 resets，节点描述） | 共享 writer（CR） | 统一顺序模型见 §2；每步延时/脉宽 = UNK-SHR-05 / UNK-CAM-07；模块不得越序操作他人复位 | proposed |
| SR-05 | SoC 外设 DTS 节点使能（单配） | 各模块 | `rv1126.dtsi` 节点 + `rv1126-evb-v10.dtsi` 使能例: DSP/ISP `:1145`/`:1170`; sdio `:1248-1261`; USB `:1277-1314`; i2s `:906`; pdm `:1007` | 共享 writer（CR） | 节点只能在共享 writer 合入时启用；对 `rv1126.dtsi` 本身不改（PoC） | proposed |
| SR-06 | 共享 DTS/defconfig/顶层构建文件（CR 对象） | REQ-SHR-05、SHR-12 | 计划约定: `docs/multi-agent-firmware-plan.md` §6.1（`dts/**`、`defconfig`、顶层构建文件归共享资源 writer）；基线对象: `K:arch/arm/boot/dts/rv1126-evb-v10.dtsi`、`K:arch/arm/configs/rv1126_defconfig`（含 `:152` BCMDHD 未启用、`:266-269` LEDS、`:306` PWM_ROCKCHIP） | 共享 writer（CR 队列，lead 收集/architect 审依据） | 一次一个 writer；每批合入后记录新基线 commit hash 到 `docs/workflow/status.md`（REQ-SHR-12）；PoC 内 CR 只合入提议片段，不改内核树内 DTS | proposed |
| SR-07 | 启动链/初始化入口边界 | REQ-SHR-07、SYS | `O:u-boot/configs/rv1126_defconfig`（存在）、`O:rkbin/RKTRUST/RV1126TOS.ini`（存在）、`K:arch/arm/boot/dts/rv1126-ai-cam-plus.dts:15`（bootargs 例，仅样例）；启动链细节 = 未找到（需 O:u-boot/board/rockchip/evb_rv1126、rkbin 文档审阅）→ A-08 默认不改 bootloader/内核 | 共享 writer（CR）/ 人工 | PoC 改固件限于 SDK 之上驱动/应用层与配置；启动链事实 = UNK-SHR-05 后补（来源 `O:u-boot/board/rockchip/evb_rv1126` 等） | proposed |
| SR-08 | 运行时权威: 外部供电/USB 插入检测 → BAT 决策 | REQ-SHR-08、USB-04、BAT-01 | 基线样例链: `K:arch/arm/boot/dts/rv1126.dtsi:2574`（usbdrd_dwc3 phys=u2phy_otg）、`rv1126-evb-v10.dtsi:1313`（`extcon = <&u2phy0>`）、`rv1126-bat-ipc-v10.dts:51`（charger `extcon = <&u2phy0>`） | 逻辑 owner: USB 检测 / BAT 决策（无人写共享文件） | USB 只上报（USB-04），充电/供电切换决策在 BAT（REQ-SHR-08、A-03、D-01）；USB-05 实测 NOT_RUN | proposed |
| SR-09 | 运行时权威: 低电保护/关机顺序 | REQ-SHR-09、SHR-11、BAT-04、BAT-05 | 无基线逻辑；关机例: `rv1126-bat-ipc-v10.dts:54-56`（gpio-poweroff） | BAT 唯一决策，其它模块订阅 | 两级（预警广播 → 强制关机）；顺序: 业务落盘 → 断 WiFi → 停外设 → 断电（REQ-BAT-05）；阈值 = UNK-BAT-06；其它模块不得自设阈值 | proposed |
| SR-10 | 运行时权威: 温度汇总与降级联动 | REQ-SHR-10、BAT-03、CAM-09、WIF-09、LED | 无基线逻辑；门限 = UNK-BAT-06；联动接口: `cam_temp_hook` / `wif_derate_hook`（design §3/§7） | BAT 汇总/广播；订阅方（CAM/WIF/LED）执行 | 降级动作接口在 S2 定稿: BAT 发布 `temp_level` 事件（枚举），各模块只消费，不设阈值 | proposed |
| SR-11 | 运行时权威: LED 只消费状态事件 | REQ-SHR-13、LED-01…06 | 基线例: `rv1126-ai-cam-plus.dts:18-25`、`rv1126-bat-ipc-v10.dts:76-90`（仅形态例） | LED 模块为 LED 硬件唯一写者 | LED 模块不读其它模块内部状态；仅订阅事件总线；PWM/GPIO 通道归属见 SR-03 | proposed |
| SR-12 | 功耗/吞吐/共存预算（CAM ↔ WIF） | REQ-CAM-08、WIF-06（均 NOT_RUN） | 无基线；仅接口 `budget_hook`（design §7） | 设计定稿接口，实测 S5 NOT_RUN | PoC 只保留接口与占位字段，不写数值；预算数值 = UNK-WIF-08 | proposed |

> 装配链覆盖注（nit-2）: SR-03/SR-02 中 evb-v10 原始文本的 `pwm3` 背光、`pwm0` `vdd_npu` 冲突视图以装配链合并后为准——`rv1126-evb-v13.dtsi:8-10` 把 `&backlight` 改用 pwm0 且 `&pwm3` disabled（:16-18），`rv1126-evb-v12.dtsi:8-9` `/delete-node/ vdd-npu; /delete-node/ vdd-vepu;`；PWM/引脚归属结论不变（仍由 SR-06 CR 登记），CR 时按合并结果重查。

## 2. 串行初始化顺序模型（A-SHR-01，proposed）

| 步骤 | 动作 | owner | 依据 | 数值/参数 |
|---|---|---|---|---|
| 1 | 电源轨建立（主 → 外设） | 共享 writer（SR-01） | 公开参考设计/ PMIC 初始化序列（未入仓）→ UNK | UNK-SHR-05 |
| 2 | 时钟源/门控/assigned-clocks（cru/pmucru） | 共享 writer（SR-02） | TRM/SDK（未入仓）→ UNK | UNK-SHR-08 |
| 3 | 复位释放（控制器 + 外设） | 共享 writer（SR-04） | 无基线时序 → UNK | UNK-SHR-05 / UNK-CAM-07 |
| 4 | 总线（I2C/SDIO/USB PHY 等） | 共享 writer + 模块驱动 | `rv1126.dtsi` 节点存在（见 SR-05） | UNK-SHR-07 |
| 5 | 功能链路（CAM→MIPI/ISP/ISPP；AUD codec→I2S；WIF SDIO→固件；BAT charger→gauge） | 模块 | 节点使能见 design 各章 | 各模块 UNK |

- 约束: 模块不得越序操作他人电源轨/复位/pinmux（plan §2.5 规则 2）；PoC 内该模型由 CAM 顺序校验器承载（design §3），共享步骤表 `sys_init_order[]` 由 WP-S3-SYS-01 提供，所有字段为 `UNKNOWN` 占位或 `P-SHR-nn`。
- 验证方法（关闭 UNK-SHR-05/07/08）: 选定参考设计/公开 TRM 页或 PMIC 手册页 → facts.md 登记来源；未取得前不放行数值。

## 3. CR 队列与基线记录

- 队列: lead 收集 → architect 审核依据 → 共享 writer 串行合入（plan §2.5）；每批后 `docs/workflow/status.md` 记新基线 commit hash（REQ-SHR-12）。
- PoC 内 CR 类型: ① 新增 `dts/rv1126-poc-<mod>.dtsi` 提议片段（不编 DTB）；② defconfig 配置建议（文档级）；③ `pinctrl` 占用登记（SR-03 表）；④ `src/common/**` 公共头与 `dts/rv1126-poc-*.dtsi` 写白名单变更（ADR-12 decided: 写者 `driver-engineer`，`build-engineer` 只读，经 CR 队列）。
- 禁止: 修改 `K:` 基线工作树内 DTS（PoC 不触碰基线）；未经 CR 直接写 DTS/defconfig/pinmux。

### 3.1 PoC 写白名单补录（ADR-12 decided，用户 2026-12-27 决议，方案 1）

| 路径 | 写者（唯一会话） | 只读 | 变更通道 | 依据 |
|---|---|---|---|---|
| `src/common/**` | driver-engineer | build-engineer | CR 队列（lead 收集 → architect 审依据 → driver-engineer 串行合入） | 用户 2026-12-27 决议（ADR-12 decided） |
| `dts/rv1126-poc-*.dtsi` | driver-engineer（`WP-S3-DTS-01`） | build-engineer | CR 队列（同上；不编 DTB、不触碰 `K:` 基线树） | 同上 |

其余路径所有权不变: `src/<mod>/**` 归 driver-engineer（LED 可由 build-engineer 按委派单）、`tests/host/**` 归 test-engineer、共享 DTS/pinmux/时钟电源/defconfig 仍由共享 writer 经 CR（SR-06）。

## 4. 运行时权威源（唯一决策方，汇总）

| 主题 | 决策方（唯一） | 输入方 | 订阅执行方 | REQ |
|---|---|---|---|---|
| 外部供电 / USB 插入检测 / 充电类型提示 | BAT | USB（检测上报） | — | REQ-SHR-08、USB-04 |
| 低电保护（两级）与关机顺序 | BAT | 电量计/gauge（mock） | CAM/AUD/WIF/LED/USB（停止序列） | REQ-SHR-09、SHR-11、BAT-04/05 |
| 温度汇总与降级等级 | BAT | 热敏/温度源（占位） | CAM（降级）、WIF（derate）、LED | REQ-SHR-10、BAT-03、CAM-09、WIF-09 |
| LED 状态显示 | LED 模块 | 各模块状态事件 | —（LED 硬件唯一写者） | REQ-SHR-13、LED-01/05 |
| 功率/吞吐共存预算（CAM↔WIF） | 设计接口（S2 定稿，数值 UNK） | — | CAM/WIF | CAM-08、WIF-06（NOT_RUN） |
| 时间基准（单调时钟） | 公共时钟源（SR: `mono_clock_ns()`，注入式） | — | 全模块时间戳 | REQ-SYS-09、A-06 |

## 5. 集成波次（PoC 主机切片版，非真机）

- 波次 1: LED + 公共（`src/common/` 事件/时钟/日志）→ 切片可单跑
- 波次 2: BAT + USB（电源状态/低电事件/插拔上报，mock）
- 波次 3: IMU + AUD（事件解析/环形缓冲）
- 波次 4: CAM（profile 生成/校验）+ 共享顺序校验
- 波次 5: WIF（状态机/退避/凭据接口）+ CAM↔WIF 预算接口占位
- 说明: 真机 Soak/故障注入/吞吐属 S5 NOT_RUN；波次仅决定主机单测/集成的先后。

## 6. 缺口（需后续填）

- UNK-SHR-05（轨清单/时序数值）、UNK-SHR-06（PMIC 选型树）、UNK-SHR-07（引脚占用表）、UNK-SHR-08（时钟表）；验证方法与责任人见 `unknowns.md`。
- 基线未提供板级 vcc 名称之外的任何电气参数；本文件不含数值型电压/电流/频率。
