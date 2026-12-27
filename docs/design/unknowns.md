# S2 设计未知项与待验证点（unknowns）· PoC 口径

- 版本: v0.2（2026-12-27；v0.2: S4 完成（42/42 UT，`e60cc06`）+ M4 2026-12-27 签批通过同步——AUD 断言已补、P-* 状态“/已通过 S4（42/42）/M4”改“/已通过 S4（42/42）/M4”、CR-W2 标已关闭）；owner: embedded-architect（#high）
- 上游: `docs/design/design.md` v0.1、`docs/design/shared-resources.md` v0.1、`docs/requirements-assessment.md` v0.5（§5 UNK 索引）
- 编号: `UNK-<MOD>-nn` 续 requirements 编号；`A-<MOD>-nn` 本设计假设；`P-*` 见 `design.md`/`decisions.md`。
- 口径: 所有未验证数值/选型为占位；关闭条件 = 取得可归档来源（datasheet 页/原理图/TRM/SDK 源码行/实测记录）。未关闭前不得填值。

## 1. 设计 UNK 清单（36 条）

| UNK ID | 占位内容（一句话） | 现状 | 影响（阶段/模块/REQ） | 验证方法 | 责任人 | 关闭条件 |
|---|---|---|---|---|---|---|
| UNK-CAM-06 | sensor 最终选型（型号/接口/通道） | 样例仅 ov4689@36（`K:arch/arm/boot/dts/rv1126-evb-v10.dtsi:837`），非选型 | S2/S3 CAM；REQ-CAM-02/06 | 用户/产品确认 + 选定型号 datasheet | lead/用户 | 选定型号 + 来源页登记 facts.md |
| UNK-CAM-07 | 上电/复位/时钟稳定各步延时与脉宽数值 | 空（profile 步骤表无数字） | CAM-06；SR-04 | 选定 sensor datasheet power-up sequence 页 | datasheet-researcher | 时序表每行带来源页 |
| UNK-CAM-08 | sensor 寄存器初始化序列内容（地址/值/写序） | 空（样例表仅形状） | CAM-02/06/11 | 选定 sensor datasheet/厂商 FAE 初始化表 | datasheet-researcher/用户 | 初始化表来源页 + 校验器通过 |
| UNK-CAM-09 | 分辨率/帧率/码率目标（proposed 目标值） | 空 | CAM-02（A*） | 产品确认或 S5 实测（PoC 不测） | 用户/产品 | 目标登记（proposed 亦可，带场景） |
| UNK-CAM-10 | ISP/VENC 能力上限（核内/编码能力） | 未查（驱动目录存在） | CAM-02/08 | K:drivers/media/platform/rockchip/isp、ispp 源码/TRM 页 | sdk-explorer/datasheet-researcher | 能力表带来源页/行 |
| UNK-AUD-04 | codec 最终选型（rk809_codec 内置例 vs es8311 外置例） | 两例均在基线（`rv1126-evb-v10.dtsi:793` / `rv1126-bat-ipc-v10.dts:266`） | AUD 全部；SR-01/02 | 用户/产品确认 + 节点所选例 | lead/用户 | 选定型号登记 |
| UNK-AUD-05 | 增益范围/步进与映射表数值（dB→寄存器步进） | 表空 | AUD-05（A*） | 选定 codec datasheet 增益表 | datasheet-researcher | 映射表带来源页 |
| UNK-AUD-06 | 采样率/位深/声道配置 | 空 | AUD-02（A*） | 产品确认（Q-25 降级默认占位） | 用户/产品 | 配置项登记 |
| UNK-AUD-07 | I2S 接线/引脚与 MCLK 频率 | 例 `rv1126-evb-v10.dtsi:799`（`MCLK_I2S0_TX_OUT2IO`，无频率值） | AUD/共享 SR-02/03 | 原理图/TRM 页 | schematic-analyst/datasheet-researcher | 引脚表与时钟表带来源 |
| UNK-AUD-08 | `aud_prio_t` 业务优先级取值（现仅缺省占位 `AUD_PRIO_UNKNOWN`，P-AUD-05） | 占位缺省（无取值表） | AUD-02/05；AUD 状态机调度 | 产品确认（Q-25 降级占位）；无来源不赋值 | 用户/产品 | 优先级取值表带来源或明确保持占位 |
| UNK-IMU-04 | IMU 选型与驱动族（inv_icm42607 / inv_mpu6050 / inv_icm42670 / inv_icm42600 / bmi160 / st_lsm6dsr 候选） | 无 DTS 节点；驱动目录存在 | IMU 全部；SR-03 | 用户/产品 + 选定 datasheet | lead/用户 | 选定型号登记 |
| UNK-IMU-05 | I2C 总线/地址/中断 GPIO 与供电轨 | 草稿空（`&i2cN` 标签待板级确认） | IMU；SR-03/04 | 原理图/板级 DTS + 选定 datasheet | schematic-analyst | 节点表带来源 |
| UNK-IMU-06 | 采样率/量程/事件阈值 | 空 | IMU-01/02（A*） | 选定 datasheet + 产品确认 | datasheet-researcher | 表项带来源 |
| UNK-IMU-07 | 上报周期（**时序量**；取得来源前不得取字面值） | 空（占位，无字面值） | IMU-02/04；REQ-SYS-09 | 产品确认 + 选定 IMU datasheet/驱动出数周期；无来源则维持占位 | 用户/产品、datasheet-researcher | 周期表带来源页，或明确维持 UNK 占位 |
| UNK-IMU-08 | 事件队列容量（`P-IMU-02` 取值，纯配置类） | 配置占位 | IMU-06（A） | 设计评审确认（容量为配置） | architect/test-engineer | 配置项登记（非硬件数值） |
| UNK-IMU-09 | 选定器件 WHOAMI 实际值（是否可为 0，关系 P-IMU-05 哨兵）与 SoC/驱动是否提供 IRQ 硬件时间戳（关系 P-IMU-04 签名） | 未核实（选型未定） | IMU-07/03；P-IMU-04/05 | 选定 datasheet/驱动源码（`K:drivers/iio/imu/*`）核实 | datasheet-researcher/sdk-explorer | WHOAMI≠0 且确认无硬件时间戳（或有→开条件 follow-up） |
| UNK-LED-03 | LED 数量/通道/引脚与驱动形态（gpio vs pwm） | 例:`ai-cam-plus.dts:18-25`（gpio2 RK_PD1）、`bat-ipc-v10.dts:76-90`（pwm2/pwm3） | LED 全部；SR-03 | 原理图/用户确认 | schematic-analyst/用户 | 通道表带来源 |
| UNK-LED-04 | 各 pattern 定义（闪烁周期/占空比/亮度） | 空（枚举 `BLINK_PATTERN(id)`；默认表全 `UNKNOWN`→输出 `OFF`；注入缝 P-LED-08 已实现〔FU-LED-01 done: `led_policy_bind`〕） | LED-01/03；S4 UT-LED-01/03 | 产品确认 + 硬件（PWM/GPIO）规格 | 用户/architect | pattern 表带来源；注入缝已就绪，S4 可注入符号 pattern id 断言（数值仍禁） |
| UNK-LED-05 | PWM/GPIO 通道归属与冲突（pwm0/pwm2/pwm3 见 evb-v10 与 bat-ipc 例） | 仅样例可见冲突面 | LED-06；SR-03/06 | 全板引脚/PWM 占用表（CR 审核） | 共享 writer | SR-03 占用表无冲突登记 |
| UNK-WIF-05 | 模组选型（ap6255 例 / ap6203 例，`evb-v10:197` / `bat-ipc:151`）与 SDIO 总线/电源 | 样例 | WIF 全部；SR-01/03 | 用户/产品确认 + 模组规格书 | lead/用户 | 选定模组登记 |
| UNK-WIF-06 | 重连退避参数（初值/倍率/上限/抖动） | 空表（`P-WIF-02` 仅形态；配置类: 代码仅 UNKNOWN/注入，不得内嵌字面默认） | WIF-02（A） | 产品确认；默认按配置项占位 | 用户/architect | 退避表带来源或明确采用 proposed |
| UNK-WIF-07 | 配网方式/会话时限/输入校验规则细节 | 空（安全规则仅结构） | WIF-01/07；SR | 产品确认（Q-17 降级占位） | 用户/architect | 规则表登记 |
| UNK-WIF-08 | 吞吐/省电/共存预算目标 | 空 | WIF-03/05/06（NOT_RUN） | 真机 S5 实测（PoC 不测） | test-engineer/人工 | 实测记录或维持 NOT_RUN |
| UNK-USB-04 | 端点/带宽预算与功能组合 | 空（仅结构模板） | USB-01/03（NOT_RUN） | 产品确认 + 主机测试（S5） | 用户/test-engineer | 预算表带依据 |
| UNK-USB-05 | UVC/MSC 描述符与配置集内容 | 空 | USB-02/03（NOT_RUN） | 真机/主机枚举（S5） | test-engineer | 枚举记录 |
| UNK-USB-06 | 供电切换/限流时序与 VBUS 检测电路 | 空；`extcon` 例 `evb-v10:1313`、`bat-ipc:51` | USB-05（NOT_RUN）；SR-08 | 原理图 + 示波器实测（S5） | schematic-analyst/人工 | 时序表带来源 + 实测记录 |
| UNK-BAT-04 | 充电 IC/限流映射数值 | 例 `bat-ipc:48-50`（基线样例值，不改写） | BAT-01（A*） | 选定充电 IC datasheet/原理图 | datasheet-researcher | 映射表带来源 |
| UNK-BAT-05 | 电量计选型（cw2015 / cw2017 / cw221x / bq25700 / rk817_battery / rk817_charger 候选）与换算表 | 驱动存在；DTS 节点无 | BAT-02（A） | 选定 datasheet + 电池曲线 | datasheet-researcher | 换算表带来源 |
| UNK-BAT-06 | 温度门限（warn/critical）与低电分级阈值 | 表空 | BAT-03/04；SHR-10/09 | 电池规格书/产品确认 | 用户/datasheet-researcher | 阈值表带来源页 |
| UNK-BAT-07 | 电池规格（容量/充放电曲线/温度范围）与热敏布置 | 空 | BAT-02/03；SR-09 | 电池 datasheet/原理图 | datasheet-researcher/schematic-analyst | 规格页登记 |
| UNK-SHR-05 | 板级初始化顺序各步延时/脉宽（含上/下电顺序数值） | 空（仅顺序模型 `A-SHR-01`） | SHR-06；CAM-06；全模块 | PMIC/SoC TRM/sensor datasheet | datasheet-researcher | 时序表带来源页 |
| UNK-SHR-06 | PMIC/regulator 最终树（rk809 例 vs 其他） | 例 `evb-v10:590`、`:623-791` | SHR-02；SR-01 | 原理图/BOM（PoC 以公开参考） | schematic-analyst | 轨表带来源 |
| UNK-SHR-07 | 引脚占用全表（pinctrl 冲突检查输入） | 空 | SHR-04；SR-03 | 汇总各模块节点草稿 + pinctrl 文件 | 共享 writer | SR-03 占用表完成 |
| UNK-SHR-08 | 时钟树频率/父子/门控/assigned-clocks 数值 | 空（consumers 例: `evb-v10:840`、`:799`） | SHR-03；SR-02 | TRM 页（未入仓） | datasheet-researcher | 时钟表带来源 |
| UNK-SYS-05 | 看门狗超时/自恢复策略数值；启动/关机步骤超时 | 空（P-SYS-01 仅接口；配置类: 代码仅 UNKNOWN/注入，不得内嵌字面默认） | SYS-10（A）；BAT-05 | 产品确认/SoC 看门狗规格（S5 实测） | 用户/architect | 策略表带来源或 proposed 登记 |
| UNK-SYS-06 | 日志/统计存储介质与容量（evt_log 后端） | 空 | SYS-06（A） | 平台确认（内存 ring 默认） | architect | 配置项登记 |

**计数**: 36 条（CAM 5、AUD 5、IMU 6、LED 3、WIF 4、USB 3、BAT 4、SHR 4、SYS 2）；分类: 数据/选型类 31 条 + 时序量 1 条（UNK-IMU-07 上报周期）+ 配置类 4 条（UNK-IMU-08 队列容量、UNK-WIF-06 退避、UNK-SYS-05 看门狗/关机超时、UNK-SYS-06 日志存储）。**统一约束（36/36）: 关闭前不得取具体数值；配置类可配置，但代码仅允许 `UNKNOWN`/注入值，不得内嵌字面默认**（退避与看门狗超时等时序参数同样适用；UNK-WIF-06、UNK-SYS-05 不享“非硬件数值”豁免，与 R-3 口径一致）。

## 2. 设计假设（A-*）登记

| ID | 假设 | 验证方法 | 若证伪的影响 |
|---|---|---|---|
| A-CAM-01 | 顺序模型（供电→时钟→复位释放→I2C 初始化→流开）可覆盖 sensor 上电要求 | 选定 sensor datasheet（UNK-CAM-07） | 顺序校验器规则要改（仅 schema/规则，不动架构） |
| A-AUD-01 | 录音链路样例 = codec → i2s0_8ch（`evb-v10:906` / `bat-ipc:134`） | 选定 codec 与原理图（UNK-AUD-04/07） | HAL 拓扑字段调整 |
| A-IMU-01 | 占位事件表 = DATA_READY + 1 类示例事件（MOTION） | 产品确认（Q-26 降级占位，UNK-IMU-06） | 事件枚举扩展 |
| A-LED-01 | 优先级基线 A-10 可作状态机排序；POWER_ON（上电默认/就绪）排最低（P-LED-07） | requirements 已确认（A-10，proposed）+ S3 W1 裁定（G-LED-3） | 排序表调整 |
| A-WIF-01 | 主机接口 = SDIO（`rv1126.dtsi:2415`；未找到 pcie 节点） | 模组选型（UNK-WIF-05） | OPS/总线抽象更换（仅 ops） |
| A-USB-01 | PoC 仅做 device 通用组合 | 真机枚举（S5） | 描述符模板调整 |
| A-BAT-01 | 充电 IC 自主、固件只读状态 | 选定充电 IC（A-03 默认，UNK-BAT-04） | 状态机增控流分支 |
| A-BAT-02 | 温度量纲假设: 温度读数与阈值表同单位，“数值越大越热”（P-BAT-05；同单位不做换算） | 选定热敏/ADC/电量计规格（UNK-BAT-06/07） | 温度比较方向/换算需改（仅比较函数与表格式） |
| A-SHR-01 | 初始化顺序模型（design.md §10 / shared-resources.md §2） | 资料（UNK-SHR-05） | 顺序表调整 |
| A-SYS-01 | 时间基准 = 注入式单调时钟（A-06） | 平台确认（Q-40 降级默认） | 时钟注入接口调整 |

## 2.1 实现约定登记（P-*，S3 W1 LED 裁定，2026-12-27；FU-LED-01 已实现）

| ID | 约定（接口/行为，非硬件数值） | 裁定 | 状态 |
|---|---|---|---|
| P-LED-05 | `led_evt_level_t = {LED_LEVEL_ASSERT（状态断言）, LED_LEVEL_CLEAR（状态撤销）}`（代码实际名；设计曾写 `LED_LVL_*`，已统一） | 接受 S3 W1 实现（G-LED-1） | 已记录（design §6.1）；W1 已实现 |
| P-LED-06 | 栈满: 高优先级新事件驱逐栈内最低优先级帧（计数可观测）；低优先级新申领丢弃 + `COMMON_ERR_FULL` + `stack_overflow++` | 接受 S3 W1 实现（G-LED-3） | 已记录（design §6.4） |
| P-LED-07 | 优先级扩展序: POWER_ON（上电默认/就绪）排最低 | 接受 S3 W1 实现（G-LED-3） | 已记录（design §6.1） |
| P-LED-08 | policy 表**按实例**注入缝: `common_status_t led_policy_bind(led_sm_t *sm, const led_policy_tbl_t *tbl)`（`tbl == NULL` 恢复默认表）；配套 `led_policy_tbl_t` 与 `led_policy_tbl_valid/_entry/_out_for_state`；非法参数（空 `sm`/畸形表/已有 winner 后重绑）→ `COMMON_ERR_INVALID_ARG`；缺失 state → `COMMON_ERR_NOT_CONFIGURED`；默认行为逐字节不变（差分 30 行一致）；无动态分配；pattern 数值仍禁写 | 另定（G-LED-2） | **已实现: FU-LED-01 done（2026-12-27）**；S4 UT-LED-01/03 可用注入 tbl 断言状态→pattern |

## 2.2 W2 实现约定登记（P-*，S3 W2 裁定，2026-12-27；详见 design §12 G-W2-1…8）

| ID | 约定（接口/行为，非硬件数值） | 裁定 | 状态 |
|---|---|---|---|
| P-AUD-05 | `aud_prio_t` 仅保证缺省占位 `AUD_PRIO_UNKNOWN`；业务优先级取值 = UNK-AUD-08，无来源不赋值 | 接受 W2 实现（G-W2-7） | 已实现（W2）；业务取值 UNK |
| P-AUD-06 | `aud_gain_map_bind` 按实例注入缝（类 P-LED-08） | 接受 W2 实现（G-W2-7） | 已实现（W2）/已通过 S4（42/42）/M4 |
| P-AUD-07 | `aud_sm_apply_gain` 状态机侧增益应用入口 | 接受 W2 实现（G-W2-7） | 已实现（W2）/已通过 S4（42/42）/M4 |
| P-AUD-08 | `aud_status_t` 统一状态/返回类型 | 接受 W2 实现（G-W2-7） | 已实现（W2）/已通过 S4（42/42）/M4 |
| P-IMU-04 | ISR 签名 `imu_irq_handler(void *ctx, const uint8_t *raw, size_t raw_len)`；ts 在 handler 内由注入式 `mono_clock_ns()` 产生 | 接受 W2 实现（G-W2-2/ADR-16） | 已实现（W2）/已通过 S4（42/42）/M4；硬件时间戳见 UNK-IMU-09 |
| P-IMU-05 | `IMU_CHIP_ID_UNKNOWN = 0` 哨兵 | 接受（附条件: UNK-IMU-09 核实 WHOAMI≠0；若可为 0 → 条件 follow-up 改 `id_valid`）（G-W2-3） | 已实现（W2）；条件未决 |
| P-WIF-04 | HAL/IO 错误码: 后端 NACK → `COMMON_ERR_IO` + 日志 `FAULT_HAL`（旧 `COMMON_ERR_BLOCKED` 映射已被 FU-W2-02 取代） | 接受（G-W2-4/ADR-17）；**FU-W2-02 done**（`common_types.h/.c` 增 `COMMON_ERR_IO`；`wif_ops_mock.c`/`wif_cred_mock.c` NACK 分支切换） | **已实现（W2 + FU-W2-02 done，2026-12-27）**/已通过 S4（42/42）/M4；**已复核通过（W2 轮次 1；CR-W2-02 已关闭）** |
| P-WIF-05 | `wif_prov` 会话与 `wif_sm` 状态分离；`FACTORY_RESET` 前调用方先 `wif_prov_session_cancel` | 接受为文档约定（G-W2-5） | 已实现（W2）/UT-WIF-04 按此断言 |
| P-USB-04 | 单向电源上报契约: 公共头 `src/common/power_evt.h` 的 `power_evt_t{source,present,type_hint}` + `power_evt_sink_ops_t`；`usb_types.h`/`bat_types.h` 为类型别名；USB 上报 `source=POWER_EVT_SRC_USB`；BAT `bat_power_sink_ops()` 接地 `bat_post_power_evt`（BAT 仍语义权威） | 另定（G-W2-1/ADR-15）；**FU-W2-01 done** | **已实现（W2 + FU-W2-01 done，2026-12-27）**/已通过 S4（42/42）/M4；**已复核通过（W2 轮次 1；CR-W2-01 已关闭）** |
| P-BAT-05 | 温度量纲假设: 读数与阈值表同单位、“越大越热”（A-BAT-02） | 接受（G-W2-6） | 已实现（W2）；来源 = UNK-BAT-06/07 |
| P-BAT-06 | 状态枚举含 `UNKNOWN`/`NO_DATA`；去抖仅覆盖阈值类转换，UNKNOWN 转换不去抖 | 接受（G-W2-6） | 已实现（W2）/已通过 S4（42/42）/M4 |
| P-BAT-07 | 无超时/时钟配置时关机序列 = 单次尝试后放弃并继续 | 接受（G-W2-6） | 已实现（W2）/已通过 S4（42/42）/M4 |
| P-BAT-08 | `SHUTDOWN` 永久锁存 | 接受（G-W2-6） | 已实现（W2）/已通过 S4（42/42）/M4 |

**结构常量（免 P/UNK 登记，G-W2-8）**: `aud_ring` 的 `(idx<<1)|busy` 打包（内部表示）、`BAT_PERCENT_MAX 100u`（0..100 电量刻度）、`IMU_EVT_WIRE_VERSION/BYTES`（wire 表示常量）；非硬件参数/非可配置时序，仍受“无来源硬件数值不得出现”约束。

**W2 follow-up（2026-12-27 W2 复核轮次 2〔delta〕后刷新）**: `FU-W2-01`、`FU-W2-02`、`FU-W2-03` **全部 done 且复核通过**（CR-W2-01/02/03 均已关闭；FU-W2-03 经 fresh reviewer delta 复核，commit `3520301`：F-1 IMU 队列 seqlock 屏障、F-2 `mono_clock` ISR 安全〔CR-W2-03〕、F-3 断言〔IMU/SYS 闭环，AUD 侧 `src/audio/aud_types.h` 留 follow-up〕、F-4 nit 全部闭环）；待派 FU = 0。条件 follow-up（不派，待 UNK-IMU-09 关闭）: 硬件时间戳 ts 变体；`id_valid` 替代 0 哨兵。**W3（CAM-01…05 + WP-S3-DTS-01）已实现，W3 复核轮次 1 出口=通过（保留: dtc/DTB NOT_RUN、CR-W1-01…03 待裁决）；M3 于 2026-12-27 签批通过（`Franke`，接受所列保留项）→ S4 可派发**（`m3-checklist.md` v0.2）；**S4 完成（2026-12-27，commit `e60cc06`）: 42/42 UT PASS（断言 2716，`docs/evidence/test/2026-12-27-s4/run.log` 89 行 + `notes.md` 10 行），AUD 侧 F-3 断言已补（`src/audio/aud_types.h` lock-free `_Static_assert`）→ 闭环；M4 于 2026-12-27 签批通过（`Franke`，接受 §4 所列保留项；M4-EV-12 无独立复核记录已被接受）→ S5 可派发（PoC 口径，真机/板级 NOT_RUN）。**

## 2.3 W2 复核轮次 1 追加约定（P-*，2026-12-27；FU-W2-03 done，轮次 2 delta 闭环）

| ID | 约定（接口/行为，非硬件数值） | 来源 | 状态 |
|---|---|---|---|
| P-IMU-06 | IMU 队列 seqlock 契约: ISR 侧（上半部）与线程侧对共享队列/状态的并发访问以 seqlock + 内存屏障收口（写序列/读校验；内存序已由 W2 复核轮次 2〔delta〕确认）；S4 并发/交替覆写用例为验收前置 | W2 复核 Major F-1（IMU-03 FAIL）→ FU-W2-03 | **已实现（FU-W2-03 done，commit `3520301`；W2 复核轮次 2 闭环）**/已通过 S4 并发用例（UT-IMU-04 PASS 73 断言、UT-AUD-05 PASS 223 断言）/M4 |
| P-SYS-02 | `mono_clock` ISR 安全契约: `src/common/mono_clock.{h,c}` 的 `mono_clock_ns()` 可在 ISR 上下文调用（无锁/无阻塞/无故障注入全局竞争），为 `imu_irq_handler` 内取时基（P-IMU-04/ADR-16）前提 | W2 复核 Major F-2 → FU-W2-03 / CR-W2-03 | **已实现（FU-W2-03 done；CR-W2-03 已复核通过（已关闭））**/已通过 S4（42/42）/M4 |

注: F-3 断言（AUD 侧限 `src/audio/aud_types.h`、IMU 侧在 `src/imu/**`）与 F-4 nit 随 FU-W2-03 同包，不新开 WP；IMU/SYS 侧断言与 F-4 已于 `3520301` 闭环（`imu_types.h:14-16`、`mono_clock.c:12-13`），**AUD 侧断言已补（S4 commit `e60cc06`：`src/audio/aud_types.h` L213–218 lock-free `_Static_assert`，`m4-checklist.md` EV-05）→ F-3 follow-up 闭环**；细节以 `docs/design/hw-review-w2.md` 为准（build-engineer 写）。

## 3. 给 hw-reviewer 的复核风险点（同 design.md §11）

- **R-1 DTS 族错配**: 误引 `arch/arm64/boot/dts/rockchip/rv1126b*`（RV1126B）；核对: 所有依据引用（`K:` 路径:行号）须落在 `K:arch/arm/boot/dts/` 下非 B 版文件；不得引用 `arch/arm64/boot/dts/rockchip/rv1126b*`（该词仅允许出现在排除说明中）。
- **R-2 PWM/引脚归属冲突**: `pwm2/pwm3` LED 例 vs `pwm3` 背光（`rv1126-evb-v10.dtsi:44`）、`pwm0` `vdd_npu`（`:153`）；`i2c1` 上多 sensor 例（`:812/:837/:866`）→ 引脚/PWM 须经 SR-03/SR-06 CR 登记。注: 以装配链 v13/v12 合并后为准（`rv1126-evb-v13.dtsi:8-10` 把 `&backlight` 改 pwm0、`:16-18` `&pwm3` disabled；`rv1126-evb-v12.dtsi:8-9` 删除 `vdd-npu`/`vdd-vepu`），CR 时重查。
- **R-3 阈值/时序空表**: 温控门限、低电阈值、去抖/退避/重试/超时次数、LED pattern 周期/占空比全 UNK；S3 出现无来源字面数值即违规（A-15/REQ-SYS-12）；LED 注入缝（P-LED-08）只传符号 pattern id，不得借注入写入字面周期/占空比；W2 新增约定（P-AUD-05…08、P-IMU-04/05、P-WIF-04/05、P-USB-04、P-BAT-05…08）均非硬件数值，其中温度量纲为假设 A-BAT-02，不得据此写阈值。
- **R-4 供电切换权威越界**: USB（USB-05 NOT_RUN）与 BAT 供电/充电边界只一处决策（REQ-SHR-08/09）；USB 出现限流/切换或 BAT 依赖 USB 判定即越界。
- **R-5 IMU 节点凭空引用**: 基线无 IMU 节点；草稿 `&i2cN` 标签/地址/中断为 proposed + UNK，S3 不得当作已验证事实或引用不存在标签。
- **R-6 LED 语义/输出耦合**: 不得把 A-10/占位语义写成产品定稿；LED 不得直读其它模块内部状态（须经事件总线，REQ-SHR-13）。
- **R-7 凭据明文**: WIF 切片不得含明文/可读凭据常量或日志泄密；host mock 用 `secret_canary` 检测。
- **R-8 构建证据虚报**: `host-test log` 缺失/退出码非 0、或 NOT_RUN/BLOCKED 记 PASS（P-06/C3）即违规。

**未决/缺口（供 lead 关注）**: ① `src/common/**` 写范围——**已关闭**（用户 2026-12-27 决议，ADR-12 decided: 写者 driver-engineer、build-engineer 只读、变更走 CR 队列）；② `dts/rv1126-poc-*.dtsi` 落位与 CR 路径——**已关闭**（同上，ADR-12 decided）；③ `K:` 驱动目录内 `drivers/net/wireless/rockchip_wlan/rkwifi/bcmdhd/` 仅确认存在，未审阅内容（bcmdhd 启用建议为文档级，仍未决）；④ W2 新开: `FU-W2-01`/`FU-W2-02`/`FU-W2-03` **全部 done 且复核通过**（FU-W2-03 经 W2 复核轮次 2〔delta〕验证；F-1/F-2/F-3〔IMU、SYS〕/F-4 闭环）；`UNK-AUD-08`、`UNK-IMU-09` 未关闭；`CR-W1-01…03` 待裁决；`CR-W2-01…03` 均已复核通过（已关闭）；`AUD` 侧 F-3 断言（`src/audio/aud_types.h`）**已补**（S4 commit `e60cc06`，lock-free `_Static_assert`）→ 闭环；**S4 完成（2026-12-27，`e60cc06`；42/42 UT PASS、断言 2716、`tests/host` 13 文件、证据 `docs/evidence/test/2026-12-27-s4/`）→ M4 2026-12-27 签批通过（`m4-checklist.md` v0.2，`Franke` 接受所列保留项；EV-12 无独立复核记录被接受、`docs/test/*` 缺失与证据路径偏差被接受）→ S5 可派发（PoC 口径，真机/板级 NOT_RUN）**；`ADR-15…17` 随 M3 转 `accepted`。
