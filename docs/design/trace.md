# S2 追踪表（trace）· REQ → 设计 → 工作包 → 验证 → 证据（PoC 切片）

- 版本: v0.5（2026-12-27；S3 W2 delta / W3 完成同步；M3 2026-12-27 通过 → S4 可派发，§10 同步；**v0.4: S4 完成（42/42 UT，`e60cc06`）+ M4 2026-12-27 签批通过同步——行内“待 S4 用例”改“已通过 S4（42/42）/M4”，§10 追记 S4/M4 与 `docs/test/*` 缺失（M4 保留项接受）**；**v0.5: S5 host 子集完成（HFI 8/8，129 checks，`4b36f02`）+ M5 2026-12-27 签批（附条件通过）→ 补 §11 HFI 映射行；REQ 行状态不变（真机 NOT_RUN）**）；owner: embedded-architect（#high）
- 上游: `docs/requirements-assessment.md` v0.5（REQ 89 条及状态）、`docs/design/design.md` v0.1（§3–§9 模块章、§10 共享）、`shared-resources.md`（SR-01…12）、`handoff.md`（WP-S3-*）、`unknowns.md`（UNK/A-*）、`m2-checklist.md`（D-EV）
- 状态口径: A* = proposed 来源假设；A = 方案默认/主机可测；NOT_RUN = PoC 不验证（真机阶段）；OUT = PoC 范围外。NOT_RUN/OUT 无 UT 通过判据，仅登记去向（C1/C7 要求有状态、验证/证据形式，不要求 PASS）。

## 1. CAM（12）

| REQ | 状态 | 设计节 | WP | UT / 验证 | 备注 |
|---|---|---|---|---|---|
| REQ-CAM-01 | NOT_RUN | design §3 | — | 真机落盘（ST-CAM-01） | 真机阶段 |
| REQ-CAM-02 | A* | §3.2/3.3 | CAM-02 | UT-CAM-01（字段占位/来源标）+ UNK-CAM-09 | proposed；**已实现（W3，CAM-01/02）/已通过 S4（42/42）/M4** |
| REQ-CAM-03 | NOT_RUN | §3 | — | 真机首帧（ST-CAM-02） | 真机 |
| REQ-CAM-04 | NOT_RUN | §3.5 | — | 真机存储异常（ST-CAM-03） | 真机 |
| REQ-CAM-05 | NOT_RUN | §3.5 | — | 真机断电（ST-CAM-04） | 真机 |
| REQ-CAM-06 | A* | §3.2/3.3 | CAM-03/04 | UT-CAM-02（顺序模型 A-CAM-01）+ UNK-CAM-07 | 实测 NOT_RUN；**已实现（W3，CAM-03/04）/已通过 S4（42/42）/M4** |
| REQ-CAM-07 | A | §3.5 | CAM-03/04 | UT-CAM-03（有限重试/错误码） | **已实现（W3，CAM-03/04）/已通过 S4（42/42）/M4** |
| REQ-CAM-08 | NOT_RUN | §3.3 | — | 真机并发（ST-CAM-06） | 真机；预算接口 SR-12 |
| REQ-CAM-09 | A | §3.5 | CAM-05 | UT-CAM-06（温度事件→降级 hook 占位） | 阈值 UNK；**已实现（W3，CAM-05）/已通过 S4（42/42）/M4** |
| REQ-CAM-10 | A | §3.4/3.7 | CAM-05 | UT-CAM-07（追溯字段导出） | **已实现（W3，CAM-05）/已通过 S4（42/42）/M4** |
| REQ-CAM-11 | A | §3.5 | CAM-05 | UT-CAM-04、UT-CAM-05（版本校验+回退） | **已实现（W3，CAM-05）/已通过 S4（42/42）/M4** |
| REQ-CAM-12 | OUT | — | — | — | PoC 范围外（Q-41 删除） |

## 2. AUD（8）

| REQ | 状态 | 设计节 | WP | UT / 验证 | 备注 |
|---|---|---|---|---|---|
| REQ-AUD-01 | NOT_RUN | §4 | — | 真机采集（ST-AUD-01） | 真机 |
| REQ-AUD-02 | A* | §4.3 | AUD-01/02 | UT-AUD-01（增益映射边界）+ UNK-AUD-05/06 | proposed；**已实现（W2，AUD-01/02）/已通过 S4（42/42）/M4** |
| REQ-AUD-03 | NOT_RUN | §4 | — | 真机同步（ST-AUD-03） | 真机 |
| REQ-AUD-04 | OUT | — | — | — | Q-25 降级；播放/提示音 OUT |
| REQ-AUD-05 | A* | §4.2/4.3 | AUD-02 | UT-AUD-01（映射+越界钳制） | AEC hook 占位；**已实现（W2，AUD-02）/已通过 S4（42/42）/M4** |
| REQ-AUD-06 | A | §4.4 | AUD-03 | UT-AUD-02、UT-AUD-05（满/空/回绕/并发） | **已实现（W2，AUD-03）/已通过 S4（42/42）/M4** |
| REQ-AUD-07 | A | §4.5 | AUD-04/05 | UT-AUD-04（有限重试） | **已实现（W2，AUD-04/05）/已通过 S4（42/42）/M4** |
| REQ-AUD-08 | A | §4.1/4.7 | AUD-04 | UT-AUD-03（mute/关闭可观测） | **已实现（W2，AUD-04）/已通过 S4（42/42）/M4** |

## 3. IMU（7）

| REQ | 状态 | 设计节 | WP | UT / 验证 | 备注 |
|---|---|---|---|---|---|
| REQ-IMU-01 | A* | §5.1/5.3 | IMU-01 | UT-IMU-01（解析/坏包丢弃）+ UNK-IMU-06 | proposed；**已实现（W2，IMU-01）/已通过 S4（42/42）/M4** |
| REQ-IMU-02 | A* | §5.1 | IMU-02 | UT-IMU-02（占位事件表 A-IMU-01） | proposed；**已实现（W2，IMU-02）/已通过 S4（42/42）/M4** |
| REQ-IMU-03 | A | §5.3 | IMU-03 | UT-IMU-03（单调时间戳） | 精度 NOT_RUN；**已实现（W2，IMU-03，P-IMU-04 ISR 签名/ADR-16）/已通过 S4（42/42）/M4**；W2 delta: `mono_clock` ISR 安全（P-SYS-02/CR-W2-03）闭环 |
| REQ-IMU-04 | A | §5.1 | IMU-02 | UT-IMU-02（序列化输出） | **已实现（W2，IMU-02）/已通过 S4（42/42）/M4** |
| REQ-IMU-05 | OUT | — | — | — | Q-29 降级（待机唤醒 OUT） |
| REQ-IMU-06 | A | §5.4 | IMU-03 | UT-IMU-04、UT-IMU-06（溢出计数/ISR 非阻塞断言） | hw-reviewer；**已实现（W2，IMU-03）/已通过 S4（42/42）/M4**；W2 复核轮次 1 FAIL（F-1/F-2）→ **轮次 2（delta）闭环（P-IMU-06/P-SYS-02；W2 出口=通过）**；S4 并发/交替覆写用例已写并通过（UT-IMU-03/04/05/06 PASS，UT-IMU-04 初跑 FAIL 已修复高水位钳位，见 `m4-checklist.md` EV-05） |
| REQ-IMU-07 | A | §5.5 | IMU-04 | UT-IMU-05（ID 自检停用） | **已实现（W2，IMU-04，哨兵 P-IMU-05/UNK-IMU-09）/已通过 S4（42/42）/M4** |

## 4. LED（6）

| REQ | 状态 | 设计节 | WP | UT / 验证 | 备注 |
|---|---|---|---|---|---|
| REQ-LED-01 | A* | §6.1/§6.6 | LED-01 | UT-LED-01（占位语义表覆盖；默认表全 UNKNOWN→OFF；用 `led_policy_bind` 注入已定义 pattern 表断言） | **已实现（W1，LED-01）/已通过 S4（42/42）/M4** |
| REQ-LED-02 | A | §6.1/6.4 | LED-02 | UT-LED-02（抢占/恢复；经 winner + `led_sm_stats_t` + ARBITRATE 日志断言，不依赖 pattern；栈满语义 P-LED-06） | **已实现（W1，LED-02）/已通过 S4（42/42）/M4**；POWER_ON 最低（P-LED-07） |
| REQ-LED-03 | A | §6.8 | LED-01/02 | UT-LED-03（默认态 P-LED-04；默认表下输出=OFF；用 `led_policy_bind` 注入后断言状态→pattern） | **已实现（W1，LED-01/02）/已通过 S4（42/42）/M4** |
| REQ-LED-04 | A | §6.3/6.7 | LED-03 | UT-LED-04（非阻塞断言；不依赖 pattern） | **已实现（W1，LED-03）/已通过 S4（42/42）/M4** |
| REQ-LED-05 | A | §6.4/6.7 | LED-02/03 | UT-LED-05（唯一写者/未知事件；+ code-review；不依赖 pattern） | **已实现（W1，LED-02/03）/已通过 S4（42/42）/M4**；REQ-SHR-13 |
| REQ-LED-06 | A* | §6.2 | LED-04 | SR-03/UNK-LED-05（PWM 归属 CR-W1-01 登记） | **已实现（W1，LED-04 DTS 草稿）/待裁决**；共用控制器触发审查 |

**S4 可测性影响（G-LED-2，2026-12-27；FU-LED-01 已实现同步）**: 默认 `led_policy` 全 `UNKNOWN`→`OFF`，UT-LED-01/UT-LED-03 的状态→pattern 输出断言用已实现的 P-LED-08 注入缝 `led_policy_bind(led_sm_t *, const led_policy_tbl_t *)` 注入已定义 pattern 表（或 UNK-LED-04 取值）即可断言；在此之前仅能断言 `OFF`/winner/`led_sm_stats_t`/ARBITRATE 日志；UT-LED-02/04/05 不受影响。

## 5. WIF（11）

| REQ | 状态 | 设计节 | WP | UT / 验证 | 备注 |
|---|---|---|---|---|---|
| REQ-WIF-01 | NOT_RUN | §7 | — | 真机配网（ST-WIF-01） | 真机 |
| REQ-WIF-02 | A | §7.1/7.4 | WIF-01 | UT-WIF-01（退避/上限 FAILED） | UNK-WIF-06；**已实现（W2，WIF-01）/已通过 S4（42/42）/M4** |
| REQ-WIF-03 | NOT_RUN | — | — | 真机吞吐（ST-WIF-03） | 真机 |
| REQ-WIF-04 | A | §7.2/7.5 | WIF-02 | UT-WIF-02（不透明 blob/擦除/canary） | 镜像检查 NOT_RUN；**已实现（W2，WIF-02）/已通过 S4（42/42）/M4** |
| REQ-WIF-05 | NOT_RUN | — | — | 真机续航 | 真机 |
| REQ-WIF-06 | NOT_RUN | §10 | — | 真机共存（ST）| SR-12 预算接口占位 |
| REQ-WIF-07 | A | §7.5 | WIF-03 | UT-WIF-03（会话时限/畸形拒绝/无默认口令） | **已实现（W2，WIF-03）/已通过 S4（42/42）/M4** |
| REQ-WIF-08 | A | §7.7 | WIF-04 | UT-WIF-05（版本追溯字段） | **已实现（W2，WIF-04）/已通过 S4（42/42）/M4** |
| REQ-WIF-09 | A | §7.5 | WIF-04 | UT-WIF-05（温度事件→derate hook） | **已实现（W2，WIF-04）/已通过 S4（42/42）/M4** |
| REQ-WIF-10 | OUT | — | — | — | 量产/法规（Q-31 删除） |
| REQ-WIF-11 | A | §7.1/7.5 | WIF-01/02 | UT-WIF-04（任意态→擦除→UNPROVISIONED） | **已实现（W2，WIF-01/02，P-WIF-05 序列）/已通过 S4（42/42）/M4** |

## 6. USB（10）

| REQ | 状态 | 设计节 | WP | UT / 验证 | 备注 |
|---|---|---|---|---|---|
| REQ-USB-01 | NOT_RUN | §8.2 | USB-02 | UT-USB-03、UT-USB-04（描述符结构/预算模板占位）；真机枚举 NOT_RUN（ST-USB-01） | 真机；描述符/截图占位已实现（W2，USB-02）/已通过 S4（42/42）/M4 |
| REQ-USB-02 | NOT_RUN | — | — | 真机 MSC（ST-USB-02） | 真机 |
| REQ-USB-03 | NOT_RUN | — | — | 真机 UVC（ST-USB-03） | 真机 |
| REQ-USB-04 | A | §8.1/8.4 | USB-01 | UT-USB-01、UT-USB-02（去抖/上报 BAT 幂等） | SR-08 权威源；**已实现（W2，USB-01，P-USB-04/ADR-15）/已通过 S4（42/42）/M4**；FU-W2-01 done（`src/common/power_evt.h` + `bat_power_sink_ops()`；冒烟 PASS） |
| REQ-USB-05 | NOT_RUN | §8.3 | USB-03 | 设计审查留痕 + 真机时序（示波器） | NOT_RUN；边界已定稿；USB-03 边界接口**已实现（W2）；S4 UT-USB 用例 PASS（42/42）/M4** |
| REQ-USB-06 | A | §8.1/8.5 | USB-01 | UT-USB-01（抖动/重复上报） | **已实现（W2，USB-01）/已通过 S4（42/42）/M4** |
| REQ-USB-07 | NOT_RUN | — | — | 真机矩阵（ST-USB-05） | 真机 |
| REQ-USB-08 | NOT_RUN | — | — | 真机时延（ST-USB-06） | 真机 |
| REQ-USB-09 | OUT | — | — | — | 量产标识（Q-31 删除） |
| REQ-USB-10 | OUT | — | — | — | 量产门禁 |

## 7. BAT（10）

| REQ | 状态 | 设计节 | WP | UT / 验证 | 备注 |
|---|---|---|---|---|---|
| REQ-BAT-01 | A* | §9.1 | BAT-01 | UT-BAT-01（状态跟踪/故障态） | A-03；UNK-BAT-04；**已实现（W2，BAT-01）/已通过 S4（42/42）/M4** |
| REQ-BAT-02 | A | §9.1/9.5 | BAT-02 | UT-BAT-02（换算边界/空表 UNCONFIGURED） | 精度 NOT_RUN；**已实现（W2，BAT-02）/已通过 S4（42/42）/M4** |
| REQ-BAT-03 | A* | §9.3 | BAT-03 | UT-BAT-03（越界广播；空表不判定） | UNK-BAT-06；**已实现（W2，BAT-03，P-BAT-05/06，A-BAT-02 假设）/已通过 S4（42/42）/M4** |
| REQ-BAT-04 | A | §9.1 | BAT-03 | UT-BAT-04（两级） | **已实现（W2，BAT-03）/已通过 S4（42/42）/M4** |
| REQ-BAT-05 | A | §9.1/9.5 | BAT-03 | UT-BAT-05（顺序断言） | REQ-SHR-11；**已实现（W2，BAT-03，P-BAT-06/07/08）/已通过 S4（42/42）/M4** |
| REQ-BAT-06 | NOT_RUN | — | — | 真机边充边用（ST-BAT-06） | 真机 |
| REQ-BAT-07 | OUT | — | — | — | 量产制造（Q-31 删除） |
| REQ-BAT-08 | A | §9.8 | BAT-01 | 设计说明（硬件保护边界不复制） | 文档证据；**已实现（W2，BAT-01）/已通过 S4（42/42）/M4** |
| REQ-BAT-09 | A | §9.1 | BAT-01 | UT-BAT-01 + code-review（唯一发布者） | SR-09/10；**已实现（W2，BAT-01）/已通过 S4（42/42）/M4** |
| REQ-BAT-10 | A | §9.5 | BAT-02/04 | UT-BAT-06（gauge 异常降级） | **已实现（W2，BAT-02/04）/已通过 S4（42/42）/M4** |

## 8. SYS（12）

| REQ | 状态 | 设计节 / SR | WP | UT / 验证 | 备注 |
|---|---|---|---|---|---|
| REQ-SYS-01 | NOT_RUN | — | — | 真机启动计时（ST-SYS-01） | 真机 |
| REQ-SYS-02 | NOT_RUN | — | — | 真机功耗（ST-SYS-02） | 真机 |
| REQ-SYS-03 | NOT_RUN | — | — | 真机热（ST-SYS-03） | 真机 |
| REQ-SYS-04 | NOT_RUN | — | — | 真机 soak（ST-SYS-04） | 真机 |
| REQ-SYS-05 | A | design §2.1 | SYS-02 | UT-SYS-03（注入与恢复） | **已实现（W1，SYS-01/02）/已通过 S4（42/42）/M4** |
| REQ-SYS-06 | A | design §2.1 | SYS-01 | UT-SYS-01、UT-SYS-04（日志/计数导出） | **已实现（W1，SYS-01）/已通过 S4（42/42）/M4** |
| REQ-SYS-07 | OUT | — | — | — | OTA OUT（D-10） |
| REQ-SYS-08 | OUT | — | — | — | 量产门禁 |
| REQ-SYS-09 | A | design §2.1 | SYS-01 | UT-SYS-01（单调时钟注入） | **已实现（W1，SYS-01）/已通过 S4（42/42）/M4**；A-06/A-SYS-01 |
| REQ-SYS-10 | A | design §2.1 | SYS-02 | UT-SYS-02（看门狗策略占位） | **已实现（W1，SYS-02，`watchdog_policy.{h,c}`）/已通过 S4（42/42）/M4**；UNK-SYS-05 |
| REQ-SYS-11 | OUT | — | — | — | 量产制造 |
| REQ-SYS-12 | FACT | design §2.1/2.2 | 全部 | 审查记录（无来源数值不入实现；未测≠通过） | process 纪律 |

## 9. 跨模块共享约束（REQ-SHR，13）

| REQ | 状态 | 设计落点 | 验证 / 证据 | 备注 |
|---|---|---|---|---|
| REQ-SHR-01 | A | SR-01（唯一归属） | shared-resources.md §1；CR 记录 | proposed |
| REQ-SHR-02 | A* | SR-01；UNK-SHR-05/06 | 轨表来源页（待补） | proposed |
| REQ-SHR-03 | A* | SR-02；UNK-SHR-08 | 时钟表来源页（待补） | proposed |
| REQ-SHR-04 | A* | SR-03；UNK-SHR-07 | 占用表 + CR 冲突检查 | proposed |
| REQ-SHR-05 | A | SR-06；ADR-14 | CR 队列记录（`docs/workflow/`，后续） | — |
| REQ-SHR-06 | A* | SR-04/§2 顺序模型；A-SHR-01 | UT-CAM-02 顺序校验；UNK-SHR-05 | 实测 NOT_RUN |
| REQ-SHR-07 | A* | SR-07；UNK-SHR-05 部分 | 启动链来源待查（O:u-boot / rkbin） | A-08 |
| REQ-SHR-08 | A | SR-08 | UT-USB-02 / UT-BAT-01（上报→决策） | W2 实现：USB-01/02 + BAT-01（ADR-15/P-USB-04；FU-W2-01 done: `src/common/power_evt.h`）；余 — |
| REQ-SHR-09 | A | SR-09 | UT-BAT-03、UT-BAT-04；订阅者 hook 测试 | — |
| REQ-SHR-10 | A | SR-10 | UT-BAT-03 + 各模块 hook 测试 | — |
| REQ-SHR-11 | A | SR-09；design §9 | UT-BAT-05（顺序断言） | = REQ-BAT-05 |
| REQ-SHR-12 | A | SR-06 基线记录；design §0 | 基线 commit hash 记录（status.md，后续） | 标签 A；机制已确认 |
| REQ-SHR-13 | A | SR-11；design §6 | UT-LED-05 + code-review | — |

## 10. 汇总

- REQ 合计 89 条: 追踪行 89/89（CAM 12、AUD 8、IMU 7、LED 6、WIF 11、USB 10、BAT 10、SYS 12、SHR 13）。
- 有切片 UT/验证路径的 A/A* 条数: 56 条（A* 15 + A 41）；NOT_RUN 22 条（真机阶段，验证形式已登记）；OUT 10 条（范围外）；FACT 1 条（REQ-SYS-12 纪律）。
- UT 编号: UT-CAM-01…07、UT-AUD-01…05、UT-IMU-01…06、UT-LED-01…05、UT-WIF-01…05、UT-USB-01…04、UT-BAT-01…06、UT-SYS-01…04（共 42 条）。**S4 完成（2026-12-27，commit `e60cc06`）**: 42 条 UT 由 test-engineer 落 `tests/host`（13 个受版本控制文件：`Makefile`、`run.sh`、`harness.c`、`test_harness.h`、`test_main.c` + 8 个 `test_<mod>.c`；入口 `cd tests/host && make run`），42/42 PASS、断言 2716、exit 0，日志 `docs/evidence/test/2026-12-27-s4/run.log`（89 行）+ `notes.md`（10 行）；42 个 UT ID 在 `trace.md` 与 `run.log` 均 42/42 检索命中。**偏差**: plan §2.1 第 4 项所列 `docs/test/cases/<模块>.md` 与 `docs/test/matrix.md` 未落盘、证据目录为 `docs/evidence/test/…` 而非 `docs/evidence/unit/…`——已在 M4 作为保留项被签批人接受（`m4-checklist.md` v0.2 §4）。本表仍为设计层映射，不代替用例文档。
- S4 前置（LED）: FU-LED-01 **已实现**（P-LED-08: `led_policy_bind(led_sm_t *, const led_policy_tbl_t *)`）；S4 以注入 pattern 表或 UNK-LED-04 取值断言 UT-LED-01/03（否则仅能断言 `OFF`）；见 §4 注。**S4 已执行**: UT-LED-01…05 全部 PASS（94/52/40/18/46 断言，`run.log` L20–24）。
- **S3 W1 已实现（2026-12-27；S4 已通过 42/42 / M4 通过）**: WP-S3-SYS-01、SYS-02、LED-01、LED-02、LED-03（+FU-LED-01）、LED-04、CAM-06、IMU-05、WIF-06、USB-04、BAT-05（共 11 包）；状态记为“已实现（W1）/已通过 S4（42/42）/M4”。W1 六份 DTS 草稿（`dts/rv1126-poc-*.dtsi`）仅文本、未跑 dtc/DTB（NOT_RUN），登记的 3 组冲突见 `shared-resources.md` §3.2 CR-W1-01…03（待裁决）。
- **S3 W2 已实现（2026-12-27；S4 已通过 42/42 / M4 通过）**: 20 WP + WIF-05 文档（AUD-01…05、IMU-01…04、WIF-01…05、USB-01…03、BAT-01…04）；相关行已标“已实现（W2）/已通过 S4（42/42）/M4”。累计 32/38 WP；待派 6（CAM-01…05、WP-S3-DTS-01）。W2 裁定见 `design.md` §12（G-W2-1…8；ADR-15…17）；follow-up: **FU-W2-01、FU-W2-02 已实现（done）并复核通过（CR-W2-01/02 已关闭）**——FU-W2-01（`src/common/power_evt.h` 契约头 + 别名化 + `bat_power_sink_ops()`）、FU-W2-02（`COMMON_ERR_IO`；WIF NACK→`COMMON_ERR_IO`+`FAULT_HAL`）；**FU-W2-03 已实现（done）并经 delta 复核通过**（commit `3520301`；F-1 队列 seqlock 屏障 + 元数据原子、F-2 `mono_clock` ISR 安全〔CR-W2-03〕、F-3 断言〔IMU/SYS 闭环；AUD 侧 `src/audio/aud_types.h` 的 lock-free `_Static_assert` 已于 S4 commit `e60cc06` 补齐 → 闭环〕、F-4 nit；P-IMU-06、P-SYS-02）；**W2 复核轮次 1（`docs/design/hw-review-w2.md`）: 条件通过（历史）——Critical 0 / Major 2 / Minor 1 / Nit 1；触发项 7/8（仅 IMU-03 FAIL）；轮次 2（delta，fresh reviewer）: Critical 0 / Major 0 / Minor 0 / Nit 1，F-1…F-4 闭环，出口=可结清 → W2 出口=通过**（当时未闭的 AUD 断言 follow-up 与 S4 并发/交替覆写用例现已分别由 `e60cc06`〔`aud_types.h` 断言〕与 S4 UT-IMU-03/04/05/06 PASS 关闭）；CR 见 `shared-resources.md` §3.3（CR-W2-01/02/03 均已复核通过（已关闭））。
- **S3 W3 已实现（2026-12-27；gcc 两轮 44 对象 exit 0 / 0 告警〔`docs/evidence/build/2026-12-27-w3/compile-2.log`〕；S4 已通过 42/42 / M4 通过）**: 6 WP（CAM-01…05 + WP-S3-DTS-01；6 份 `dts/rv1126-poc-*.dtsi` 汇总 323 行，草稿未合入、不编 DTB〔NOT_RUN〕）；累计 **38/38 WP**、待派 WP 0；上表 CAM 行与 IMU 行已同步“已实现（W3/W2）/已通过 S4（42/42）/M4”。**W3 复核轮次 1（`docs/design/hw-review-w3.md`）: Critical 0 / Major 0 / Minor 3 / Nit 1，CAM-01…05 5/5 PASS（CAM-03 触发 PASS）、DTS-01 PASS（保留: dtc/DTB NOT_RUN、CR-W1-01…03 待裁决）→ W3 出口=通过（可过）**；3 minor + nit 已修（`4b008d2`: `cam_log.h` 单事件表、known 哨兵校验 + 共享来源 helper、`w3/gen-compile.log` 证据；修复后无 reviewer delta 记录 → `m3-checklist.md` 保留项，已被 M3 接受）；`ADR-15…17` 随 M3 转 `accepted`；**M3 于 2026-12-27 签批通过（`Franke`，接受所列保留项）→ S4 可派发**（`m3-checklist.md` v0.2）。**S4 完成（2026-12-27，`e60cc06`）**: 42/42 UT PASS（断言 2716，`docs/evidence/test/2026-12-27-s4/run.log` 89 行 + `notes.md` 10 行），`tests/host` 13 文件；期间修 UT-IMU-04 高水位钳位（`src/imu/imu_queue.c`）并补 AUD lock-free 断言（`src/audio/aud_types.h`）。**M4 于 2026-12-27 签批通过（`Franke`，结论“通过，接受 §4 所列保留项”）→ S5 可派发（PoC 口径：真机/板级 NOT_RUN）**（`m4-checklist.md` v0.2；M4-EV-12 独立复核未满足但被签批接受、`docs/test/*` 缺失与证据路径偏差被接受）。
- 待补（S5/后续）: ST-NN 真机用例文件与实测（S5 NOT_RUN 登记；缺真机/仪器/硬件资料）、`docs/test/cases/<模块>.md` 与 `docs/test/matrix.md`（M4 保留项已接受；S5 侧以 `docs/integration/` 承接，M5 签批接受偏差）；DTS 草稿 dtc/DTB 仍 NOT_RUN、CR-W1-01…03 待裁决；开放 UNK（UNK-AUD-08、UNK-IMU-09 等）。AUD 断言 follow-up 已闭（`e60cc06`）。
- **S5 完成（2026-12-27，host 子集，commit `4b36f02`）与 M5 签批（附条件通过）**: host HFI 8/8 模块 PASS、129 checks（`docs/evidence/test/2026-12-27-s5/fault_inj_all.log`）；S4 42/42 UT 复跑一致（`run.log` 58 行）；`docs/integration/record.md` 81 行；`docs/integration/matrix.md` v0.2 = 非 HFI 45 项 NOT_RUN + HFI 8 项主机侧已执行；**REQ 行状态不变**（22 NOT_RUN + 10 OUT；host 记录不改变 REQ 状态、不计真机 PASS）；M5-EV-04（真机/soak/功耗实测 waiver）/EV-10（不补 hw-reviewer 集成复核）保持“未满足（已接受）”。HFI 映射见 §11；完整 NOT_RUN 登记见 `docs/release/not-run-register.md`。

## 11. S5 主机侧集成 / HFI 映射（2026-12-27；M5 附条件通过）

- 口径: 仅映射 **C5 主机侧故障注入记录**（`docs/integration/matrix.md` §10 的 INT-HFI-01…08、`docs/integration/record.md` §4、`docs/evidence/test/2026-12-27-s5/fault_inj_<mod>.log`）；**“主机侧已执行（host PASS）”不改变 REQ 状态、不计真机 PASS**；真机/板级项仍全部 NOT_RUN（`docs/release/not-run-register.md`）。

| HFI ID | 模块 | 关联 REQ / 判据 | 注入缝 / 注入点 | 结果（host） | 证据 |
|---|---|---|---|---|---|
| INT-HFI-01 | SYS | REQ-SYS-05（注入与恢复）；C5 | 共享 `fault_inject`：`watchdog.timeout`（`watchdog_policy_hook`） | PASS（14 checks） | `fault_inj_sys.log` |
| INT-HFI-02 | LED | REQ-LED-04（非阻塞输出）/ C5 | `led_sink_guard` 虚拟时钟阻塞 sink | PASS（8 checks） | `fault_inj_led.log` |
| INT-HFI-03 | CAM | REQ-CAM-07（有限重试/错误码）；C5 | `cam_hal_mock_inject` step 2 FAIL | PASS（18 checks） | `fault_inj_cam.log` |
| INT-HFI-04 | AUD | REQ-AUD-07（有限重试）；C5 | 共享 `fault_inject`：`aud.open`（`aud_sm_cfg.inject_reg`） | PASS（16 checks） | `fault_inj_aud.log` |
| INT-HFI-05 | IMU | REQ-IMU-01（坏包/解析）、REQ-IMU-06（队列/ISR）、REQ-IMU-07（ID 自检）；C5 | `imu_hal_mock_set_chip_id` / `set_read_status` + 坏长度报告 | PASS（15 checks） | `fault_inj_imu.log` |
| INT-HFI-06 | WIF | REQ-WIF-02（重连退避）、REQ-WIF-04/11（凭据擦除）；C5 | 共享 `fault_inject`：`wif.ops.connect`、`wif.cred.erase` | PASS（20 checks） | `fault_inj_wif.log` |
| INT-HFI-07 | USB | REQ-USB-04（上报幂等）、REQ-USB-06（去抖）；C5 | power sink `COMMON_ERR_IO` + VBUS 抖动/取消样本（`usb_vbus_sm_post`） | PASS（23 checks） | `fault_inj_usb.log` |
| INT-HFI-08 | BAT | REQ-BAT-01（状态/故障态）、REQ-BAT-03/04（温控/低电）、REQ-BAT-05（关机顺序）；C5 | `bat_charger_mock_set_status` 非法组合 + `set_nack` | PASS（15 checks） | `fault_inj_bat.log` |

- 合计: 8 模块 / 8 PASS / 129 checks（SYS 14 + LED 8 + CAM 18 + AUD 16 + IMU 15 + WIF 20 + USB 23 + BAT 15）；`make fault_inj` exit 0（`docs/evidence/test/2026-12-27-s5/fault_inj_all.log`）。真机故障注入（掉电重启/低电关机/过温/存储异常实机）NOT_RUN。
