# S2 Handoff 工作包（PoC 切片）· 7 模块 + 共享

- 版本: v0.11（2026-12-27；W3 完成（CAM-01…05 + WP-S3-DTS-01，38/38 WP）；W2 出口=通过（delta）/ W3 出口=通过；**M3 于 2026-12-27 签批通过（`Franke`）→ S4 可派发**，追加 §9；**v0.11: S4 完成（42/42 UT，`e60cc06`）+ M4 2026-12-27 签批通过（`Franke`，接受 §4 保留项）→ S5 可派发（PoC 口径，真机/板级 NOT_RUN），追加 §10**；**v0.12: S5 host 子集完成（HFI 8/8，129 checks，`4b36f02`）+ M5 2026-12-27 签批（附条件通过，`Franke`）→ S6 可进入，追加 §11**）；**v0.13: S6 完成（M6 于 2026-12-27 签批，`Franke`，通过（PoC 限定）；全链 S1–S6 完成、PoC 收尾），追加 §12**）；owner: embedded-architect（#high）
- 上游: `docs/design/design.md` v0.1、`shared-resources.md`、`decisions.md`、`unknowns.md`、`docs/requirements-assessment.md` v0.5、`docs/multi-agent-firmware-plan.md` §2.4/§6.1/§7
- 包格式: `WP-S3-<MOD>-nn`（S3 开发包）/ `WP-S3-SYS-nn`（公共包）/ `WP-S3-DTS-01`（共享 DTS 草稿 CR 包）/ `H-REV-nn`（S2 复核/签批包）
- 共同约束（每个 S3 包）: 只写本包“写入范围”；不得改 `ref/**`、`docs/requirements/**`、`docs/design/**`（CR/变更走 lead）；出口证据 = `host-test log`（含 gcc 退出码与 pass/fail 计数）或 build log，路径 `docs/evidence/build/<date>-<rev>/`（由 build-engineer 保存）；NOT_RUN 项不得写成通过。所有包均在 **M2 批准后**由 lead 派发（**M2 于 2026-12-27 签批通过（签批人 `Franke`），S3 可派发**；保留项: bcmdhd 未审阅〔文档级〕、R-3 有保留——阈值/时序空表，S3 不得写入无来源字面值）。

## 1. S2 复核 / 签批包（不写代码）

| 包 ID | 内容 | 输入 | 验证方 | 出口证据 | 责任 |
|---|---|---|---|---|---|
| H-REV-01 | hw-reviewer（#max）设计复核: 逐条核对 design.md §11 的 R-1…R-8、高风险触发（CAM clock/power/reset+DMA、AUD DMA/并发、IMU ISR、LED 共用 PWM、WIF 凭据/power、USB power/boot 链、BAT power/阈值）；输出每条 pass/concern/critical+依据 | design.md、shared-resources.md、decisions.md、unknowns.md（只读） | lead 转交 / 人工 | 复核记录落 `docs/design/hw-review.md`（lead 登记；reviewer 只读回报） | hw-reviewer → lead |
| H-REV-02 | 人工批准 M2（核对 `m2-checklist.md` D-EV-01…10 + reviewer 结论） | m2-checklist.md | 人工 | 签批栏填写（**已填: `Franke` / 2026-12-27 / 通过（接受所列保留项）**；M2 通过） | 用户/lead |

## 2. 公共包（SYS）

| 包 ID | 写入范围 | 入口/依赖 | 交付物 | 验证方 | 出口证据 |
|---|---|---|---|---|---|
| WP-S3-SYS-01 | `src/common/**`（新目录；**写者 driver-engineer、build-engineer 只读、变更走 CR 队列**，ADR-12 decided，用户 2026-12-27）；`tests/host/common/**` 不属本包 | 无 | `common_types.h`、`mono_clock_ns()` 注入接口、`evt_log`（有界 ring + 结构化行）、故障码枚举、注入点注册、`sys_init_order[]` 占位表（字段 UNKNOWN/P-SHR） | build-engineer（编译预筛）/ test-engineer 后续单测 | host-test log（gcc 退出码 + 计数） |
| WP-S3-SYS-02 | `src/common/watchdog_policy.*`（同 SYS-01 目录） | SYS-01 | 看门狗策略接口占位（默认启用策略，超时值来自配置/UNK-SYS-05，非字面量）、故障注入钩子（供各模块 UT 注入） | driver-engineer | host-test log |

## 3. 模块 S3 包

| 包 ID | 写入范围 | 入口/依赖 | 交付物 | 验证方 | 出口证据 |
|---|---|---|---|---|---|
| WP-S3-CAM-01 | `src/camera/cam_profile.h`、`cam_error.*` | SYS-01（公共类型，可选） | `cam_profile_t`/`cam_step_t`/来源标签/错误码定义 + schema 校验器（空值须标 UNK） | build-engineer（主机编译+预筛） | host-test log |
| WP-S3-CAM-02 | `src/camera/cam_profile_gen.c`、`profiles/*.csv`（样例） | CAM-01 | CSV→C 表生成器（无外部依赖）+ 参考样例 profile（ov4689 例字段，带行号来源列） | build-engineer / hw-reviewer（数据审） | 生成产物 + log |
| WP-S3-CAM-03 | `src/camera/cam_seq.c`、`cam_seq.h` | CAM-01/02 | 顺序校验器（顺序模型规则可配置）+ 有限重试 | hw-reviewer（高风险） | UT-CAM 日志 |
| WP-S3-CAM-04 | `src/camera/cam_hal_mock.c`、`cam_seq_run.c` | CAM-03 | 执行器 + mock HAL（步进日志、注入点、超时模拟） | build-engineer | host-test log |
| WP-S3-CAM-05 | `src/camera/cam_load.c`、`cam_temp_hook.c` | CAM-01/04 | 参数集加载器（版本校验 + 失败回退默认 profile）+ 追溯字段导出（CAM-10）+ 温度联动 hook（CAM-09: 订阅 BAT 事件→降级占位，不设阈值） | build-engineer | host-test log |
| WP-S3-CAM-06 | `dts/rv1126-poc-cam.dtsi`（草稿，仅 CR 形式） | 无（不编译） | DTS 片段草稿（sensor 节点结构；仅样例形状，不含产品数值） | hw-reviewer | 文件 + CR 记录（SR-06） |
| WP-S3-AUD-01 | `src/audio/aud_ops.h`、`aud_types.h` | SYS-01（可选） | `aud_ops_t`、`aud_evt_t`、配置枚举（增益/缓冲档位/溢出策略/优先） | build-engineer | 编译 log |
| WP-S3-AUD-02 | `src/audio/aud_gain_map.c`、`gain_map_tbl.c` | AUD-01 | 增益映射（档位→codec 步进，查表；表项来源列；越界钳制） | build-engineer | host-test log |
| WP-S3-AUD-03 | `src/audio/aud_ring.c` | AUD-01 | SPSC 环形缓冲（`_Atomic` 索引；满/空/回绕/溢出计数；溢出策略枚举） | driver-engineer 复核 | host-test log |
| WP-S3-AUD-04 | `src/audio/aud_sm.c`、`aud_sm.h` | AUD-01/03 | 录音状态机 + mute/关闭可观测（REQ-AUD-08）、错误注入钩子 | build-engineer | host-test log |
| WP-S3-AUD-05 | `src/audio/aud_hal_mock.c` | AUD-01/04 | mock codec（NACK 注入、有限重试上限） | build-engineer | host-test log |
| WP-S3-IMU-01 | `src/imu/imu_report.c`、`imu_types.h` | SYS-01（可选） | 报告解析（长度/字段/坏包丢弃计数）+ 事件/输出类型 | build-engineer | host-test log |
| WP-S3-IMU-02 | `src/imu/imu_events.c` | IMU-01 | 事件引擎（占位事件表 DATA_READY + MOTION）+ 序列化输出（IMU-04） | build-engineer | host-test log |
| WP-S3-IMU-03 | `src/imu/imu_queue.c`、`imu_irq.c` | IMU-01 | 有界队列（满=DROP_OLDEST+计数）、`imu_irq_handler(ts,raw)` 上半部（无锁/无分配/无 IO）、单调时间戳打标 | hw-reviewer（ISR/并发） | host-test log + 结构断言 |
| WP-S3-IMU-04 | `src/imu/imu_hal_mock.c`、`imu_probe.c` | IMU-03 | mock 总线/中断 + ID 自检（IMU-07）+ 故障注入（坏长度/溢出/错 ID） | build-engineer | host-test log |
| WP-S3-IMU-05 | `dts/rv1126-poc-imu.dtsi`（草稿，CR） | 无（不编译） | 自建 IMU 节点草稿（i2c + interrupt + supply 结构；值=UNK-IMU-05） | hw-reviewer | 文件 + CR 记录 |
| WP-S3-LED-01 | `src/led/led_types.h`、`led_policy.c` | SYS-01（可选） | 事件类型、占位语义表（8 状态）、优先级排序（A-10）、pattern id 枚举（值未定） | build-engineer | 编译 log + 表审 |
| WP-S3-LED-02 | `src/led/led_sm.c` | LED-01 | 仲裁状态机（抢占栈/恢复/幂等/未知事件忽略+计数） | hw-reviewer（若共用 PWM 触发） | host-test log |
| WP-S3-LED-03 | `src/led/led_sink.c`、`led_sink_mock.c` | LED-01/02 | `led_sink_ops_t` 输出抽象 + 非阻塞断言（无 sleep/阻塞调用）+ mock sink | build-engineer | host-test log |
| WP-S3-LED-04 | `dts/rv1126-poc-led.dtsi`（草稿，CR） | 无（不编译） | gpio-leds 形态样例（默认占位）与 pwm-leds 备选注记；通道/引脚=UNK-LED-03 | hw-reviewer | 文件 + CR 记录 |
| WP-S3-WIF-01 | `src/wifi/wif_sm.c`、`wif_types.h`、`wif_ops.h` | SYS-01（可选） | 连接/重连退避状态机（退避表配置化、attempts 上限、事件日志）+ mock ops | hw-reviewer（power/并发触发） | host-test log |
| WP-S3-WIF-02 | `src/wifi/wif_cred.c`、`wif_cred_mock.c` | WIF-01 | 凭据不透明 blob 接口（load/save/erase）+ 静态规则（不进日志/不落明文）+ `secret_canary` 检测 | driver-engineer 复核 | host-test log + 静态 grep 记录 |
| WP-S3-WIF-03 | `src/wifi/wif_prov.c` | WIF-01/02 | 配网会话（时限 gate、畸形输入拒绝、无默认口令校验） | build-engineer | host-test log |
| WP-S3-WIF-04 | `src/wifi/wif_link.c` | WIF-01 | 温度联动 hook（订阅 BAT 事件→derate 占位）+ 版本追溯字段（WIF-08） | build-engineer | host-test log |
| WP-S3-WIF-05 | `docs/design/notes/wif-bcmdhd-config.md`（文档，可选） | 无 | `# CONFIG_BCMDHD is not set`（`rv1126_defconfig:152`）的启用建议 + SDIO 节点引用清单（不改内核树，不编构建结果） | hw-reviewer（可选） | 文档 |
| WP-S3-WIF-06 | `dts/rv1126-poc-wif.dtsi`（草稿，CR；写者 driver-engineer、build-engineer 只读） | 无（不编译） | WIF DTS 片段草稿（SDIO 使能例形状，`dts/rv1126-poc-wif.dtsi`；模组/值=UNK-WIF-05） | hw-reviewer | 文件 + CR 记录 |
| WP-S3-USB-01 | `src/usb/usb_vbus_sm.c`、`usb_types.h` | SYS-01（可选） | 插拔检测/去抖状态机（`DETACHED`/`DEBOUNCE`/`ATTACHED_REPORTED`），上报 BAT 接口，不实现限流/切换 | hw-reviewer（power/boot 链触发） | host-test log |
| WP-S3-USB-02 | `src/usb/usb_desc.c`、`usb_desc_tbl.c` | USB-01 | 描述符结构模板（device 通用占位）+ 校验器（长度/一致性/端点地址唯一/字段必填） | build-engineer | host-test log |
| WP-S3-USB-03 | `src/usb/usb_power_if.c` | USB-01 | 供电边界文档化接口（USB→BAT 单向报告；无切换）；SR-08 双写禁止断言 | hw-reviewer | 设计与单测记录 |
| WP-S3-USB-04 | `dts/rv1126-poc-usb.dtsi`（草稿，CR） | 无（不编译） | 复用 evb USB 使能例（`evb-v10:1277-1314`）的片段草稿 | hw-reviewer | 文件 + CR 记录 |
| WP-S3-BAT-01 | `src/battery/bat_chg_sm.c`、`bat_types.h` | SYS-01（可选） | 充电状态机（跟踪、故障态、事件发布）、`bat_evt_pub` 单写接口 | hw-reviewer（power/阈值触发） | host-test log |
| WP-S3-BAT-02 | `src/battery/bat_gauge.c`、`bat_gauge_mock.c` | BAT-01 | 电量换算（空表→`UNCONFIGURED`；gauge 故障降级，BAT-10）+ mock gauge | build-engineer | host-test log |
| WP-S3-BAT-03 | `src/battery/bat_thermal.c`、`bat_lowbat.c` | BAT-01 | 温控等级事件（空表不判定）+ 低电两级状态机 + 关机顺序（业务落盘→断 WiFi→停外设→断电）+ 超时继续（P-BAT-03） | hw-reviewer | host-test log + 顺序断言 |
| WP-S3-BAT-04 | `src/battery/bat_hal_mock.c` | BAT-01/02/03 | mock charger/gauge + 故障注入（NACK/越界/阻塞） | build-engineer | host-test log |
| WP-S3-BAT-05 | `dts/rv1126-poc-bat.dtsi`（草稿，CR） | 无（不编译） | gpio-charger 例 + 自建电量计 I2C 节点草稿（值=UNK-BAT-04/05） | hw-reviewer | 文件 + CR 记录 |
| WP-S3-DTS-01 | `dts/rv1126-poc-*.dtsi`（**写者 driver-engineer、build-engineer 只读、经 CR 队列**，ADR-12 decided；不触碰 `ref/**`） | 各模块 DTS 草稿 | 汇总片段 + SR-03 占用表更新 + CR 记录；**不编 DTB** | hw-reviewer（最高） | CR 记录 + 文件清单 |

## 4. 依赖与串行建议

- 公共先行: WP-S3-SYS-01 → 各模块（仅类型依赖，可并行起草；接口冻结后再回填）。
- 模块内串行: CAM 01→02→03→04→05；AUD 01→(02/03)→04→05；IMU 01→02→(03/04)；LED 01→02→03；WIF 01→(02/03/04)→06；USB 01→(02/03)；BAT 01→(02/03)→04。
- 共享: WP-S3-DTS-01 在模块 04/05 草稿与 WP-S3-WIF-06 完成后串行汇总；`src/common/**` 与 `dts/rv1126-poc-*.dtsi` 写白名单已由用户 2026-12-27 决议（ADR-12 decided: 写者 driver-engineer、build-engineer 只读、变更走 CR 队列）；**M2 于 2026-12-27 签批通过（`Franke`），S3 可派发**（保留项见 `m2-checklist.md` v0.5 §4）。
- hw-reviewer 触发: CAM-03（时序/顺序）、AUD 并发（ring/ring+线程）、IMU-03（ISR）、LED-02（若共用 PWM）、WIF-01/02（power/凭据）、USB-01/03（power/boot 链）、BAT-01/03（阈值/关机）、WP-S3-DTS-01（最高）。审查输出记 `docs/design/hw-review.md`（lead 登记）。

## 5. 未在本 Handoff 内（推迟/不做）

- S4 测试 (`tests/host/**`、test-engineer/UT-*）、S5 真机、S6 发布工件——按阶段门后续派发。
- 内核驱动/DTB 构建、烧录、上板——NOT_RUN/BLOCKED（P-06）。

## 6. S3 W1 完成记录（2026-12-27；lead 派发对照用）

- 状态: **已实现（W1）/S4 已通过（42/42）/M4 通过**（S4 完成记录见 §10）——gcc 编译通过（实现报告）；S4 由 test-engineer 于 2026-12-27 落 `tests/host/**` 并 42/42 PASS。
- 已完成 WP（11 包，含 FU-LED-01）: `WP-S3-SYS-01`、`WP-S3-SYS-02`、`WP-S3-LED-01`、`WP-S3-LED-02`、`WP-S3-LED-03`（含 FU-LED-01: `led_policy_bind` 按实例注入）、`WP-S3-LED-04`、`WP-S3-CAM-06`、`WP-S3-IMU-05`、`WP-S3-WIF-06`、`WP-S3-USB-04`、`WP-S3-BAT-05`。
- 实现要点（与设计同步）: 枚举实际名 `LED_LEVEL_ASSERT/LED_LEVEL_CLEAR`（design §6.1 已统一）；`src/common/watchdog_policy.{h,c}` 已落（`watchdog_policy_default()` enabled=true/timeout_known=false/`WATCHDOG_TIMEOUT_UNSET`、`configure/validate/decide` = DISABLED/NOT_CONFIGURED/ARM、注入点 `watchdog.timeout`、超时仅来自 caller cfg）；六份 DTS 草稿 `dts/rv1126-poc-{led,cam,imu,wif,usb,bat}.dtsi` 仅文本（未跑 dtc/DTB，NOT_RUN）。
- W1 遗留（交 lead/architect）: DTS 草稿登记的 3 组冲突已入 CR 队列（`shared-resources.md` §3.2 CR-W1-01…03: PWM 归属 / I2C 总线地址 / SDIO+USB 引脚，均待裁决）；`UNK-LED-04` 等 UNK 仍开放。
- 未派/待派: W2（AUD-01…05、IMU-01…04、WIF-01…04、WIF-05 文档、USB-01…03、BAT-01…04）与 W3（CAM-01…05、WP-S3-DTS-01）。

## 7. S3 W2 完成记录（2026-12-27）与 follow-up 清单

- 状态: **已实现（W2）/S4 已通过（42/42）/M4 通过**（S4 完成记录见 §10）——五模块各自 gcc 编译通过（实现报告）；S4 UT 42/42 PASS（`docs/evidence/test/2026-12-27-s4/run.log`）。
- 已完成（21 项 = 20 WP + WIF-05 文档）: AUD `WP-S3-AUD-01…05`；IMU `WP-S3-IMU-01…04`；WIF `WP-S3-WIF-01…04` + `WP-S3-WIF-05`（bcmdhd 配置建议文档）；USB `WP-S3-USB-01…03`；BAT `WP-S3-BAT-01…04`。
- 累计进度: W1 11 + W2 21 = **32 / 38 WP 已实现**；待派 **6**（W3: `WP-S3-CAM-01…05` + `WP-S3-DTS-01`）。
- 设计裁定已落（design §12 G-W2-1…8；P 项 29→42〔复核后 44〕、UNK 34→36、A 9→10、ADR 14→17）: 契约/时基/错误码/约定见 `decisions.md` ADR-15…17（M3 2026-12-27 通过后转 `accepted`）。
- **W2 复核轮次 1（hw-reviewer，2026-12-27；记录 `docs/design/hw-review-w2.md`，build-engineer 写，本文件只引用）**: 结论 **条件通过（历史；已由轮次 2 delta 闭环 → 通过，见下）**——Critical 0 / Major 2 / Minor 1 / Nit 1；触发项 **7/8 通过，仅 IMU-03 FAIL**；FU-W2-01/02 复核通过（**CR-W2-01/02 可关闭**）；需先修 **F-1（IMU 队列 seqlock 屏障）、F-2（`mono_clock` ISR 安全，CR-W2-03）** 及 F-3 断言、F-4 nit，再由 fresh reviewer 只复核 delta 后才算 W2 出口通过。
- **follow-up 清单（FU-W2-01/02/03 全部 done 并复核通过；待派 FU = 0）**:

| FU | 模块/文件 | 改什么 | 验证方 | 状态（2026-12-27 刷新） |
|---|---|---|---|---|
| FU-W2-01 | SYS: `src/common/power_evt.h`（新）+ `src/usb/usb_types.h`、`src/battery/bat_types.h`、`usb_vbus_sm.c`、`usb_power_if.c`、`bat_chg_sm.c` | 定义唯一 `power_evt_t{source, present, type_hint}` + `power_evt_sink_ops_t`；两模块类型头改为公共头**类型别名**（字段一一对应，无扩展）；USB 上报 `source=POWER_EVT_SRC_USB`，`usb_power_if.c` 校验 source 必为 USB；BAT `bat_chg_sm.c` 新增 `bat_power_sink_ops()` 接地到 `bat_post_power_evt`（BAT 仍为语义权威）（ADR-15） | build-engineer + hw-reviewer（REQ-SHR-08 权威源） | **done + 复核通过**（W2 复核轮次 1；CR-W2-01 可关闭）：`src/common/power_evt.h` + 别名化 + `bat_power_sink_ops()`；冒烟 USB report → `bat_power_sink_ops` → `bat_post_power_evt` PASS（0 failures） |
| FU-W2-02 | SYS: `src/common/common_types.h/.c`；WIF: `src/wifi/wif_ops_mock.c`、`wif_cred_mock.c` | 追加 `COMMON_ERR_IO`（名称 `"IO"`；旧枚举值未重排，位于 `COMMON_ERR_BLOCKED` 之后、`COMMON_ERR_COUNT` 之前，`COMMON_ERR_COUNT` 8→9）；WIF `status_from_fault` NACK 默认分支改 `COMMON_ERR_IO`，保留 `FAULT_HAL` 日志（ADR-17） | build-engineer | **done + 复核通过**（W2 复核轮次 1；CR-W2-02 可关闭）：`COMMON_ERR_IO` 落盘；WIF mock NACK→`COMMON_ERR_IO`；全仓库无 `common_status_t` 条件 switch（仅名称表补项） |
| FU-W2-03 | IMU: `src/imu/`（队列/ISR 相关）；SYS: `src/common/mono_clock.{h,c}`；AUD: `src/audio/aud_types.h`（F-3 断言，仅此文件） | W2 复核 Major 修复: **F-1** IMU 队列 seqlock 屏障；**F-2** `mono_clock` ISR 安全（经 **CR-W2-03**）；**F-3** 断言；**F-4** nit（细节以 `docs/design/hw-review-w2.md` 为准）；另覆盖 S4 并发/交替覆写用例前置 | hw-reviewer（fresh reviewer 只复核 delta）+ test-engineer（S4 并发/交替覆写用例） | **done + delta 复核通过**（W2 复核轮次 2；commit `3520301`）：F-1/F-2/F-3〔IMU、SYS〕/F-4 全部闭环；AUD 侧 F-3 断言（`src/audio/aud_types.h`）留 follow-up（未闭、非阻塞） |

- F-3 断言归属: AUD 侧断言限 `src/audio/aud_types.h`（随 FU-W2-03 同包带走，**不新开 WP**）；IMU 侧断言在 `src/imu/**` 同包；均归 driver-engineer，test-engineer 复核；其他模块文件不动。截至 2026-12-27: IMU/SYS 侧断言已落（`imu_types.h:14-16`、`mono_clock.c:12-13`，W2 复核轮次 2 F-3 闭环）；**AUD 侧断言未落**（follow-up，`src/audio/aud_types.h` 仍无断言，非阻塞）。
- W2 出口状态: **通过（delta 轮后）**——W2 复核轮次 2（fresh reviewer 只复核 delta，续记 `docs/design/hw-review-w2.md`）：Critical 0 / Major 0 / Minor 0 / Nit 1；F-1、F-2 闭环，delta 无 critical/major/minor，结论 **可结清**；未闭项仅 AUD 断言 follow-up 与 S4 并发/交替覆写用例（不阻塞）。W3（CAM-01…05、WP-S3-DTS-01）已实现并复核轮次 1 → **W3 出口=通过**（见 §8）。

- 编译证据（实现报告）: WSL gcc 37 源文件，两轮（`-Werror` / 外加 `-Wconversion`）exit 0、0 告警（非本文件产出，归档在 evidence 时以实际日志为准）。

- 条件 follow-up（**不派**，待 UNK-IMU-09 核实后决定）: ① 若平台提供 IRQ 硬件时间戳 → 增 `ts` 变体签名（P-IMU-04）；② 若选定器件 WHOAMI 可为 0 → 用 `id_valid` 布尔替代 `IMU_CHIP_ID_UNKNOWN=0` 哨兵（P-IMU-05）。
- W2 遗留: `UNK-AUD-08`（`aud_prio_t` 业务取值）、`UNK-IMU-09`（WHOAMI/硬件时间戳）新开；`CR-W1-01…03` 仍待裁决；`CR-W2-01…03` 均已复核通过（**已关闭**，`shared-resources.md` v0.9；当时记“可关闭”）；`AUD` 断言 follow-up（`src/audio/aud_types.h`）**已于 S4 commit `e60cc06` 补上 → 闭环**（见 §10）；**W2 出口 = 通过（delta 轮后）**；R-3 保留项延续（A-BAT-02 温度量纲为假设，不得据此写阈值）。

## 8. S3 W3 完成记录（2026-12-27）与 W2/W3 出口结论

- 状态: **已实现（W3）/S4 已通过（42/42）/M4 通过**（S4 完成记录见 §10）——gcc 编译通过（`docs/evidence/build/2026-12-27-w3/{compile.log,compile-2.log}`）；S4 UT 42/42 PASS。
- 已完成 WP（6 包）: `WP-S3-CAM-01…05`（`src/camera/**` 13 文件含 `profiles/ov4689_reference.csv`）+ `WP-S3-DTS-01`（6 份 `dts/rv1126-poc-*.dtsi` 汇总，323 行）。累计 **38/38 WP 已实现**（W1 11 + W2 21 + W3 6）；**待派 WP = 0**。
- 实现要点: CAM-01 来源/schema 校验（`cam_error.*`）+ 单一事件号表 `cam_log.h`；CAM-02 生成器 + CSV 样例（生成→编译证据 `w3/gen-compile.log`: 57 行/3532 字节/sha256，两轮 exit 0）；CAM-03 顺序校验 + 有限重试（触发项）；CAM-04 执行器 + mock HAL；CAM-05 加载/回退 + 温度 hook + 追溯导出；DTS-01 仅注释级修订，不编 DTB。
- **W3 复核轮次 1（hw-reviewer，2026-12-27；记录 `docs/design/hw-review-w3.md`，build-engineer 写，本文件只引用）**: Critical 0 / Major 0 / Minor 3 / Nit 1；CAM-01…05 = **5/5 PASS**（CAM-03 触发项 PASS）；DTS-01 PASS（有保留：dtc/DTB NOT_RUN、CR-W1-01…03 待裁决）；**W3 出口 = 通过**（“可过（非阻断 minor 留 S4/delta 处理）”）；R-2/R-3 通过。
- W3 minor/nit 修复（commit `4b008d2`）: minor-1 → 合并单一 CAM 事件号表（`cam_log.h`，seq 1..6 + temp 7/8）；minor-2 → known 值拒绝 UNSET 哨兵 + 结构一致性校验 + 共享来源 helper（`cam_error.*` 抽 helper 供生成器复用）；minor-3 → `docs/evidence/build/2026-12-27-w3/gen-compile.log` 归档；修复后编译两轮 exit 0 / 0 告警 / 44 对象（`w3/compile-2.log`）。**修复后无 fresh reviewer delta 复核记录**（W3 结论为非阻断 minor）→ 列 `m3-checklist.md` 保留项。
- **出口结论**: **W2 出口 = 通过**（delta 轮次 2 后，见 §7）；**W3 出口 = 通过**（轮次 1，保留：dtc/DTB NOT_RUN、CR-W1-01…03 待裁决）；S3 代码完成 **38/38 WP**；M3 于 2026-12-27 签批通过（见 §9、`m3-checklist.md` v0.2）。
- 写范围注: `src/camera/cam_log.h` 为 `src/camera/**` 内新增文件（`shared-resources.md` §3.1 模块目录归 driver-engineer，不构成越界；`m3-checklist.md` M3-EV-05 判定已满足）；后续 WP 清单可追记该文件，非阻断。
- W3 遗留: CAM UNK（`UNK-CAM-06/07/09` 等）仍开放（见 `unknowns.md`）；`CR-W1-01…03` 待裁决；`ADR-15…17` 随 M3 转 `accepted`；AUD 断言 follow-up（`src/audio/aud_types.h`）**已闭**（S4 commit `e60cc06`，见 §10）；S4 已派发并完成（42/42 UT，见 §10）；**M4 2026-12-27 通过 → S5 可派发（PoC 口径，真机/板级 NOT_RUN）**。

## 9. M3 签批（2026-12-27）与 S4 派发

- **M3 通过**: 签批人 `Franke`（用户本人），日期 2026-12-27，结论“通过（接受所列保留项）”；签批栏见 `m3-checklist.md` v0.2 §4（已填）；物证 M3-EV-01…12 全部成立（已满足 9 / 有保留满足 2 / 部分满足 1 以保留项接受）。
- 接受的保留项: ① EV-02 无对象产物 hash（以源码 sha256 + 可复现命令替代）；② EV-07 W3 minor 修复后未做 delta 复核；③ EV-09 DTS-01 dtc/DTB NOT_RUN + CR-W1-01…03 待裁决；④ AUD 断言 follow-up + S4 并发/交替覆写用例；⑤ ADR-15…17 于 M3 确认（已转 `accepted`）。
- **S4 可派发**: lead 可派发 test-engineer；测试范围/写入范围 = `tests/host/**`（新建，当前不存在）+ `docs/test/cases/<模块>.md` + `docs/test/matrix.md`；输入 = `trace.md` §10 的 UT 42 条映射、§8 W3 遗留、`m3-checklist.md` §5 保留项 3–6、各模块 `unknowns.md` 开放 UNK（不得写死取值）；M4 出口由 driver-engineer 复核。**S4 已派发并完成（2026-12-27，42/42 UT，`e60cc06`）→ M4 2026-12-27 签批通过 → S5 可派发（PoC 口径：真机/板级 NOT_RUN）；S6 未开始。详见 §10。**

## 10. S4 完成记录（2026-12-27）与 M4 签批

- 状态: **S4 完成 / M4 通过**（签批人 `Franke`（用户本人），日期 2026-12-27，结论“通过（接受 §4 所列保留项）”；`m4-checklist.md` v0.2）。commit `e60cc06`（S4 测试与证据，18 文件 +5645 −2），其前 `5a16c4c`（M3 签批同步）。
- 出口证据:
  - UT: **42/42 PASS、断言 2716、`make run` exit 0**——`docs/evidence/test/2026-12-27-s4/run.log`（89 行：环境/命令/42 行逐 UT PASS/编译两轮汇总/14 项源码 sha256/说明）+ `notes.md`（10 行）。分模块: SYS 4（162）/ LED 5（250）/ AUD 5（455）/ IMU 6（235）/ WIF 5（677）/ USB 4（212）/ BAT 6（393）/ CAM 7（332）。
  - `tests/host`: 13 个受版本控制文件（`Makefile`、`run.sh`、`harness.c`、`test_harness.h`、`test_main.c` + `test_{sys,led,audio,imu,wifi,usb,battery,camera}.c`；入口 `cd tests/host && make run`）；`tests/host/build/` 为生成物（gitignored）。
  - 编译: S4 期间全量编译链接 `build/host_tests`（44 src 对象 + 10 test 对象）；round1 `-Wall -Wextra -Wpedantic -Werror` exit 0 / 44 对象 / 0 告警，round2 追加 `-Wconversion` exit 0 / 44 对象（`run.log` L67–71，仅汇总行）；源码 sha256 14 项在 `run.log` §4。
  - S4 缺陷修复: ① UT-IMU-04 初跑 FAIL（队列高水位未钳位）→ `src/imu/imu_queue.c` L102–109（`occupancy = (used >= capacity) ? capacity : used + 1` 后再取 max）+ `tests/host/test_imu.c:451` 断言 `high_water <= capacity`，复跑 PASS（73 断言）；② `src/audio/aud_types.h` L213–218 增 lock-free `_Static_assert`（闭合 §7 的 AUD 侧 F-3 follow-up）。修复记录 = commit `e60cc06` + `notes.md` L6（无独立 `DEF-nn` 缺陷单）。
  - M4 签批记录: `m4-checklist.md` v0.2 §4（已填）；**M4-EV-13 已满足**；**M4 = 通过**；M4-EV-12（driver-engineer/hw-reviewer 独立复核）**保持“未满足”，由签批显式接受**（不改写为已满足）。
- 接受的保留项（M4 签批）: ① `docs/test/cases/<模块>.md` 与 `docs/test/matrix.md` 缺失（板级 NOT_RUN 人工步骤清单未落盘）；② 无覆盖率/分支覆盖报告；③ 证据路径 `docs/evidence/test/2026-12-27-s4/` 偏离 plan §2.1 的 `docs/evidence/unit/…`，且仅终轮 log 归档（“三轮一致”无归档）；④ S4 改动含 2 个 `src/` 文件（`imu_queue.c`、`aud_types.h`），超出 M3 §5 原列 S4 写入范围且无独立复核记录（EV-12）；⑤ S4 无独立 hw-reviewer 复核；⑥ M3 保留项延续（对象产物 hash 未归档、W3 修复后无 delta 复核、DTS dtc/DTB NOT_RUN、CR-W1-01…03 待裁决）；⑦ AUD lock-free 断言无独立复核、开放 UNK（UNK-AUD-08、UNK-IMU-09 等）与 `rkwifi/bcmdhd/` 未审阅（文档级）。
- 后续: **S5 可派发（PoC 口径：真机/板级 NOT_RUN）**；S5 产出方案与骨架 = `docs/integration/plan.md`、`docs/integration/matrix.md`（`record.md` 留 S5 执行时创建）；CR-W2-01/02/03 已复核通过（已关闭，`shared-resources.md` v0.9）；CR-W1-01…03 仍待裁决；`m3-checklist.md` 为历史不改；S6 未开始。

## 11. S5 完成记录（2026-12-27）与 M5 签批（附条件通过）

- 状态: **S5 完成（host 子集）/ M5 通过（附条件，签批人 `Franke`，日期 2026-12-27，结论“附条件通过：逐项接受保留与未满足项”）**；`m5-checklist.md` v0.2 §4；commit `4b36f02`（S5 执行，14 文件 +1095/−1），其前 `c666c8d`（S5 骨架 + M4 签批）。**S6 可进入（PoC 口径：真机/板级 NOT_RUN；不得作量产发布）。**
- Host HFI（C5，8 模块）: `cd tests/host && make fault_inj` → `TOTAL: 8 modules, passed=8 failed=0 checks=129`，exit 0；checks: SYS 14 / LED 8 / CAM 18 / AUD 16 / IMU 15 / WIF 20 / USB 23 / BAT 15；证据 `docs/evidence/test/2026-12-27-s5/fault_inj_all.log`（61 行）+ 8 份 `fault_inj_<mod>.log` + `notes.md`（46 行，含 sha256）；注入缝: SYS/AUD/WIF 用共享 `fault_inject`（`watchdog.timeout` / `aud.open` / `wif.ops.connect`、`wif.cred.erase`），LED/CAM/IMU/USB/BAT 用既有 mock/guard 缝（`led_sink_guard`、`cam_hal_mock_inject`、`imu_hal_mock_set_chip_id`/`set_read_status`、power sink + `usb_vbus_sm_post`、`bat_charger_mock_set_status`/`set_nack`），未新增 `src/**` 注入点；host PASS 不构成真机结论。
- S4 回归复跑: `cd tests/host && make clean && make run` → `TOTAL: 42 UTs, passed=42 failed=0 assertions=2716`，exit 0（`docs/evidence/test/2026-12-27-s5/run.log` 58 行；未改 S4 UT 断言、未改 `src/**`）；`tests/host/fault_inj_main.c`（700 行）为独立二进制 `build/fault_inj`，非 42 UT 成员；`tests/host/Makefile` 43 行（+10/−1，新增 `fault_inj` 目标）。
- 执行记录/矩阵: `docs/integration/record.md`（81 行：§1 环境/3 条命令、§2 W1–W6 波次、§3 53 项逐项、§4 8 条 HFI 汇总、§5 解锁条件、§6 M5-EV 对应、§7 DEF）；`docs/integration/matrix.md` v0.2（53 项 = 非 HFI 45 NOT_RUN + HFI 8 主机侧已执行；状态集内 PASS 0/FAIL 0/BLOCKED 0/N/A 0）；`docs/integration/plan.md` v0.2（§9 已决、§10 偏差定稿）；DEF 0（host；首跑 2 处驱动用例假设错误已修 `tests/host/fault_inj_main.c`）。
- M5 签批接受（`m5-checklist.md` v0.2 §4，逐项）: ① EV-04 真机/板级/soak/稳定性/性能/功耗/热/吞吐实测 NOT_RUN → waiver 接受（保持“未满足（已接受/waiver）”，不改写为已满足）；② 45 项非 HFI 不横向重跑；③ EV-10 不补 hw-reviewer 集成风险复核（保持“未满足（已接受）”，沿 S4 先例）；④ 路径/文档偏差（`docs/integration/*`、`docs/evidence/test/2026-12-27-s5/` 采用；`docs/test/*` 缺失沿 M4 接受）；⑤ CR-W1-01…03 待裁决维持阻塞 NOT_RUN；⑥ host 注入缝口径；⑦ 本清单 v0.2 归档待提交、matrix HFI 口径已同步。
- M5 计数: 物证 12 项 = 已满足 8（01/02/03/06/07/08/09/12）/ 保留（已接受）2（05/11）/ 未满足（已接受/waiver）2（04/10）；EV-12 已满足。
- 后续（S6 PoC 发布门禁）: 工件 `docs/release/release-notes.md`、`docs/release/manifest.md`、`docs/release/not-run-register.md`、`docs/design/m6-checklist.md`（**M6 已签：通过（PoC 限定）**，见 §12）；**M6 通过仅代表 PoC 流程验证发布门禁通过，不代表可量产发布；真机缺项必须保持 NOT_RUN**。`m4-checklist.md` 为历史不改。

## 12. S6 完成记录（2026-12-27）与 M6 签批（PoC 限定）——全链 S1–S6 收尾

- 状态: **S6 完成 / M6 通过（PoC 限定，签批人 `Franke`，日期 2026-12-27，结论“通过（仅代表 PoC 流程验证发布门禁通过，不代表可量产发布）”，接受 §4 所列保留与未满足项 1–8）**；`m6-checklist.md` v0.2 §4；工件提交 `952dfc9` + manifest 登记 `5963cae`；v0.2 签批同步待 lead 安排提交。
- M6 物证（13 项，`m6-checklist.md` §1/§3）: 已满足 6（01/03/06/10/12/13）/ 保留（已接受）6（02/04/05/07/09/11）/ 未满足（已接受，NOT_RUN）1（08）。**M6-EV-12（人工 M6 签批）已满足；M6-EV-08（真机烧录与回滚演练）保持“未满足（已接受，NOT_RUN）”，不改写为已满足。**
- 接受的保留/未满足项（§4 原样 1–8）: ① 真机烧录/回滚 NOT_RUN（EV-08 waiver）+ 真机/板级/soak/性能/功耗/热/吞吐 NOT_RUN（M5-EV-04 waiver 延续）；② 无固件镜像/交叉构建/DTB/对象产物 hash（EV-04/09）；③ 无 hw-reviewer 集成复核（M5-EV-10）/无 driver-engineer S4 独立复核（M4-EV-12）；test-engineer 审计/hw-reviewer 安全电源审阅未派发；④ CR-W1-01…03 待裁决、UNK 36 开放、`rkwifi/bcmdhd/` 未审阅（EV-07）；⑤ `docs/test/cases/*` 与 `docs/test/matrix.md` 缺失、路径/证据偏差、45 项非 HFI 未横向重跑；⑥ 安全默认仅 host 静态范围、镜像/调试接口/出厂态检查 NOT_RUN（EV-11）；⑦ 无来源字面值核查仅自检 + 已归档 reviewer 记录（EV-05）；⑧ NR-30/提交口径与 PoC 不打 tag、不发布。
- 发布工件: `docs/release/{release-notes,manifest,not-run-register}.md` + `docs/design/m6-checklist.md`；声明持续生效——**非量产固件、不得对外发布、不得作产品指标；真机缺项保持 NOT_RUN**。
- **全链闭环**: S1（需求评估）→ S2（设计/M2）→ S3（W1–W3，38/38 WP/M3）→ S4（42/42 UT，2716 断言/M4）→ S5（HFI 8/8，129 checks/M5 附条件）→ **S6（M6 通过，PoC 限定）**；签批链 M1-PoC → M2 → M3 → M4 → M5 → M6 完整。**PoC 阶段收尾**。
- 未闭环（PoC 范围外/移交量产阶段）: 真机/板级/仪器实测、镜像/DTB/OTA/回滚演练、CR-W1-01…03 裁决、UNK 36 关闭、`docs/test/*` 补齐、独立复核补派；逐项见 `docs/release/not-run-register.md`（45 矩阵项 + NR-01…NR-30）。
