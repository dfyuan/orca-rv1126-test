# S5 集成矩阵（PoC 口径）· docs/integration/matrix

- 版本: v0.2（2026-12-27，**S5 主机侧子集已执行；M5 已签批（附条件通过）**）；owner: embedded-architect（#high）；状态列由 test-engineer 在 S5 执行时更新（每次更新须附 `docs/integration/record.md` 条目与证据路径）；**v0.2: HFI 状态列与 `record.md` 口径同步（INT-HFI-01…08 = 主机侧已执行〔host PASS，129 checks〕；其余 45 项 NOT_RUN）**
- 上游: `docs/integration/plan.md` v0.2、`docs/integration/record.md` v0.1、`docs/evidence/test/2026-12-27-s5/**`、`docs/design/m5-checklist.md` v0.2、`docs/design/trace.md` v0.5、`docs/design/shared-resources.md` v1.0
- 口径: 状态列仅 {PASS, FAIL, BLOCKED, NOT_RUN, N/A}；非 HFI 45 项 = **NOT_RUN**（未测）；**HFI 8 项（INT-HFI-01…08）= 主机侧已执行**（host 8/8 PASS、129 checks，`record.md` §4 / `docs/evidence/test/2026-12-27-s5/fault_inj_<mod>.log`），按 `record.md` 口径不计真机 PASS、不构成上板结论；“S4 基准（host）”列只引用已归档的 S4 结果（42/42 UT PASS），不表示 S5 集成通过；真机项缺失条件见 `plan.md` §5。
- 与 plan §8.1 的偏差: plan 约定矩阵在 `docs/test/matrix.md`；本 PoC 置于 `docs/integration/matrix.md`——**已由 M5 签批（2026-12-27，附条件通过）接受**（定稿见 `plan.md` v0.2 §10）。

## 1. 跨模块 / 共享（SYS 与运行时权威）

| 集成项 ID | 模块/方向 | 接口 / 契约 / 依赖 | 关联 REQ / ADR / SR | S4 基准（host） | S5 状态 | 原因 / 解锁条件 |
|---|---|---|---|---|---|---|
| INT-SYS-01 | SYS → 全模块 | `mono_clock_ns()` 注入式单调时基（ISR 安全 P-SYS-02/CR-W2-03） | REQ-SYS-09、A-SYS-01、ADR-16 | UT-SYS-01 PASS（52 断言） | NOT_RUN | S5 未执行；真实时钟源缺 UNK-SHR-08 |
| INT-SYS-02 | SYS → 全模块 | `evt_log` 结构化日志 / 统计计数导出 | REQ-SYS-06 | UT-SYS-01/04 PASS | NOT_RUN | S5 未执行；存储介质 UNK-SYS-06 |
| INT-SYS-03 | SYS → 全模块 | 故障注入点注册与恢复 | REQ-SYS-05 | UT-SYS-03 PASS | NOT_RUN | S5 未执行 |
| INT-SYS-04 | SYS → 全模块 | 看门狗策略占位（超时来自配置，无字面默认） | REQ-SYS-10、UNK-SYS-05 | UT-SYS-02 PASS | NOT_RUN | S5 未执行；超时数值 UNK-SYS-05 |
| INT-SYS-05 | SYS ↔ 共享 | 共享初始化顺序 `sys_init_order[]`（占位 UNKNOWN）与模型 A-SHR-01 | A-SHR-01、SR-01…SR-05、UNK-SHR-05/07/08 | 无（仅占位表） | NOT_RUN | 缺时序数值/真机；解锁 = UNK-SHR-05 来源 |
| INT-X-01 | USB → BAT | `power_evt` 单向契约 + `bat_power_sink_ops()`（BAT 语义权威） | REQ-SHR-08、ADR-15、P-USB-04、CR-W2-01（已关闭） | UT-USB-02、UT-BAT-01 PASS | NOT_RUN | S5 未执行 |
| INT-X-02 | USB → BAT | 插拔去抖 / 重复上报幂等 / 类型提示映射 | REQ-USB-04/06、SR-08 | UT-USB-01/02 PASS | NOT_RUN | 真机枚举/检测电路缺 UNK-USB-06 |
| INT-X-03 | BAT → CAM/AUD/WIF/LED/USB | 低电两级广播 + 关机顺序（业务落盘→断 WiFi→停外设→断电） | REQ-SHR-09/11、REQ-BAT-04/05、P-BAT-06/07/08 | UT-BAT-04/05 PASS | NOT_RUN | 真机关机动作与阈值缺 UNK-BAT-06 + 真机 |
| INT-X-04 | BAT → CAM | 温度事件 → `cam_temp_hook` 降级占位 | REQ-SHR-10、REQ-CAM-09、SR-10 | UT-CAM-06 PASS | NOT_RUN | 阈值 UNK-BAT-06；真机联动未测 |
| INT-X-05 | BAT → WIF | 温度事件 → `wif_link` derate hook 占位 | REQ-SHR-10、REQ-WIF-09、SR-10 | UT-WIF-05 PASS | NOT_RUN | 同上 |
| INT-X-06 | BAT → LED | 温度/低电状态事件 → LED（仅经事件） | REQ-SHR-10/13、SR-10/SR-11 | UT-LED-01…05 PASS（host） | NOT_RUN | 同上 |
| INT-X-07 | 全模块 → LED | LED 只消费事件、LED 硬件唯一写者 | REQ-SHR-13、REQ-LED-05、SR-11 | UT-LED-05 PASS | NOT_RUN | 真机 LED 输出缺硬件 |
| INT-X-08 | CAM ↔ WIF | 功耗/吞吐共存预算接口（`budget_hook` 占位） | REQ-CAM-08、REQ-WIF-06、SR-12、UNK-WIF-08 | 无（仅接口占位） | NOT_RUN | 真机实测 + 预算来源缺 |

## 2. LED（3）

| 集成项 ID | 模块/方向 | 接口 / 契约 / 依赖 | 关联 REQ / ADR / SR | S4 基准（host） | S5 状态 | 原因 / 解锁条件 |
|---|---|---|---|---|---|---|
| INT-LED-01 | LED → sink | 输出抽象 `led_sink_ops_t` + P-LED-08 注入缝（`led_policy_bind`） | REQ-LED-01/03/04、P-LED-08、UNK-LED-04 | UT-LED-01/03/04 PASS | NOT_RUN | S5 未执行；真机需硬件 |
| INT-LED-02 | LED 状态机 | 抢占/恢复/栈满（P-LED-06/07）/未知事件忽略 | REQ-LED-02、P-LED-06/07、A-LED-01 | UT-LED-02/05 PASS | NOT_RUN | S5 未执行 |
| INT-LED-03 | LED ↔ DTS/SR | PWM/GPIO 通道归属（LED 形态 gpio vs pwm；pwm0/pwm2/pwm3） | REQ-LED-06、SR-03、UNK-LED-03/05、**CR-W1-01 待裁决** | 无（DTS 草稿） | NOT_RUN | CR-W1-01 未裁决 + UNK-LED-03/05 |

## 3. CAM（5）

| 集成项 ID | 模块/方向 | 接口 / 契约 / 依赖 | 关联 REQ / ADR / SR | S4 基准（host） | S5 状态 | 原因 / 解锁条件 |
|---|---|---|---|---|---|---|
| INT-CAM-01 | CAM ↔ SYS | 顺序校验器 ↔ 共享初始化顺序模型（A-SHR-01/SR-04） | REQ-CAM-06、REQ-SHR-06、A-CAM-01 | UT-CAM-02 PASS | NOT_RUN | 真机时序缺 UNK-CAM-07/UNK-SHR-05 |
| INT-CAM-02 | CAM 内部链 | profile 生成 → 加载（版本校验+回退）→ 追溯导出 | REQ-CAM-02/10/11 | UT-CAM-01/04/05/07 PASS | NOT_RUN | 数值表 UNK-CAM-08；S5 未执行 |
| INT-CAM-03 | CAM → mock HAL | 顺序执行器 + mock HAL + 有限重试 | REQ-CAM-07 | UT-CAM-03 PASS | NOT_RUN | 真机 driver 侧未测（ST-CAM） |
| INT-CAM-04 | CAM 真机链 | sensor 上电/首帧/存储异常/断电/并发（ST-CAM-01…04/06） | REQ-CAM-01/03/04/05/08、UNK-CAM-06/07/08、UNK-CAM-10 | 无 | NOT_RUN | 缺真机 + 选型/datasheet |
| INT-CAM-05 | CAM ↔ DTS/SR | `dts/rv1126-poc-cam.dtsi` + `i2c1` 多 sensor 总线归属 | SR-03/04/05、UNK-CAM-06、**CR-W1-02 待裁决** | 无（DTS 草稿，未编 DTB） | NOT_RUN | CR-W1-02 未裁决 + dtc/DTB NOT_RUN |

## 4. AUD（4）

| 集成项 ID | 模块/方向 | 接口 / 契约 / 依赖 | 关联 REQ / ADR / SR | S4 基准（host） | S5 状态 | 原因 / 解锁条件 |
|---|---|---|---|---|---|---|
| INT-AUD-01 | AUD 增益 | 增益映射查表/越界钳制/注入缝 `aud_gain_map_bind` | REQ-AUD-02/05、P-AUD-06/07/08、UNK-AUD-05/08 | UT-AUD-01 PASS | NOT_RUN | 映射表 UNK-AUD-05/06、优先级 UNK-AUD-08 |
| INT-AUD-02 | AUD 缓冲 | SPSC 环形缓冲满/空/回绕/溢出 + 并发压力 | REQ-AUD-06 | UT-AUD-02/05 PASS | NOT_RUN | 真机 DMA/并发未测 |
| INT-AUD-03 | AUD 状态机 | 录音状态机 + mute/关闭可观测 + 有限重试 | REQ-AUD-07/08 | UT-AUD-03/04 PASS | NOT_RUN | 真机 codec 未选型（UNK-AUD-04） |
| INT-AUD-04 | AUD 真机链 | 板上回环/录放与相机同步/噪声（ST-AUD） | REQ-AUD-01/03、A-AUD-01、UNK-AUD-07 | 无 | NOT_RUN | 缺真机/仪器 + 选型 |

## 5. IMU（4）

| 集成项 ID | 模块/方向 | 接口 / 契约 / 依赖 | 关联 REQ / ADR / SR | S4 基准（host） | S5 状态 | 原因 / 解锁条件 |
|---|---|---|---|---|---|---|
| INT-IMU-01 | IMU 数据链 | 报告解析/坏包丢弃计数 → 事件引擎 → 序列化输出 | REQ-IMU-01/02/04、A-IMU-01 | UT-IMU-01/02 PASS | NOT_RUN | S5 未执行；采样/阈值 UNK-IMU-06 |
| INT-IMU-02 | IMU ISR/线程并发 | 有界队列（DROP_OLDEST+计数）、ISR 非阻塞、seqlock 并发/交替覆写 | REQ-IMU-06、P-IMU-06、CR-W2-03（已关闭） | UT-IMU-03/04/05/06 PASS | NOT_RUN | 真机中断/时序未测 |
| INT-IMU-03 | IMU 时间戳/探测 | ISR 内 `mono_clock_ns()` 时基；ID 自检停用 | REQ-IMU-03/07、ADR-16、P-IMU-04/05、UNK-IMU-09 | UT-IMU-03/05 PASS | NOT_RUN | UNK-IMU-09 未闭（WHOAMI/硬件时间戳） |
| INT-IMU-04 | IMU ↔ DTS/真机 | 自建 `&i2cN` 节点 + 中断/供电（ST-IMU 板上触发/与相机时间戳对齐/低功耗唤醒） | REQ-IMU-03/07、UNK-IMU-04/05、SR-03、**CR-W1-02 待裁决** | 无（DTS 草稿） | NOT_RUN | 缺真机 + 选型/总线/引脚；CR-W1-02 未裁决 |

## 6. WIF（6）

| 集成项 ID | 模块/方向 | 接口 / 契约 / 依赖 | 关联 REQ / ADR / SR | S4 基准（host） | S5 状态 | 原因 / 解锁条件 |
|---|---|---|---|---|---|---|
| INT-WIF-01 | WIF 连接 | 连接/重连退避状态机（退避表配置化、attempts 上限） | REQ-WIF-02、UNK-WIF-06 | UT-WIF-01 PASS | NOT_RUN | 退避参数来源缺（UNK-WIF-06） |
| INT-WIF-02 | WIF 凭据 | 不透明 blob load/save/erase + canary + 任意态擦除→UNPROVISIONED | REQ-WIF-04/11、P-WIF-05 | UT-WIF-02/04 PASS | NOT_RUN | 真机存储/镜像检查未测 |
| INT-WIF-03 | WIF 配网 | 配网会话（时限/畸形输入拒绝/无默认口令） | REQ-WIF-07、ADR-17、P-WIF-04、UNK-WIF-07 | UT-WIF-03 PASS | NOT_RUN | 配网方式 UNK-WIF-07；真机未测 |
| INT-WIF-04 | WIF 追溯/联动 | 版本追溯字段 + 温度事件 derate hook | REQ-WIF-08/09 | UT-WIF-05 PASS | NOT_RUN | 真机未测 |
| INT-WIF-05 | WIF ↔ DTS/SR | `dts/rv1126-poc-wif.dtsi`（SDIO 使能例）+ 模组选型 + `sdcard/sdio` pinmux | SR-03/05、UNK-WIF-05、**CR-W1-03 待裁决** | 无（DTS 草稿） | NOT_RUN | CR-W1-03 未裁决 + UNK-WIF-05 + dtc/DTB NOT_RUN |
| INT-WIF-06 | WIF 真机链 | 配网/吞吐/省电/长稳/与相机共存（ST-WIF） | REQ-WIF-01/03/05/06、UNK-WIF-08、SR-12 | 无 | NOT_RUN | 缺真机/射频环境 |

## 7. USB（4）

| 集成项 ID | 模块/方向 | 接口 / 契约 / 依赖 | 关联 REQ / ADR / SR | S4 基准（host） | S5 状态 | 原因 / 解锁条件 |
|---|---|---|---|---|---|---|
| INT-USB-01 | USB 描述符 | 描述符结构/一致性/端点唯一性校验 + 预算模板占位 | REQ-USB-01（结构部分）、A-USB-01、UNK-USB-04/05 | UT-USB-03/04 PASS | NOT_RUN | 功能组合/预算 UNK-USB-04/05 |
| INT-USB-02 | USB ↔ BAT | 供电边界接口（单向报告，无切换/限流） | REQ-USB-05（边界）、REQ-SHR-08、ADR-15 | UT-USB-01/02（上报侧）PASS | NOT_RUN | 边界已定稿；真机时序 NOT_RUN（UNK-USB-06） |
| INT-USB-03 | USB 真机链 | 多主机 OS 枚举/UVC/MSC/插拔与充电切换（ST-USB） | REQ-USB-01/02/03/05/07/08、UNK-USB-04/05/06 | 无 | NOT_RUN | 缺真机/主机矩阵 |
| INT-USB-04 | USB ↔ DTS/SR | `dts/rv1126-poc-usb.dtsi`（复用 evb 使能例）+ `vup-gpios` 引脚 | SR-03/04、UNK-USB-06、**CR-W1-03 待裁决** | 无（DTS 草稿） | NOT_RUN | CR-W1-03 未裁决 + dtc/DTB NOT_RUN |

## 8. BAT（4）

| 集成项 ID | 模块/方向 | 接口 / 契约 / 依赖 | 关联 REQ / ADR / SR | S4 基准（host） | S5 状态 | 原因 / 解锁条件 |
|---|---|---|---|---|---|---|
| INT-BAT-01 | BAT 充电/换算 | 充电状态机/故障态 + 电量换算（空表 UNCONFIGURED）/ gauge 异常降级 | REQ-BAT-01/02/10、A-BAT-01、UNK-BAT-04/05 | UT-BAT-01/02/06 PASS | NOT_RUN | 映射/换算表 UNK-BAT-04/05 |
| INT-BAT-02 | BAT 温控/低电 | 温控越界广播（空表不判定）+ 低电两级 + 关机顺序 + SHUTDOWN 锁存 | REQ-BAT-03/04/05/08/09、A-BAT-02、UNK-BAT-06 | UT-BAT-03/04/05 PASS | NOT_RUN | 阈值 UNK-BAT-06/07 |
| INT-BAT-03 | BAT 真机链 | 充放电循环/边充边录/温控降级/低电保护实测（ST-BAT） | REQ-BAT-06、UNK-BAT-06/07 | 无 | NOT_RUN | 缺真机 + 电池规格/热敏资料 |
| INT-BAT-04 | BAT ↔ DTS/SR | 电量计 I2C 节点/总线归属 + gpio-charger 例草稿 | SR-03、UNK-BAT-04/05、**CR-W1-02 待裁决** | 无（DTS 草稿） | NOT_RUN | CR-W1-02 未裁决 + dtc/DTB NOT_RUN |

## 9. DTS / 共享资源总检（2）

| 集成项 ID | 模块/方向 | 接口 / 契约 / 依赖 | 关联 REQ / ADR / SR | S4 基准（host） | S5 状态 | 原因 / 解锁条件 |
|---|---|---|---|---|---|---|
| INT-DTS-01 | 共享 DTS | 6 份 `dts/rv1126-poc-*.dtsi`（323 行）dtc/DTB 编译与合入 | SR-03/04/05/06、REQ-SHR-05、ADR-12/14 | 无（草稿仅文本） | NOT_RUN | dtc/DTB NOT_RUN + CR-W1-01/02/03 未裁决 |
| INT-DTS-02 | 共享资源表 | SR-03 引脚占用表（UNK-SHR-07）+ SR-01/02 轨/时钟表（UNK-SHR-05/06/08） | SR-01/02/03、UNK-SHR-05/06/07/08 | 无 | NOT_RUN | 占用表输入缺（原理图/选型） |

## 10. 每模块主机故障注入记录（C5；8 模块各 ≥1 条）——v0.2 主机侧已执行

| 集成项 ID | 模块 | 要求 | 关联判据 | S4 基准（host） | S5 状态 | 原因 / 解锁条件 |
|---|---|---|---|---|---|---|
| INT-HFI-01 | SYS | ≥1 条主机故障注入记录（`fault_inject` 点注入+恢复） | C5 | 无（S4 有 UT-SYS-03 PASS，但非 S5 集成记录） | 主机侧已执行（host PASS，14 checks） | 注入点 `watchdog.timeout`；`record.md` §4 / `fault_inj_sys.log`；真机故障注入 NOT_RUN（缺真机） |
| INT-HFI-02 | LED | ≥1 条主机故障注入记录 | C5 | 无 | 主机侧已执行（host PASS，8 checks） | `led_sink_guard` 虚拟时钟阻塞 sink；`record.md` §4 / `fault_inj_led.log`；真机 NOT_RUN |
| INT-HFI-03 | CAM | ≥1 条主机故障注入记录（HAL 注入/重试） | C5 | 无 | 主机侧已执行（host PASS，18 checks） | `cam_hal_mock_inject` step 2 FAIL；`record.md` §4 / `fault_inj_cam.log`；真机 NOT_RUN |
| INT-HFI-04 | AUD | ≥1 条主机故障注入记录（NACK/溢出） | C5 | 无 | 主机侧已执行（host PASS，16 checks） | 注入点 `aud.open`；`record.md` §4 / `fault_inj_aud.log`；真机 NOT_RUN |
| INT-HFI-05 | IMU | ≥1 条主机故障注入记录（坏包/溢出/错 ID） | C5 | 无 | 主机侧已执行（host PASS，15 checks） | `imu_hal_mock_set_chip_id`/`set_read_status` + 坏长度；`record.md` §4 / `fault_inj_imu.log`；真机 NOT_RUN |
| INT-HFI-06 | WIF | ≥1 条主机故障注入记录（NACK/凭据擦除） | C5 | 无 | 主机侧已执行（host PASS，20 checks） | 注入点 `wif.ops.connect`、`wif.cred.erase`；`record.md` §4 / `fault_inj_wif.log`；真机 NOT_RUN |
| INT-HFI-07 | USB | ≥1 条主机故障注入记录（去抖/上报幂等） | C5 | 无 | 主机侧已执行（host PASS，23 checks） | power sink `COMMON_ERR_IO` + VBUS 抖动/取消样本；`record.md` §4 / `fault_inj_usb.log`；真机 NOT_RUN |
| INT-HFI-08 | BAT | ≥1 条主机故障注入记录（非法组合→FAULT/关机顺序） | C5 | 无 | 主机侧已执行（host PASS，15 checks） | `bat_charger_mock_set_status` 非法组合 + `set_nack`；`record.md` §4 / `fault_inj_bat.log`；真机 NOT_RUN |

注（v0.2）: 8 项均为主机侧合成故障注入（`make fault_inj` → `TOTAL: 8 modules, passed=8 failed=0 checks=129`，exit 0；`docs/evidence/test/2026-12-27-s5/fault_inj_all.log`）；“主机侧已执行”= `record.md` 口径（host PASS），**不是**状态集内的真机 PASS，不构成上板结论。仅 SYS/AUD/WIF 存在共享 `fault_inject_point_t`；LED/CAM/IMU/USB/BAT 使用既有 mock/guard 缝（未新增 `src/**` 注入点）。

## 11. 汇总（2026-12-27，v0.2；M5 已签批）

- 集成项合计 **53** 项（SYS/跨模块 13、LED 3、CAM 5、AUD 4、IMU 4、WIF 6、USB 4、BAT 4、DTS 2、HFI 8）：**状态集内 PASS 0 / FAIL 0 / BLOCKED 0 / NOT_RUN 45 / N/A 0**；另 **HFI 8 项主机侧已执行（host PASS，129 checks；`record.md` §3/§4）**。
- REQ 覆盖: S5 侧 22 条 NOT_RUN REQ（真机阶段）在表中均有对应行（CAM-01/03/04/05/08、AUD-01/03、IMU 精度部分、WIF-01/03/05/06、USB-01/02/03/05/07/08、BAT-06、SYS-01…04）；OUT 10 条不在矩阵（见 `trace.md` §10）。
- 解锁前置: 真机/仪器（Q-34 已删，PoC 无）、硬件选型与 datasheet（UNK-\*）、CR-W1-01…03 裁决、SR 数值/占用表（UNK-SHR-05/06/07/08）、烧录/串口/adb 板级环境——详见 `docs/integration/plan.md` §5 与 `docs/release/not-run-register.md`。
- CR 引用: CR-W2-01/02/03 已复核通过（已关闭，`shared-resources.md` v1.0 §3.3）；CR-W1-01/02/03 待裁决（§3.2，M5 签批接受为保留/阻塞 NOT_RUN）。
- M5 状态: **通过（附条件）**（签批人 `Franke`，2026-12-27；`m5-checklist.md` v0.2 §4）；0 项计入真机 PASS；真机/板级项全部 NOT_RUN；**不得作为量产发布**。
