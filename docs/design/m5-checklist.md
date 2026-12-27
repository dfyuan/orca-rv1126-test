# M5 出口物证清单与 DoD 映射（m5-checklist）· S5 系统集成（PoC）

- 版本: v0.2（2026-12-27，**M5 已签批（附条件通过）；S6 可进入**）；状态: **M5 通过（附条件）**（签批人 `Franke`（用户本人），日期 2026-12-27，结论“附条件通过：逐项接受保留与未满足项”——EV-04 真机/soak/功耗实测 waiver〔PoC NOT_RUN〕、EV-10 不补 hw-reviewer 集成复核〔沿 S4 先例〕、45 项非 HFI 不横向重跑、路径偏差接受）；owner: embedded-architect（#high）；执行方: test-engineer（#low）；验证方: hw-reviewer（集成风险，**未派发、不补——已由签批接受**）+ 人工（真机/实测 NOT_RUN）+ 人工签批人 `Franke`（M5 已签）
- 上游: `docs/multi-agent-firmware-plan.md` §2.1（S5 产出物）、§2.4（S5/M5 DoD）、§7.1/§7.2（M5 门槛与发布门禁）、`docs/design/m4-checklist.md` v0.2（M4 通过、S5 可派发）、`docs/integration/{plan,matrix,record}.md`、`docs/evidence/test/2026-12-27-s5/**`、`tests/host/{fault_inj_main.c,Makefile}`、`docs/design/{trace,shared-resources,decisions,unknowns,handoff}.md`、commit `c666c8d`（S5 骨架）、`4b36f02`（S5 执行结果）
- 口径: 状态集仅 {PASS, FAIL, BLOCKED, NOT_RUN, N/A}；NOT_RUN/BLOCKED 不得记为 PASS；主机侧 HFI PASS 仅覆盖 mock/guard/虚拟时钟等 host 注入缝，**不构成真机/板级结论**；未归档运行结果不计为证据；本清单不代替人工签批。**M5 通过为附条件通过（PoC 口径）：EV-04/EV-10 保持“未满足（已接受/waiver）”，不改写为已满足；真机/板级项仍全部 NOT_RUN。**

## 1. M5 出口物证（M5-EV-01…M5-EV-12，对应 `plan.md` §7 候选）

| 物证 ID | 物证 | 对应 DoD（plan §2.4 S5 / §7.1 / C5） | 当前状态 | 位置 / 缺口 |
|---|---|---|---|---|
| M5-EV-01 | 集成计划 `docs/integration/plan.md` + 矩阵 `docs/integration/matrix.md`（53 项）；所有格 ∈ 状态集 | §2.4 M5 条 1；C5 | 已满足（形式；保留项已接受） | 53 项 = SYS/跨模块 13 + LED 3 + CAM 5 + AUD 4 + IMU 4 + WIF 6 + USB 4 + BAT 4 + DTS 2 + HFI 8；**矩阵 v0.2 口径：非 HFI 45 项 NOT_RUN；HFI 8 项主机侧已执行（host PASS，见 `record.md` §3/§4）；PASS 0 / FAIL 0 / BLOCKED 0 / N/A 0（状态集内）**。缺口: ① 路径偏差已由 M5 签批接受；② 矩阵 HFI 状态列已与 `record.md` 口径同步（v0.2 修正）；③ 8 项解锁条件/45 项 NOT_RUN 见 `docs/release/not-run-register.md` |
| M5-EV-02 | 执行记录 `docs/integration/record.md`（81 行）：每项用例/执行人/时间/命令/证据/结论/缺陷；`make run` 42/42 复跑 | §2.4 M5；C5 | 已满足（host 子集） | `record.md` §1（3 条命令）、§2（W1–W6 波次状态）、§3（53 项逐项）、§4（8 条 HFI 汇总）、§5–§7；复跑 `docs/evidence/test/2026-12-27-s5/run.log`（58 行）: `TOTAL: 42 UTs, passed=42 failed=0 assertions=2716`（exit 0，未改任何 S4 UT 断言、未改 `src/**`）。缺口: 仅 host 子集；真机/人工记录缺（NOT_RUN） |
| M5-EV-03 | 每模块 ≥1 条主机故障注入记录（8 模块）+ 注入缝说明 | C5；“每模块 1 条” PoC 判据 | 已满足（host 侧） | `make fault_inj` → `TOTAL: 8 modules, passed=8 failed=0 checks=129`（exit 0）；`fault_inj_all.log`（61 行）+ 8 份 `fault_inj_<mod>.log`（16–19 行/份）；checks: SYS 14 / LED 8 / CAM 18 / AUD 16 / IMU 15 / WIF 20 / USB 23 / BAT 15。注入缝: **共享 `fault_inject`** 仅 SYS（`watchdog.timeout`）、AUD（`aud.open`）、WIF（`wif.ops.connect`/`wif.cred.erase`）；LED/CAM/IMU/USB/BAT 用既有 mock/guard 缝（`led_sink_guard`、`cam_hal_mock_inject`、`imu_hal_mock_set_chip_id`/`set_read_status`、power sink + `usb_vbus_sm_post`、`bat_charger_mock_set_status`/`set_nack`），日志已明示；**未新增 `src/**` 注入点**。缺口: 仅 host 合成注入；真机故障注入实测 NOT_RUN |
| M5-EV-04 | 真机/板级/soak/稳定性/性能/功耗/热/吞吐实测（ST-\*） | §2.4 M5 条 2；plan §2.1 S5 | **未满足（已接受/waiver — M5 签批 2026-12-27；PoC NOT_RUN）** | 无真机/仪器（Q-34 已删）；缺 datasheet/选型（UNK-CAM-06/07/08、UNK-AUD-04/05/06/07、UNK-IMU-04/05/06、UNK-BAT-04/05/06/07）、共享数值（UNK-SHR-05/06/07/08）、CR-W1-01…03 裁决；6 份 DTS 草稿未编 dtc/DTB；`matrix.md` 45 项 NOT_RUN；`record.md` §5 解锁条件；签批接受 waiver（**不改写为已满足**） |
| M5-EV-05 | 故障注入与恢复（掉线、断电重启、低电、过温、存储异常）结果记录 | §2.4 M5 条 3 | 保留（已接受；host 部分已满足；真机部分 NOT_RUN） | host: WIF connect NACK/erase NACK、USB sink IO + VBUS 抖动/取消、BAT 非法组合/NACK、AUD open HAL、CAM HAL 重试/预算耗尽、IMU 错 ID/总线错/坏长度、SYS watchdog timeout、LED 阻塞 sink（`fault_inj_*.log`，均含还原步）。缺口: **断电重启、低电关机实测、过温、存储异常真机项 NOT_RUN**（缺真机/仪器）；M5 签批接受 |
| M5-EV-06 | 缺陷单/修复记录（`DEF-nn`）或“0 缺陷”声明 | §2.4 M5 条 2 | 已满足（host 侧，DEF 0） | `record.md` §7: host HFI 与 42 UT 复跑 **DEF 0**；驱动首跑 2 处失败（LED 时钟计数、CAM mock history 未重置）均为驱动用例假设错误，已修 `tests/host/fault_inj_main.c` 并复跑 8/8 PASS，不改 `src/**`。缺口: 无 `DEF-nn` 缺陷单（无 src 缺陷）；真机缺陷未知 |
| M5-EV-07 | CR 状态引用（CR-W1 / CR-W2） | SR/DTS 集成前置 | 已满足（登记；CR-W1 待裁决已由 M5 签批接受为阻塞 NOT_RUN） | `shared-resources.md` v1.0 §3.2/§3.3 + `plan.md` v0.2 §4: **CR-W1-01/02/03 待裁决**（PWM 归属 / i2c1 多 sensor + IMU、电量计总线 / SDIO pinmux + USB `vup-gpios`）→ 阻塞 INT-LED-03、INT-CAM-05、INT-IMU-04、INT-BAT-04、INT-WIF-05、INT-USB-04、INT-DTS-01/02；**CR-W2-01/02/03 已复核通过（已关闭）**。缺口: CR-W1 裁决未落（M5 签批接受为保留/阻塞 NOT_RUN，量产前须裁决） |
| M5-EV-08 | 共享资源检查（SR-01…12、DTS 草稿、`sys_init_order[]`、占用表） | SR/共享初始化顺序 | 已满足（登记，内容不变） | `plan.md` §4: SR-01…12 全部 proposed 无硬件数值；DTS 6 份草稿（323 行）未编（dtc/DTB NOT_RUN）；`sys_init_order[]` 占位（UNK-SHR-05）；SR-03 占用表 UNK-SHR-07；SR-12（CAM↔WIF 预算）仅接口占位（INT-X-08 NOT_RUN）；本轮未新增冲突。缺口: 真实占用表冲突检查需 UNK-SHR-07 关闭后才有输入 |
| M5-EV-09 | S5 DoD 对照表（plan §2.4 S5 三条） | §2.4 | 已满足（本文件 §2） | `plan.md` §7 M5-EV-09 原标“待写”→ 本文件 §2 落盘；三条 DoD 逐项状态见 §2 |
| M5-EV-10 | hw-reviewer 集成风险复核记录（SR-08 权威源、跨模块并发/共享资源） | §2.1 S5 验证方；§7.1 M5 | **未满足（已接受；M5 签批 2026-12-27：不补 hw-reviewer 集成复核，沿 S4 先例）** | 无 `docs/design/hw-review-integration.md` 或续记 hw-review；S4 亦无复核记录（已被 M4 签批接受，先例）；签批明确接受本项、**不改为已满足** |
| M5-EV-11 | NOT_RUN/OUT 登记与偏差接受记录 | §7.1/§7.2 纪律 | 保留（已接受；登记已满足；偏差接受 2026-12-27 已签批） | 22 条 NOT_RUN REQ + 10 条 OUT（`trace.md` §10）；`matrix.md` 53 项: host 已执行 8（INT-HFI-01…08）/ NOT_RUN 45；完整登记 `docs/release/not-run-register.md`；偏差均已接受: ① `docs/integration/*` + `docs/evidence/test/2026-12-27-s5/` 路径（替代 plan §8.1 `docs/test/matrix.md`、`docs/evidence/system/<date>-<rev>/`）② `docs/test/` 仍缺（沿 M4 接受先例，仍缺）③ 45 项非 HFI 集成项未在 S5 横向重跑 ④ host C5 仅失败注入子集（真机部分 NOT_RUN）⑤ 无 hw-reviewer 复核 ⑥ host 注入缝口径（仅 SYS/AUD/WIF 共享 `fault_inject`）⑦ `matrix.md` HFI 口径已在 v0.2 同步；本清单 v0.2 待提交 |
| M5-EV-12 | 人工 M5 签批（签批人/日期/结论 + 是否接受保留项） | §7.1 M5（人工确认实测结果） | **已满足**（2026-12-27 签批：`Franke`，结论“附条件通过，逐项接受保留与未满足项”） | 本文件 §4 签批栏（已填） |

**补充核查（映射到上表）**
- **无来源字面值核查**（→ M5-EV-03/06）: `tests/host/fault_inj_main.c` L27–32 声明“All numeric vectors are test inputs, not product values”；`notes.md` 与 `record.md` 均未把合成 ID/长度/时钟/阈值（如 `0x1234`/`0x9999`、`bad_len 5!=6`、`virtual_step_ns=7`、`times`/`checks` 计数）记为产品真值；未改 `src/**`，无新增硬件字面常量。保留: 无归档自动 grep 记录；无 hw-reviewer 独立核查（→ M5-EV-10，已接受）。
- **未回归核查**（→ M5-EV-02）: `make run` 复跑 42/42 passed、2716 断言，与 M4 归档 `docs/evidence/test/2026-12-27-s4/run.log` 一致；`tests/host/Makefile` 仅 +10/−1（新增 `fault_inj` 目标，`run`/42 UT 不变；43 行）；`fault_inj` 为独立二进制 `build/fault_inj`，非 42 UT 成员。
- **证据归档清单**（→ M5-EV-01…06）: `docs/evidence/test/2026-12-27-s5/` 共 11 文件: `notes.md`、`run.log`（58 行）、`fault_inj_all.log`（61 行）、`fault_inj_{sys,led,cam,aud,imu,wif,usb,bat}.log`（8 份）；`tests/host/fault_inj_main.c` 700 行 + `tests/host/Makefile` 变更（sha256 见 `notes.md`）；`docs/integration/{plan,matrix,record}.md` 3 份（v0.2 同步见各文件）。

## 2. S5 DoD 对照（plan §2.4 S5 三条）

| S5 DoD 条目 | 对应物证 | 现状 | 差距 / 关闭条件 |
|---|---|---|---|
| `matrix.md` 所有用例状态属于 {PASS, FAIL, BLOCKED, NOT_RUN, N/A}，未测不等于通过 | M5-EV-01/11 | 已满足（形式；保留项已接受） | 53 项状态 ∈ 状态集：非 HFI 45 项 NOT_RUN；HFI 8 项仅在 host 侧执行（host PASS，不计真机 PASS）；45 项 NOT_RUN 登记解锁条件；路径偏差已接受；矩阵 HFI 口径已与 record 同步（v0.2） |
| 无未关闭 critical/major，或有人签署风险接受；soak/稳定性/性能/功耗/热实测数据归档 | M5-EV-04/06 | 未满足（host 部分: host HFI + UT 0 缺陷；实测部分 NOT_RUN）→ **签批 waiver 接受（PoC NOT_RUN）** | host: DEF 0、无新 critical/major；实测: soak/稳定性/性能/功耗/热全部 NOT_RUN（缺真机/仪器/UNK/CR 裁决）→ M5 签批人接受 waiver（EV-04 保持未满足）；量产前须补实测或书面风险接受 |
| 故障注入与恢复（掉线、断电重启、低电、过温、存储异常）均有结果记录；人工确认 M5 | M5-EV-05/12 | 保留（host 部分已记录；真机项 NOT_RUN，已接受）；**人工确认 M5 已签（EV-12 已满足）** | host: 8 模块 HFI 含掉线/错误恢复/还原记录；缺口: 断电重启/低电/过温/存储异常真机实测 NOT_RUN（保持登记）；M5 签批栏已填 |

## 3. 计数与状态快照（2026-12-27，以仓库文件为准）

- 计数: **WP 38/38** 已实现；**UT 42/42** PASS（断言 2716，S5 复跑一致）；**HFI 8 模块 / passed=8 failed=0 / checks=129**（SYS 14 / LED 8 / CAM 18 / AUD 16 / IMU 15 / WIF 20 / USB 23 / BAT 15）；**P 44**；**UNK 36**；**A 10**；**ADR 17**（16 accepted + 1 decided）；**CR 6**（CR-W1-01…03 待裁决；CR-W2-01…03 已关闭）；**矩阵 53 项 = host 侧已执行 8（INT-HFI-01…08）+ NOT_RUN 45**（状态集内 PASS 0 / FAIL 0 / BLOCKED 0 / N/A 0）；REQ 89（S5 阶段 22 NOT_RUN + 10 OUT）。
- 交付/变更（commit `4b36f02` `test(s5)`）: 14 文件 +1095/−1——新增 `docs/integration/record.md`（81 行）、`docs/evidence/test/2026-12-27-s5/**`（11 文件）、`tests/host/fault_inj_main.c`（700 行）；修改 `tests/host/Makefile`（43 行，+10/−1）；此前 `docs/integration/{plan,matrix}.md` 在 `c666c8d` 提交。本文件 `docs/design/m5-checklist.md` v0.2 与同步文档（`matrix.md` v0.2、`plan.md` v0.2、`handoff.md` v0.12、`trace.md` v0.5、`shared-resources.md` v1.0、`design.md` v0.11、`decisions.md` v0.9）及 S6 工件（`docs/release/**`、`m6-checklist.md`）**本轮未提交**（待 lead 安排提交）。
- **M5 12 项: 已满足 8（01/02/03/06/07/08/09/12）/ 保留（已接受）2（05/11）/ 未满足（已接受/waiver）2（04/10）**。M5 = 通过（附条件）；**S6 可进入**（PoC 口径）。

## 4. M5 签批栏（已填写）

- 签批人: `Franke`（用户本人）
- 日期: 2026-12-27
- 结论（通过 / 附条件通过 / 不通过）: **附条件通过（逐项接受保留与未满足项；PoC 口径；S6 可进入）**
- 是否接受保留项/未满足项（逐项勾选: 接受 / 不接受 / 补件）: **1–7 全部接受（无补件）**
  1. **接受（waiver）**——M5-EV-04 未满足: 真机/板级/ST-\* 全部 NOT_RUN；soak/稳定性/性能/功耗/热/吞吐实测数据缺失（PoC NOT_RUN；缺真机/仪器 Q-34、UNK、CR-W1 裁决）。EV-04 保持“未满足（已接受/waiver）”，不改写为已满足。
  2. **接受**——45 项非 HFI 集成项未在 S5 横向重跑（仅引用 S4 42/42 UT 基准）；不另派 host 横向重跑。
  3. **接受**——M5-EV-10 未满足: 不补 hw-reviewer 集成风险复核（沿 S4 无复核被 M4 接受先例）。EV-10 保持“未满足（已接受）”。
  4. **接受**——路径/文档偏差定稿: `docs/integration/{plan,matrix,record}.md` 替代 `docs/test/matrix.md`；`docs/evidence/test/2026-12-27-s5/` 替代 `docs/evidence/system/<date>-<rev>/`；`docs/test/`（`cases/<模块>.md`、`matrix.md`）缺失沿 M4 接受先例（定稿见 `docs/integration/plan.md` v0.2 §10）。
  5. **接受**——CR-W1-01…03 待裁决阻塞项延续（INT-LED-03、INT-CAM-05、INT-IMU-04、INT-BAT-04、INT-WIF-05、INT-USB-04、INT-DTS-01/02 保持 NOT_RUN）；量产前须裁决。
  6. **接受**——host 侧注入缝口径: 仅 SYS/AUD/WIF 用共享 `fault_inject`；LED/CAM/IMU/USB/BAT 用既有 mock/guard 缝（未新增 `src/**` 注入点）；host PASS 不构成真机结论。
  7. **接受**——本清单 v0.2 待归档提交（本轮不提交 git）；`matrix.md` HFI 状态列与 `record.md` 口径差已在 v0.2 同步修正（8 主机侧已执行 / 45 NOT_RUN）。

**生效表述（v0.2）**: 上栏已填，**M5 通过（附条件，2026-12-27，签批人 `Franke`，结论“附条件通过：逐项接受保留与未满足项”）**；M5-EV-12 已满足；M5-EV-04/10 保持“未满足（已接受/waiver）”；M5-EV-05/11 保持“保留（已接受）”；**S6 可进入**（PoC 发布工件 + NOT_RUN 清单 + M6 清单）。**真机/板级/ST-\* 仍全部 NOT_RUN，不得作为量产发布依据**；本文件不代替人工签批。

## 5. 缺口 / 待决定项与 S6 进入条件

- **已决（M5 签批 2026-12-27）**: 原待决定项 1（M5 签批）、2（是否补 hw-reviewer，不补）、3（45 项不横向重跑）、5（路径偏差接受）均已办结；原 4（CR-W1-01…03 裁决）由签批接受为保留（阻塞项维持 NOT_RUN，量产前裁决）。
- **45 项 NOT_RUN 与解锁条件**（`plan.md` §5、`record.md` §5、`docs/release/not-run-register.md`）: ① 真机/样机 + 仪器（全部 ST-\*、soak/功耗/热/吞吐/枚举/充放电/关机实测）；② 硬件选型/datasheet（UNK-CAM-06/07/08、UNK-AUD-04/05/06/07、UNK-IMU-04/05/06、UNK-BAT-04/05/06/07）；③ 共享数值与占用表（UNK-SHR-05/06/07/08）+ dtc/DTB（INT-DTS-01/02）；④ CR-W1-01…03 裁决；⑤ 烧录/串口/adb 板级 bring-up 环境。
- **S6 进入条件（已满足）**: §4 签批栏已填且 M5 判定通过（附条件），本文件 §1 状态已随签批更新（EV-12 已满足）；**S6 发布门禁工件见 `docs/release/release-notes.md`、`docs/release/manifest.md`、`docs/release/not-run-register.md` 与 `docs/design/m6-checklist.md`**。
- **S6/M6 纪律**: 按 plan §7.2，真机烧录/回滚演练、ST-\* PASS 缺失仍不得发布量产；M6 通过**仅代表 PoC 流程验证发布门禁通过**，不代表可量产发布；真机缺项必须保持 NOT_RUN（登记于 `not-run-register.md`）。`m4-checklist.md` 不改（历史）。
- **同步已做（本轮，不另派）**: `docs/integration/matrix.md` v0.2（HFI 状态列/§11 汇总与 `record.md` 对齐）；`docs/integration/plan.md` v0.2（§10 偏差定稿、§7 候选状态刷新、INT-BAT-04 编号修正）；`docs/design/handoff.md` v0.12（§11 S5/M5 记录）；`docs/design/trace.md` v0.5（§11 HFI 映射）；`docs/design/shared-resources.md` v1.0、`design.md` v0.11、`decisions.md` v0.9（最小同步，SR/ADR 不变）。
