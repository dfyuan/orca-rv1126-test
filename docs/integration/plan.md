# S5 系统集成计划（PoC 口径）· docs/integration/plan

- 版本: v0.1（2026-12-27，**S5 骨架；未执行**）；owner: embedded-architect（#high）
- 执行方: test-engineer（`record.md`、脚本/证据/日志，估 1–2 人日）；driver-engineer（缺陷修复）；hw-reviewer（#max，集成风险复核，若派发）；人工（真机/测量，**未就绪 → NOT_RUN**）
- 上游: `docs/multi-agent-firmware-plan.md` §2.1（S5 行）、§2.4（M5 DoD）、§2.5（共享资源与波次）、§7.1/§7.2；`docs/requirements-assessment.md` §10.3/§10.4（C5、矩阵状态纪律）；`docs/design/m4-checklist.md` v0.2（M4 通过、S5 可派发）；`docs/design/shared-resources.md` v0.9（SR/CR）；`docs/design/trace.md` v0.4；`docs/design/handoff.md` v0.11 §10
- 口径: **真实集成/上板/真机实测 = NOT_RUN**；未测 ≠ 通过；本文件与 `matrix.md` 不声称任何执行结果；所有状态格仅允许 {PASS, FAIL, BLOCKED, NOT_RUN, N/A}。
- 与 plan §8.1 的偏差（待确认）: plan 约定 S5 产出在 `docs/test/matrix.md` + `docs/evidence/system/<date>-<rev>/` + 缺陷单；本 PoC 将 S5 规划/矩阵/记录置于 `docs/integration/{plan,matrix,record}.md`，证据拟落 `docs/evidence/test/<date>-s5/`（沿 M4 已接受的 `docs/evidence/test/…` 命名先例）。该偏差需用户/lead 确认，或在 M5 作为保留项接受。

## 1. S5 目标与范围（PoC 口径）

- plan §2.1 S5 目标: 真机集成、回归、稳定性、功耗、故障恢复；owner = embedded-architect（计划）+ driver-engineer（修复），验证方 = hw-reviewer（集成风险）+ 人工实测确认。
- PoC 实际可得:
  - **NOT_RUN（缺真机/仪器/硬件资料/CR 裁决）**: 真机集成、板级 bring-up、板上回环/触发、UVC/MSC 枚举、配网/吞吐/共存、soak/稳定性、功耗/热/电流、低电关机实测、OTA/镜像（OUT/NOT_RUN）、ST-\* 全部真机用例（trace.md §10 的 22 条 NOT_RUN REQ）。
  - **可执行候选（无硬件即可，未派发/未执行）**: 主机侧跨模块集成与故障注入记录（C5 要求每模块 ≥1 条）；主机侧契约/关机顺序/事件总线的横向验证。
- 不在 S5: S6 发布工件（`docs/release/<ver>/manifest.md`、`notes.md`）、量产门禁、真机烧录（人工，NOT_RUN）。

## 2. 产出物清单（文件 / 内容 / 谁写 / 估算 / 本单状态）

| 产出 | 路径 | 内容 | 写者 | 估计行数 | 本单状态 |
|---|---|---|---|---|---|
| 集成计划 | `docs/integration/plan.md` | 本文件: 范围、波次、共享资源检查、条件、M5 候选物证 | embedded-architect | ~120 | **本单已建 v0.1** |
| 集成矩阵 | `docs/integration/matrix.md` | 模块×接口/契约/依赖矩阵，53 项全 NOT_RUN + 关联 REQ/ADR/SR/CR + 解锁条件 | embedded-architect（状态列由 test-engineer 在 S5 执行时更新） | ~110 | **本单已建 v0.1** |
| 执行记录 | `docs/integration/record.md` | 每项执行记录: 用例 ID / 执行人 / 时间 / 命令或人工步骤 / 日志路径 / 结论 / 关联缺陷 | test-engineer | 60–120（随条目增长） | **未建**（无执行 → 不预填结果；S5 派发后首次建） |
| 主机故障注入证据 | `docs/evidence/test/<date>-s5/fault_inj_<mod>.log` + `notes.md` | 每模块 ≥1 条主机故障注入日志（8 模块: CAM/AUD/IMU/LED/WIF/USB/BAT/SYS） | test-engineer | 8 份日志 + notes | **未建**（NOT_RUN） |
| 缺陷单/修复记录 | `docs/integration/record.md` 内 `DEF-nn` 段（或 lead 约定路径） | FAIL 项缺陷描述、修复、复测 | driver-engineer | 按需 | 无（无 FAIL 记录） |
| 真机/实测记录 | `docs/evidence/system/<date>-<rev>/`（或 `docs/evidence/test/<date>-s5/`，待确认） | 人工回传日志/测量/截图 | 人工 + test-engineer 归档 | 按需 | **NOT_RUN**（无真机/仪器） |
| 集成风险复核记录（若派发） | `docs/design/hw-review-integration.md`（或续记现有 hw-review） | hw-reviewer 对 SR-08 权威源、跨模块并发/共享资源的复审 | hw-reviewer 报告 → build-engineer/lead 落盘 | 按需 | 无（S4 复核亦无记录，已被 M4 接受） |
| M5 门清单 | `docs/design/m5-checklist.md` | M5 出口物证与 DoD 对照 + 签批栏 | embedded-architect | ~70 | S5 执行后创建（本文件 §7 给候选清单） |

## 3. 集成波次（PoC 口径；对齐 shared-resources §5 与 plan §2.5 规则 4）

| 波次 | 模块 | 主机侧可执行项（当前均未执行 = NOT_RUN） | 真机/板级项（NOT_RUN + 缺失条件） |
|---|---|---|---|
| W1 | LED + SYS（公共） | 事件总线单写者/优先级/抢占（UT-LED-02/05 已 PASS）；`evt_log`/时基横向一致（UT-SYS-01/04 PASS） | LED 硬件输出与 PWM/GPIO 归属（缺硬件 + CR-W1-01） |
| W2 | BAT + USB | `power_evt` 单向契约（ADR-15/P-USB-04，CR-W2-01 已关闭）；低电两级与关机顺序（UT-BAT-04/05 PASS）；插拔去抖幂等（UT-USB-01/02 PASS） | 充电/电量计/枚举/供电切换（缺真机 + UNK-USB-04/05/06、UNK-BAT-04/05/06） |
| W3 | IMU + AUD | seqlock 并发/单调时基（UT-IMU-03/04/05/06、UT-AUD-05 PASS）；环形缓冲（UT-AUD-02 PASS） | 板上触发/回环/录放与相机同步（缺真机 + UNK-IMU-04/05、UNK-AUD-04/06/07） |
| W4 | CAM + 共享顺序校验 | profile 生成→加载→顺序校验→执行器链（UT-CAM-01…07 PASS）；温度 hook（UT-CAM-06 PASS） | sensor 上电/首帧/长时录像（缺真机 + UNK-CAM-06/07/08、UNK-SHR-05） |
| W5 | WIF（+ CAM↔WIF 预算占位） | 连接/退避/凭据/配网/追溯（UT-WIF-01…05 PASS）；derate hook（UT-WIF-05 PASS） | 配网/吞吐/共存/省电（缺真机 + CR-W1-03、UNK-WIF-05/06/07/08、SR-12） |
| W6 | 全系统 | 跨模块横向集成 + 每模块 ≥1 条主机故障注入记录（C5；未执行） | soak/稳定性/功耗/热/故障注入实测（缺真机 + 仪器） |

## 4. 跨模块共享资源检查（引用，不改 SR/DTS）

- **SR-01…SR-12**（`shared-resources.md` v0.9 §1）: 全部 `proposed`，无硬件数值；轨/时钟/引脚/复位/启动链数值 = UNK-SHR-05/06/07/08。
- **DTS 草稿**: 6 份 `dts/rv1126-poc-{led,cam,imu,wif,usb,bat}.dtsi`（323 行）仅文本，**dtc/DTB NOT_RUN**；未合入基线树。
- **CR 状态**（`shared-resources.md` v0.9 §3.2/§3.3）:
  - CR-W1-01（PWM 通道归属: pwm0/pwm2/pwm3；LED 形态 gpio vs pwm）——**待裁决** → 阻塞 INT-LED-03 与 SR-03 占用表。
  - CR-W1-02（`i2c1` 多 sensor + IMU/电量计总线归属）——**待裁决** → 阻塞 CAM/IMU/BAT 总线集成（INT-CAM-05、INT-IMU-04、INT-BAT-05）。
  - CR-W1-03（SDIO pinmux + USB `vup-gpios`）——**待裁决** → 阻塞 INT-WIF-05、INT-USB-03。
  - CR-W2-01/02/03（power_evt 公共头、`COMMON_ERR_IO`、`mono_clock` ISR 安全）——**已复核通过（已关闭）**（S4 UT 已覆盖 UT-USB-02/UT-WIF-* /UT-SYS-*）。
- **共享初始化顺序**: 模型 A-SHR-01（`shared-resources.md` §2）+ `sys_init_order[]` 占位（`src/common/sys_init_order.c`，字段 UNKNOWN）；数值 UNK-SHR-05 未闭 → 真机初始化项 NOT_RUN。
- **运行时权威**: SR-08 USB 上报→BAT 决策（ADR-15）、SR-09/SR-11 低电关机顺序（REQ-BAT-05，UT-BAT-05 PASS）、SR-10 温度汇总→CAM/WIF/LED hook（host 各 hook UT PASS）、SR-11 LED 唯一写者（UT-LED-05 PASS）、SR-12 CAM↔WIF 预算（仅接口占位，**NOT_RUN**）。
- **检查结论（2026-12-27，本轮未执行任何集成动作）**: 未新增冲突；真实占用表冲突检查需 UNK-SHR-07 关闭（引脚占用全表）后才有输入；SR-03 占用表维持 UNK-SHR-07。

## 5. 真实集成/上板 = NOT_RUN 的缺失条件与解锁路径

| 缺失条件 | 影响项 | 解锁条件 | 责任方 |
|---|---|---|---|
| 真机/样机 + 测量仪器（Q-34 已删，PoC 无） | 全部 ST-\* 真机项、22 条 NOT_RUN REQ、soak/功耗/热/吞吐/枚举/充放电/关机实测 | 提供可用真机与仪器（电流表/示波器/温箱/射频环境） | 人工/用户 |
| 硬件选型与 datasheet（UNK-CAM-06/07/08、UNK-AUD-04/05/06/07、UNK-IMU-04/05/06、UNK-BAT-04/05/06/07） | CAM/AUD/IMU/BAT profile 与阈值/时序表、manual steps | 选定器件 + datasheet 来源页登记（facts） | datasheet-researcher/用户 |
| 共享资源数值与占用表（UNK-SHR-05/06/07/08） | 共享初始化、时钟、电源、pinmux、DTS 集成 | 原理图/PMIC/TRM 来源页 + 占用表完成 | schematic-analyst/共享 writer |
| CR-W1-01/02/03 裁决 | PWM/总线/pinmux 归属 | architect 审依据 → 共享 writer 串行合入并记基线 hash | architect + 共享 writer |
| 真机环境（烧录/串口/adb） | bring-up 与日志回传 | 人工执行烧录与回传（`docs/evidence/bringup/<date>-<id>/`） | 人工 |
| 主机侧 C5 项未派发 | 每模块主机故障注入记录 | lead 派发 test-engineer 执行（无硬件即可） | lead/用户决定 |

## 6. 证据与状态口径

- 状态集仅 {PASS, FAIL, BLOCKED, NOT_RUN, N/A}；NOT_RUN/BLOCKED 不得写 PASS；真机 PASS 仅人工回传并归档后可记；主机项由 test-engineer 执行并归档日志后可记 PASS/FAIL。
- 证据路径拟用 `docs/evidence/test/<date>-s5/`（沿 M4 先例）；plan §8.1 为 `docs/evidence/system/<date>-<rev>/`——偏差待确认（见 §9 第 3 项）。
- 不虚报: 本文件与 `matrix.md` 中不存在任何 S5 PASS/FAIL 判定；`matrix.md` 所有 53 项均 NOT_RUN。

## 7. S5 出口（M5）候选物证清单（供后续 `m5-checklist.md`；当前状态如实标注）

| 候选物证 | 内容 | 对应 DoD/判据 | 当前状态（2026-12-27） |
|---|---|---|---|
| M5-EV-01 | 集成计划 `docs/integration/plan.md` + 矩阵 `docs/integration/matrix.md` 存在；所有格 ∈ {PASS, FAIL, BLOCKED, NOT_RUN, N/A} | §2.4 M5 条 1；C5 | 形式满足（v0.1 骨架存在、全项 NOT_RUN）；内容待 S5 执行 |
| M5-EV-02 | 执行记录 `docs/integration/record.md`（每项: 用例/执行人/时间/步骤/证据/结论/缺陷） | §2.4 M5 | 未建（无执行） |
| M5-EV-03 | 每模块 ≥1 条主机故障注入记录（8 模块） | C5；“每模块 1 条” PoC 判据 | NOT_RUN（未派发/未执行） |
| M5-EV-04 | 真机/板级/soak/稳定性/功耗/热/吞吐实测数据（ST-\*） | §2.4 M5 条 2；plan §2.1 S5 | NOT_RUN（缺真机/仪器/硬件资料） |
| M5-EV-05 | 故障注入与恢复结果（掉线/断电重启/低电/过温/存储异常） | §2.4 M5 条 3 | NOT_RUN（真机部分缺硬件；host 部分未执行） |
| M5-EV-06 | 缺陷单/修复记录（`DEF-nn`）或“0 缺陷”声明 | §2.4 M5 条 2 | 无（无执行） |
| M5-EV-07 | CR 状态引用: CR-W1-01…03（待裁决）/ CR-W2-01…03（已关闭） | SR/DTS 集成 | 已登记（`shared-resources.md` v0.9 §3.2/§3.3） |
| M5-EV-08 | 共享资源检查: DTS 草稿 6 份 dtc/DTB NOT_RUN；SR-03 占用表 UNK-SHR-07；`sys_init_order[]` 占位 | SR-01…12；共享初始化顺序 | 已登记（本文件 §4） |
| M5-EV-09 | M5 DoD 对照表（plan §2.4 S5 三条） | §2.4 | 待 `m5-checklist.md` 写 |
| M5-EV-10 | hw-reviewer 集成风险复核记录（若派发；SR-08 权威源、跨模块并发/共享资源） | §2.1 S5 验证方；§7.1 M5 | 无（未派发；S4 复核亦无记录，已被 M4 接受） |
| M5-EV-11 | NOT_RUN/OUT 登记（22 NOT_RUN + 10 OUT）与偏差接受记录（`docs/integration/*` 路径、`docs/test/*` 缺失、host C5 未执行等） | §7.1/§7.2 纪律 | 登记于 `matrix.md`；偏差接受待 M5 签批 |
| M5-EV-12 | 人工 M5 签批（签批人/日期/结论 + 接受保留项） | §7.1 M5 | 待签 |

## 8. 谁写 / 估算 / 分派建议

- 本单（embedded-architect）: `plan.md` + `matrix.md` 骨架（v0.1，约 230 行合计）。
- S5 派发后: `test-engineer`（#low）执行主机侧集成/故障注入（8 模块日志）+ 建 `record.md` + 证据 `notes.md`，估 1–2 人日（assessment §9.2 S5 3–6 人日，PoC 仅主机子集取下限）；`driver-engineer`（#high）修缺陷；`embedded-architect` 写 `m5-checklist.md`（~70 行）；`hw-reviewer`（#max）集成风险复核若用户要求（1 份记录）；真机/实测由人工执行（当前不可行）。
- 依赖顺序: 主机项可先做（不依赖硬件/CR）；真机项须待 §5 缺失条件解除。

## 9. 待用户决定（S5 前置）

1. 目录偏差: S5 产出落在 `docs/integration/*` + `docs/evidence/test/<date>-s5/`（接受偏差），还是由 test-engineer 在 `docs/test/matrix.md` 镜像（plan §8.1 原路径）。
2. 是否派发并执行主机侧集成/故障注入（C5 的“每模块 ≥1 条主机故障注入记录”），还是 S5 以“全项 NOT_RUN + 人工接受偏离”收口（C5 未满足需签接受）。
3. CR-W1-01…03 裁决（PWM / i2c1 多 sensor 及 IMU、电量计总线 / SDIO pinmux + USB `vup-gpios`），以及 CR-W2-01…03 已在 `shared-resources.md` v0.9 标“已关闭”。
4. 是否派 `hw-reviewer` 做集成风险复核（S4 无复核已被接受；S5 拟含 SR-08 权威源与跨模块并发/共享资源复审）。
