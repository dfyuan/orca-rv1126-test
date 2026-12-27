# S2 设计决策记录（decisions / ADR）· PoC 口径

- 版本: v0.9（2026-12-27；**M3 签批通过（`Franke`，2026-12-27）→ ADR-15/16/17 由 `proposed` 转 `accepted`**；状态分布: 16 accepted + 1 decided〔ADR-12〕+ 0 proposed；**v0.8: S4 完成（42/42 UT，`e60cc06`）与 M4 2026-12-27 签批通过（`Franke`，接受 §4 保留项）——ADR 无变更，仍为 16 accepted + 1 decided**；**v0.9: S5 host 子集完成（HFI 8/8，129 checks，`4b36f02`）+ M5 2026-12-27 签批（附条件通过）→ S6 可进入——ADR 无变更，仍为 16 accepted + 1 decided〔ADR-12〕+ 0 proposed**）；owner: embedded-architect（#high）
- 上游: `docs/design/design.md` v0.1、`docs/design/shared-resources.md` v0.1、`docs/requirements-assessment.md` v0.5
- 约定: 状态 = `proposed`（待 hw-reviewer/M2 确认）、`decided`（用户已决，如 ADR-12 用户 2026-12-27 决议）或 `accepted`（已被 M2 正式接受；M2 于 2026-12-27 签批通过后，原 proposed 的 13 条 ADR 均转 accepted）；M2 后新增的 ADR（如 ADR-15…17）以 `proposed` 记录，待 M3 确认；**M3 于 2026-12-27 签批通过（`Franke`，接受所列保留项）后，ADR-15…17 转 `accepted`**（当前分布: 16 accepted + 1 decided〔ADR-12〕）；每个决策写备选（含取舍理由）与影响，不把假设升级为事实。

## ADR-01 DTS 族：用 RV1126 非 B 版（`arch/arm/boot/dts`），排除 RV1126B（`arch/arm64/.../rv1126b*`）

- 状态: accepted（M2 2026-12-27 通过）
- 背景: 基线同时存在 `K:arch/arm/boot/dts/rv1126*` 与 `K:arch/arm64/boot/dts/rockchip/rv1126b*`；后者为 RV1126B（另一代），节点不通用（sdk-explorer 结论；manifest 亦列两目录）。
- 决定: 全部设计引用限 `K:arch/arm/boot/dts/` 下非 B 版 `rv1126*.dts(i)`；设计文档不许出现 `rv1126b` 引用。
- 备选: 若后续用户/板卡确认为 RV1126B → 全量重开评审（重取 DTS 族、外设节点、时钟/ISP 组合）。
- 理由: 用户 Q-01 为 RV1126（非 B，硅版本未提供）；manifest 中 `arch/arm` 存在完整 `rv1126.dtsi` + EVB 链。
- 影响: 所有模块的节点引用/时钟/中断号（本文档不抄数值）以该族为准。

## ADR-02 PoC 切片形态：主机 C 逻辑 + mock HAL + DTS 提议片段；内核构建非必需

- 状态: accepted（M2 2026-12-27 通过）
- 背景: P-06 默认本机工具链（可用性未知）；C3 要求“构建或主机编译证据”。
- 决定: S3 交付 = `src/<mod>/**` 的 C11 代码（gcc 主机编译 + host-test log）+ `dts/rv1126-poc-<mod>.dtsi` 仅文本草稿；不编 DTB、不改内核源；若尝试内核构建，产物归 `evidence/build/`，失败按 P-06 标 BLOCKED。
- 备选: 真实内核模块构建（依赖 SDK 工具链，风险高、PoC 价值低）；已被 P-06 默认排除。
- 理由: 与 assessment §10.5 的 7 条最小切片一致；避免在无工具链事实前承诺构建目标镜像。
- 影响: 每个模块 S3 出口 = 至少 1 个 `src/` 文件 + `host-test log`（退出码 + pass/fail）；kernel build 仅可选。

## ADR-03 数值占位：无来源不写字面数值；基线样例值只可带行号原样引用

- 状态: accepted（M2 2026-12-27 通过）
- 决定: 设计/代码中的硬件数值只能是 (a) `K:` 路径:行号 引用（样例或配置事实）或 (b) `P-<MOD>-nn` / `UNK-<MOD>-nn` 宏/表项；代码中仅允许 `UNKNOWN` 占位枚举。
- 备选: 用基线样例值“顺手”当产品默认（拒绝：会把样例误当结论）。
- 理由: REQ-SYS-12、A-15、plan §5.1 禁令。
- 影响: 任何形状的 `-#define CLK_HZ 24000000` 之类无来源常量由审查直接判不通过。

## ADR-04 参考板基线：evb-v10 链为主，bat-ipc/ai-cam-plus 为局部样例

- 状态: accepted（M2 2026-12-27 通过）
- 决定: 板级样例来源优先级: `K:arch/arm/boot/dts/rv1126-evb-v10.dtsi`（以及其装配链 `rv1126-evb-ddr3-v13.dts` → `rv1126-evb-v13.dtsi` → `rv1126-evb-v12.dtsi` → `rv1126-evb-v10.dtsi`）为主参考；`rv1126-bat-ipc-v10.dts`、`rv1126-ai-cam-plus.dts` 只在指定模块节点（charger、pwm-leds、gpio-leds、es8311、ap6203、gpio-poweroff）作样例。
- 备选: 以 bat-ipc 为主参考（电源/充电更贴近产品形态，但外设节点出处在 evb 更全）；保持 evb 为主避免“样例=选型”。
- 理由: 两样例仅用作“节点怎么写”的证据，不代表产品选型（Q-45 默认已定来源为“双基线仓库内可见参考配置”，proposed）。
- 影响: 各模块引用两个样例时须写明“样例非选型”。

## ADR-05 CAM sensor 样例 = ov4689@36（evb-v10 例），非选型

- 状态: accepted（M2 2026-12-27 通过；P-CAM-01）
- 决定: CAM profile 生成/校验样例字段取 `K:arch/arm/boot/dts/rv1126-evb-v10.dtsi:837-864`（ov4689@36）的字段形状：`clocks = <&cru CLK_MIPICSI_OUT>`（:840）、`avdd/dovdd/dvdd-supply`（:846-848）、`pwdn-gpios`（:849）、`data-lanes`（:860）；实际 sensor = UNK-CAM-06。
- 备选: os04a10@36（:866）或 ar0230@10（:812）；切换只改样例表，不改架构。
- 影响: sensor 驱动 i2c 文件（ov4689.c/os04a10.c/imx415.c/imx378.c/ar0230.c/gc2053.c/sc210iot.c）全部存在但未审阅内容；S3 不引用其寄存器值。

## ADR-06 AUD codec 样例并列（rk809_codec / es8311），切片只对 HAL 编程

- 状态: accepted（M2 2026-12-27 通过；P-AUD-01）
- 决定: 节点样例参考 `K:arch/arm/boot/dts/rv1126-evb-v10.dtsi:793`（rk809_codec，PMIC 内置）+ `:107-118`（rk809_sound）与 `K:arch/arm/boot/dts/rv1126-bat-ipc-v10.dts:266`（es8311@18）；切片只依赖 `aud_ops_t`，不绑定具体 codec。
- 备选: 只取 PMIC codec；风险是链路易，但掩藏外置 codec 路径。
- 影响: 增益映射表列必须标记 codec 假设（rk809_codec → `rk817_codec.c` 驱动族；es8311 驱动未审阅）。

## ADR-07 IMU：基线无节点 → 自建 `dts/rv1126-poc-imu.dtsi` 草稿 + 驱动族占位

- 状态: accepted（M2 2026-12-27 通过；P-IMU-01）
- 背景: 基线 `K:arch/arm/boot/dts/` 未找到 IMU 节点/引用；`K:drivers/iio/imu/` 已有多族驱动。
- 决定: 草稿只写结构（`&i2cN`、reg、interrupt-parent/interrupts、vdd）；`N`/地址/中断脚 = UNK-IMU-05；驱动族候选占位（inv_icm42607 / inv_mpu6050 / inv_icm42670 / inv_icm42600 / bmi160 / st_lsm6dsr 均存在）。
- 备选: 不写 DTS 只做纯逻辑（可接受，但丢“拟改/新增点”的可审查性）。
- 影响: 草稿在 S3 不交付验证/编译；hw-reviewer 复核点 R-5。

## ADR-08 LED：状态机与输出解耦；gpio-leds 形态为默认 sink 占位

- 状态: accepted（M2 2026-12-27 通过；P-LED-02）
- 决定: 输出经 `led_sink_ops_t`；默认样例取 `K:arch/arm/boot/dts/rv1126-ai-cam-plus.dts:18-25`（gpio-leds），备选 pwm-leds（`rv1126-bat-ipc-v10.dts:76-90`，用到 pwm2/pwm3）。
- 备选: pwm-leds 为主（可调亮度，但共享 PWM 冲突面更大：evb-v10 `pwm3` 作背光 :42-44、`pwm0` 作 `vdd_npu` :151-153）。
- 影响: 若改用 pwm-leds，需 `CONFIG_LEDS_PWM`（`rv1126_defconfig` 未见）并经 SR-06 CR；PWM 归属 SR-03/SR-06。

## ADR-09 WIF：主机接口按 SDIO（基线无 pcie 节点）；bcmdhd 未启用只给配置建议

- 状态: accepted（M2 2026-12-27 通过）
- 决定: 设计以 `K:arch/arm/boot/dts/rv1126.dtsi:2415`（`sdio: dwmmc@ffc70000`）+ `rv1126-evb-v10.dtsi:1248-1261` 使能例为基线；模组选型占位 P-WIF-01（ap6255 例 vs ap6203 例）；`# CONFIG_BCMDHD is not set`（`rv1126_defconfig:152`）→ S3 仅出配置建议文档（WP-S3-WIF-05），并注明驱动目录存在但未审阅。
- 备选: PCIe 网卡（基线 `rv1126.dtsi` 未找到 pcie 节点 → 排除）；USB WiFi（与 USB 切片争用，排除）。
- 影响: 不编造 bcmdhd 构建结果；未启用即为事实（defconfig:152）。

## ADR-10 USB：device 通用组合占位、描述符只做结构校验、供电切换不实现

- 状态: accepted（M2 2026-12-27 通过；P-USB-01）
- 决定: `dwc3` `dr_mode = "otg"`（`rv1126.dtsi:2572`）作为基线事实引用不改；PoC 描述符取“device 通用组合”结构模板（P-USB-03），功能（UVC/MSC/UAC）不实现（USB-01..03 NOT_RUN）；VBUS/插入检测→BAT（SR-08），不实现限流/切换（USB-05 NOT_RUN）。
- 备选: 只做 UVC 或只做 MSC 占位（都会暗示功能组合结论，暂无依据）。
- 影响: USB-04 上报接口与 BAT 状态机对接；USB-05 在 hw-reviewer 设计审查留待真机阶段。

## ADR-11 BAT：gpio-charger 例作充电跟踪接口；电量计驱动/换算表占位

- 状态: accepted（M2 2026-12-27 通过；P-BAT-01/P-BAT-02）
- 决定: charger 例 `K:arch/arm/boot/dts/rv1126-bat-ipc-v10.dts:41-52`（gpio-charger，含 charge-status/current-limit gpios 与 mapping，行号引用不改写）；电量计驱动族占位（cw2015/cw2017/cw221x/bq25700/rk817_battery/rk817_charger 存在），默认样例 cw2015（`cw2015_battery.c:577` desc）仅占位；换算表默认空（UNK-BAT-05）；温度/低电阈值表默认空（UNK-BAT-06）。
- 备选: 以 rk817_battery/rk817_charger（PMIC 内置，EVB 用 rk809）为主 → 与 bat-ipc 例不符；保留为可选。
- 影响: 阈值表为空时状态机报“未配置”，不猜。

## ADR-12 公共接口与 DTS 草稿写范围：`src/common/**` + `dts/rv1126-poc-*.dtsi` 进 PoC 写白名单（方案 1，已决）

- 状态: **decided**（用户 2026-12-27 决议，方案 1；P-SYS-01；M2 2026-12-27 通过亦确认）
- 决定: ① `src/common/**` 与 ② `dts/rv1126-poc-*.dtsi` 进入 PoC 写白名单。写者 = `driver-engineer`（每包单会话）；`build-engineer` 对两处**只读**；变更走 **CR 队列**（沿用 `shared-resources.md` §3 / plan §2.5 机制: lead 收集 → architect 审依据 → 写者串行合入 → 记基线 hash）。`src/common/` 放 `mono_clock_ns()`、`evt_log`、故障码/统计、故障注入点、看门狗策略占位与 `sys_init_order[]` 占位表。
- 备选: 放 `src/led/`（已有 owner）或各模块自带副本（重复且易漂移）；DTS 草稿无落位约定——均未采纳。
- 影响: plan §6.1 所有权表未列 `src/common/**` 与 `dts/rv1126-poc-*.dtsi`，以本决议为准；`tests/host/**` 仍归 test-engineer；`dts/rv1126-poc-*.dtsi` 不编 DTB、不触碰 `K:` 基线树；越界写入或只读者写入视为违规（REQ-SHR-05）。

## ADR-13 主机测试：无第三方框架，最小 assert harness

- 状态: accepted（M2 2026-12-27 通过；P-06 默认）
- 决定: `tests/host/<mod>/test_<mod>.c` 用 gcc + `assert`/自制宏输出 `pass/fail` 计数；不引入 cmocka/Unity 等依赖；`tests/**` 归 test-engineer（S4），S3 只提供切片与 `host-test` 编译/冒烟；S3 产物须可通过 `gcc -std=c11 -Wall -Wextra -Werror`（建议，警告视为债）。
- 备选: 引入第三方测试框架（违反“无新依赖”约束）。
- 影响: S3 的 `host-test log` 为唯一必需构建证据（C3），内核构建按 P-06 失败标 BLOCKED。

## ADR-14 共享文件变更只经 CR 队列；不触碰基线树

- 状态: accepted（M2 2026-12-27 通过；REQ-SHR-05）
- 决定: DTS/pinmux/时钟电源/defconfig/顶层构建由共享 writer 经 CR 合入（lead 收集 → architect 审依据 → writer 合入 → 记新基线 hash）；模块代码/S3 产物不直接写 `ref/sdk/rv1126/**`（基线已 gitignore，改动不入库且无意义）；PoC 只在 `dts/rv1126-poc-*.dtsi` 草稿与文档中进行。
- 备选: 模块直写 DTS（拒绝：多 writer 冲突）。
- 影响: `handoff.md` 中 DTS 包标 “CR”。

## ADR-15 USB↔BAT 电源事件契约：BAT 入口为语义权威，USB 单向上报，公共头已由 FU-W2-01 统一

- 状态: accepted（S3 W2 裁定；M3 2026-12-27 通过，签批人 `Franke`）
- 背景: design §8 写 `bat_power_evt_t`/`bat_post_power_evt`，但无公共头；W2 实现 USB 侧 `usb_power_report_t`+`usb_power_sink_ops_t`（payload 仅 presence + type_hint），BAT 侧 `bat_post_power_evt` 为入口——两模块各持类型。
- 决定: 语义权威归 **BAT 决策侧**（REQ-SHR-08: USB 检测上报、BAT 决策）：`bat_post_power_evt` 为入口；USB 只输出单向 `usb_power_report_t`（presence + type_hint，无决策字段）+ `usb_power_sink_ops_t`，sink 由 BAT 提供并做 USB 类型→`bat_power_evt_t` 适配。PoC 期两结构字段一一对应、不得单方扩展。公共头统一为 follow-up **FU-W2-01**：`src/common/power_evt.h` 定义唯一 `power_evt_t{source, present, type_hint}` 与 sink 契约，USB/BAT 类型改别名或薄适配（SYS 写范围，经 CR-W2-01）。
- 备选: 以 USB 侧类型为权威（与 REQ-SHR-08 决策归属相反，拒绝）；维持双份独立定义不设公共头（类型漂移风险，仅作 FU 前的临时态）。
- 影响: 契约改动只允许经 CR 队列；**FU-W2-01 已实现（done，2026-12-27）**：`src/common/power_evt.h` + 两模块类型别名 + `bat_power_sink_ops()` 接地；**已复核通过（W2 复核轮次 1；CR-W2-01 已关闭）**；BAT 入口始终为语义权威；无关 USB-04/05 的状态机语义。

## ADR-16 IMU ISR 时基：handler 内取注入式 `mono_clock_ns()`，不传 ts 参数

- 状态: accepted（S3 W2 裁定；M3 2026-12-27 通过，签批人 `Franke`）
- 背景: design §5.1 原写 `imu_irq_handler(ts_ns, raw_bytes)`；W2 实现为 `imu_irq_handler(ctx, raw, raw_len)` 并在 handler 内用 `mono_clock_ns()` 取时间戳。
- 决定: 接受实现签名 `imu_irq_handler(void *ctx, const uint8_t *raw, size_t raw_len)`；时间戳由 handler 内调用注入式 `mono_clock_ns()` 产生（A-06/REQ-SYS-09 允许：时基可注入，测试用注入时钟控制 ts）。平台若提供硬件 IRQ 时间戳（UNK-IMU-09 核实），另开条件 follow-up 增加 ts 变体，不现在改。
- 备选: 立即改为调用方传 ts（无硬件时间戳依据，且改动无收益，暂不采纳）。
- 影响: 上半部仍满足无锁/无分配/无 IO；`IMU_CHIP_ID_UNKNOWN=0` 哨兵（P-IMU-05）的 WHOAMI 核实同归 UNK-IMU-09。**细化（W2 复核 F-2，2026-12-27；ADR 编号不变）**: handler 内调用 `mono_clock_ns()` 的前提 = **P-SYS-02** `mono_clock` ISR 安全契约（`src/common/mono_clock.{h,c}` 可在 ISR 上下文调用，无锁/无阻塞/无故障注入全局竞争；**FU-W2-03 done，commit `3520301`；CR-W2-03 已复核通过（W2 复核轮次 2〔delta〕，已关闭）**）；另 F-1 队列 seqlock 屏障（P-IMU-06）同属 FU-W2-03，亦已 delta 闭环；AUD 侧 F-3 断言（`src/audio/aud_types.h`）留 follow-up（已于 S4 commit `e60cc06` 补 lock-free `_Static_assert` → 闭环）。

## ADR-17 WIF HAL/IO 错误码映射：W2 初期 NACK→`COMMON_ERR_BLOCKED`+`FAULT_HAL`，FU-W2-02 已增 `COMMON_ERR_IO` 并切换

- 状态: accepted（S3 W2 裁定；M3 2026-12-27 通过，签批人 `Franke`）
- 背景: `common_status_t`（SYS-01）无 IO/HAL 类错误码；W2 实现初把后端 NACK 映射为 `COMMON_ERR_BLOCKED` 并记日志 `FAULT_HAL`。
- 决定: 原接受为 PoC 临时约定（P-WIF-04）；**FU-W2-02 已实现（done，2026-12-27）**：`src/common/common_types.h/.c` 新增 `COMMON_ERR_IO`（名称 `"IO"`；旧值未重排，位于 `COMMON_ERR_BLOCKED` 之后、`COMMON_ERR_COUNT` 之前，`COMMON_ERR_COUNT` 8→9）；`wif_ops_mock.c`/`wif_cred_mock.c` 的 `status_from_fault` NACK 默认分支切到 `COMMON_ERR_IO`，保留 `FAULT_HAL` 日志；全仓库无 `common_status_t` 条件 switch（仅名称表补项）（经 CR-W2-02；验证方 build-engineer）。
- 备选: 保持 `COMMON_ERR_BLOCKED` 映射（被 FU-W2-02 取代）；把 NACK 视作 `COMMON_ERR_INVALID_ARG`（语义错误，拒绝）。
- 影响: WIF 诊断依赖 `COMMON_ERR_IO` + `FAULT_HAL` 日志字段；不改 USB/BAT 错误码；**已复核通过（W2 复核轮次 1；CR-W2-02 已关闭）**。
