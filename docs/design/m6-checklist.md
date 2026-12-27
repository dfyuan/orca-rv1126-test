# M6 出口物证清单与发布门禁映射（m6-checklist）· S6 发布门禁（PoC）

- 版本: v0.2（2026-12-27，**M6 已签批：通过（PoC 限定，签批人 `Franke`，日期 2026-12-27）；M6-EV-12 已满足**；M6-EV-08 保持“未满足（已接受，NOT_RUN）”；M6-EV-02/04/05/07/09/11 保持“保留（已接受）”）；owner: embedded-architect（#high）；验证方: test-engineer（证据审计，**未单独派发**）+ hw-reviewer（安全/电源项，**未派发**）+ 人工签批人（`Franke`，**已签 2026-12-27**）；**M6 状态: 通过（PoC 限定）**（§4 签批栏已填）
- 上游: `docs/multi-agent-firmware-plan.md` §2.1（S6 行）、§2.4（S6/M6）、§7.1/§7.2（M6 门槛与发布门禁）、§8.2（发布清单模板）；`docs/requirements-assessment.md` §10.3/§10.4（C6、PoC 口径）；`docs/design/m5-checklist.md` v0.2（M5 附条件通过、S6 可进入）；`docs/release/{release-notes,manifest,not-run-register}.md`；`docs/integration/{plan,matrix,record}.md`
- 口径: 状态集仅 {PASS, FAIL, BLOCKED, NOT_RUN, N/A}；**NOT_RUN/BLOCKED 不得记为 PASS**；本清单只登记“PoC 发布门禁物证是否成立”，不代替人工签批。**M6 通过仅代表 PoC 流程验证发布门禁通过，不代表可量产发布；真机缺项必须保持 NOT_RUN（登记于 `docs/release/not-run-register.md`）。**

## 1. M6 出口物证（M6-EV-01…M6-EV-13，对应 plan §7.2 / C6）

| 物证 ID | 物证 | 对应 DoD / 门禁（plan §2.1 S6 / §7.2 / C6） | 当前状态 | 位置 / 缺口 |
|---|---|---|---|---|
| M6-EV-01 | 发布工件三件套: `docs/release/release-notes.md`、`docs/release/manifest.md`、`docs/release/not-run-register.md` | C6；§7.2 测试总结/已知问题/版本清单 | **已满足（PoC 工件；含强制“非量产”声明）** | 三件套已落盘（v0.1，2026-12-27）；release-notes 含“PoC 流程验证，非量产固件；未上板/未测项见 not-run 清单，不得对外发布/不得作产品指标”；manifest 含范围/commit 链/sha256/基线；S6 工件已提交 `952dfc9`（manifest 登记 `5963cae`，NR-30 结清）；不含 NOTES/manifest 之外的发布动作（不打 tag） |
| M6-EV-02 | NOT_RUN/OUT 登记与偏差接受记录 | §7.2 条 1（未测≠通过；未覆盖项列入偏差并由人工签署接受）；C6 | **保留（已接受；M6 签批 2026-12-27）** | `docs/release/not-run-register.md` v0.1: 45 项非 HFI 矩阵项 + NR-01…NR-30（dtc/DTB、真机/soak/功耗/热、镜像/OTA、法规 OUT、CR-W1-01…03、UNK-AUD-08/UNK-IMU-09、bcmdhd、docs/test 缺失、W3 无 delta、EV-02 无对象 hash、M3/M4/M5 保留项）+ 22 NOT_RUN REQ + 10 OUT REQ；偏差接受已由 M6 签批签署（§4） |
| M6-EV-03 | M1–M5 签批链完整 | §7.1 各阶段门；§7.2 发布前置 | **已满足**（M1–M5 均已签；M5 附条件） | `docs/requirements/m1-poc-signoff.md`（`Franke` / 2026-12-27 / 通过）；`m2-checklist.md`（已签）；`m3-checklist.md` v0.2（`Franke` / 通过）；`m4-checklist.md` v0.2（`Franke` / 通过，接受保留项）；`m5-checklist.md` v0.2（`Franke` / 附条件通过；EV-12 已满足，EV-04/10 未满足已接受）；`m4-checklist.md` 历史不改 |
| M6-EV-04 | 证据链完整性（build / UT / HFI / sha256 / 可追溯） | §7.2 可重复干净构建 + 测试总结；C3/C4/C5/C7 | **保留（已接受；host 链路完整；无固件镜像/交叉构建/DTB/对象产物 hash）** | 构建 `docs/evidence/build/2026-12-27-w{1,2,3}/`（44 对象两轮 exit 0/0 告警，含 `w3/compile-2.log`、`w3/gen-compile.log`）；UT `docs/evidence/test/2026-12-27-s4/run.log`（42/42，2716 断言）；HFI `docs/evidence/test/2026-12-27-s5/**`（8/8，129 checks，11 文件）；`manifest.md` §4 记关键日志/源码聚合 sha256；缺口: 对象产物 hash 未归档（NR-21）、无固件镜像/DTB（NR-01/02）、仅终轮 log（NR-27）、S4 无 driver-engineer 独立复核（NR-23）/S5 无 hw-reviewer 集成复核（NR-22） |
| M6-EV-05 | 无来源字面值核查 | plan §5.1；C7（全链无编造硬件数值）；M3 DoD 条 2 延续 | **保留（已接受；自检 + 已归档 reviewer 记录；无自动 grep/无独立复核覆盖全部 S4/S5）** | `hw-review-w2.md` §3 R-3（W2 无无来源字面阈值/时序/退避/超时/采样率）；`hw-review-w3.md`（DTS-01 去注释后硬件字面值 0 命中；R-2/R-3 通过）；`m5-checklist.md` §1 补充核查（`fault_inj_main.c` L27–32 声明测试向量非产品值；S5 未改 `src/**`）；`tests/host` 源码头声明值为合成/符号化 UNK；缺口: 无归档自动 grep 记录；无 hw-reviewer 对 S4/S5 测试数值的独立核查（NR-22/23） |
| M6-EV-06 | commit 记录链与 SDK 基线引用 | §7.2 条 2（SDK 版本与 commit、工具链记录） | **已满足（记录完整；S6 工件已提交）** | `manifest.md` §1: `738e8ff` → `ff27495` → `dbdabba` → `1336a87` → `48991a9` → … → `c666c8d` → `4b36f02` → `952dfc9`（S6 工件）→ `5963cae`（manifest 登记，HEAD；NR-30 结清）；基线 `docs/requirements/sdk-baseline-manifest.md` v0.1（K=`77168c8d5…` develop-6.1；O=`978fc46d9…` main；`ref/sdk/rv1126/*` 不入库）；工具链 WSL Ubuntu 24.04.5 / gcc 13.3.0；缺口: SDK 整包未取得（NR-02）；v0.2 签批同步待 lead 安排提交 |
| M6-EV-07 | CR 状态登记 | §7.2 条 4（无未关闭 critical/major）；SR/DTS | **保留（已接受；CR-W1-01…03 待裁决；CR-W2-01…03 已关闭）** | `shared-resources.md` v1.0 §3.2/§3.3；CR-W1 阻塞 INT-LED-03、INT-CAM-05、INT-IMU-04、INT-BAT-04、INT-WIF-05、INT-USB-04、INT-DTS-01/02（NOT_RUN，M5 接受）；CR-W2-01/02/03 已复核通过（已关闭）；缺口: CR-W1 裁决待办（NR-12…14），量产前须裁决 |
| M6-EV-08 | 真机烧录与回滚演练（人工；记录执行人/日志/结果；回滚后抽测 PASS） | §7.2 条 3；§2.1 S6（回滚后复测/抽测 PASS） | **未满足（已接受；NOT_RUN；M6 签批 waiver 2026-12-27；不改写为已满足）** | 无镜像（NR-02）、无真机（NR-03）、无烧录/回滚执行（NR-04）；不得记为 PASS；真机/板级/ST-* 全部 NOT_RUN（NR-06/07/10）；M6 签批接受（§4 第 1 项，PoC 限定） |
| M6-EV-09 | 可重复干净构建（SDK/commit/工具链/配置副本/各模块版本/产物 hash 归档） | §7.2 条 2；§2.1 S6（manifest 各模块条目） | **保留（已接受；PoC host 切片可复现；无固件镜像/交叉编译/DTB/对象 hash）** | `manifest.md` §2/§4/§5: 工具链/命令/源码聚合 sha256（8 模块 + 总）；44 对象两轮 `-Werror`/`-Wconversion` exit 0；`tests/host` 入口与 per-file sha256（`s5/notes.md`）；缺口: 无目标构建、无镜像、无 DTB（NR-01/02）、对象 hash 缺（NR-21）、配置副本（defconfig 未改） |
| M6-EV-10 | 无未关闭 critical/major 缺陷或有书面风险接受 | §7.2 条 4 | **已满足（host 范围；真机缺陷未知已登记）** | host: DEF 0（`record.md` §7）；W2 复核轮次 2 delta C0/M0（`hw-review-w2.md`）；W3 轮次 1 C0/M0（`hw-review-w3.md`）；M2 复核 C0/M0（`hw-review.md`）；无新 critical/major；真机缺陷未知（NR-06/10，登记不声称通过）；M5 附条件通过（EV-04 waiver）已签 |
| M6-EV-11 | 安全默认（无默认生产口令 / 调试接口 / 凭据不在镜像与仓库 / 出厂态无残留） | §7.2 条 5；§2.1 S6（WIF 出厂配网清理、USB 残留、BAT 状态） | **保留（已接受；host 静态范围满足；调试接口/出厂态/镜像检查 NOT_RUN）** | host: 无默认口令/无明文凭据（`hw-review-w2.md` WIF-02：无格式化/日志路径、无内置密钥/默认口令；UT-WIF-03 会话时限/畸形拒绝/无默认口令 PASS）；缺口: 无镜像/无真机 → 凭据不落镜像、调试接口关闭、出厂态无配网/测试残留检查 NOT_RUN（NR-08） |
| M6-EV-12 | 人工 M6 签批（签批人/日期/结论 + 接受保留/未满足项） | §7.1 M6（人工签批）；§7.2 条 1/6 | **已满足（2026-12-27 签批：`Franke`，结论“通过（仅代表 PoC 流程验证发布门禁通过，不代表可量产发布）”）** | 本文件 §4 签批栏（已填：签批人 `Franke` / 2026-12-27 / 通过（PoC 限定）；§4 保留与未满足项 1–8 逐项接受） |
| M6-EV-13 | S6 发布门禁逐条对照（本文件 §2） | §7.2 六条 | **已满足（本文件 §2）** | 下表 §2 逐条映射；缺口项并入 EV-02/04/07/08/09/11 |

## 2. 发布门禁逐条对照（plan §7.2，六条）

| # | §7.2 发布门禁条目 | 对应物证 | 现状 | 差距 / 关闭条件 |
|---|---|---|---|---|
| 1 | 未测不等于通过: 矩阵只接受 PASS/FAIL/BLOCKED/NOT_RUN/N/A；NOT_RUN/BLOCKED 不写 PASS；未覆盖项列入偏差并由人工签署接受 | M6-EV-01/02 | **保留（已接受）** | 状态集合规（`matrix.md` v0.2: 非 HFI 45 NOT_RUN + HFI 8 主机侧已执行；无 true 真机 PASS）；NOT_RUN/OUT 全登记（`not-run-register.md`）；**偏差已由 M6 签批接受（2026-12-27，§4）**；真机项保持 NOT_RUN |
| 2 | 可重复干净构建: 记录 SDK 版本与 commit、工具链、配置副本、各模块固件/参数集版本、产物 hash，归档至 `docs/evidence/build/` | M6-EV-04/06/09 | **保留（已接受）** | host 切片: 44 对象两轮 exit 0 / 0 告警（`w3/compile-2.log`）+ 源码 sha256（`manifest.md` §4）+ 工具链/命令；缺口: 无交叉/内核/镜像构建与 DTB、无对象hash/镜像 hash（NR-01/02/21）；以“源码 sha256 + 可复现命令”替代（M3 保留项已接受） |
| 3 | 真机烧录与回滚演练: 人工完成，记录执行人、日志路径、结果；回滚后各模块抽测 PASS | M6-EV-08 | **未满足（已接受；NOT_RUN）** | 无镜像/无真机/无人工执行（NR-04）；**不得记为 PASS**；已由 M6 签批书面接受该缺项（PoC waiver，2026-12-27，§4 第 1 项）；须在量产前执行 |
| 4 | 无未关闭 critical/major 缺陷；或有人书面接受剩余风险 | M6-EV-07/10 | **已满足（host 范围；CR-W1 见下）** | host: DEF 0、无未关闭 critical/major；真机缺陷未知已登记；CR-W1-01…03 待裁决已由 M5 签批接受为阻塞 NOT_RUN（非缺陷，登记 CR）；M5 附条件通过已签 |
| 5 | 安全默认: 无默认生产口令、调试接口关闭或有明确接受记录、凭据不在镜像与仓库、出厂态无配网残留与测试数据残留 | M6-EV-11 | **保留（已接受）** | host 静态范围满足（无默认口令/无明文凭据；WIF 凭据模块规则 + UT-WIF-03）；镜像/调试接口/出厂态检查 NOT_RUN（NR-08），已由 M6 签批接受；须量产前补 |
| 6 | 测试总结、已知问题、偏差接受记录、版本清单随发布归档；之后才允许打 tag 与发布 | M6-EV-01/02/06 | **保留（已接受）** | 工件齐备: `release-notes.md`（测试总结/已知限制）、`manifest.md`（版本清单/commit 链/sha256）、`not-run-register.md`（偏差/未测登记）；偏差接受已由 M6 签批签署（2026-12-27）；S6 文档已提交 `952dfc9` + manifest 登记 `5963cae`（NR-30 结清）；**本 PoC 不打 tag、不发布** |

## 3. 计数与状态快照（2026-12-27，以仓库文件为准）

- **M6 13 项: 已满足 6（01/03/06/10/12/13）/ 保留（已接受）6（02/04/05/07/09/11）/ 未满足（已接受，NOT_RUN）1（08）**。
- 发布工件: `docs/release/release-notes.md`、`docs/release/manifest.md`、`docs/release/not-run-register.md`（3 件套）+ 本文件 `docs/design/m6-checklist.md`。
- 继承计数（以现文件为准）: WP 38/38；UT 42/42 PASS（2716 断言）；HFI 8/8 模块 PASS（129 checks）；矩阵 53 项 = 45 NOT_RUN + 8 主机侧已执行（状态集内 PASS 0/FAIL 0/BLOCKED 0/N/A 0）；REQ 89（22 NOT_RUN + 10 OUT + 1 FACT + 56 A/A*）；P 44、UNK 36、A 10、ADR 17（16 accepted + 1 decided）、CR 6（CR-W1-01…03 待裁决 / CR-W2-01…03 已关闭）；NOT_RUN 登记 = 45 矩阵项 + NR-01…NR-30。
- 签批链: M1-PoC 已签（`Franke`，2026-12-27）→ M2 已签（`Franke`）→ M3 v0.2 已签（`Franke`，通过）→ M4 v0.2 已签（`Franke`，通过）→ M5 v0.2 已签（`Franke`，附条件通过）→ **M6 v0.2 已签（`Franke`，2026-12-27，通过（PoC 限定））**。
- git: HEAD = `5963cae`（`docs(release): manifest 登记 S6 文档提交`）；S6 工件提交 `952dfc9`（NR-30 结清）；本文件 v0.2 签批同步与 `release-notes.md` / `manifest.md` / `handoff.md` 签批同步**未提交**（待 lead 安排提交）。

## 4. M6 签批栏（已填写）

- 签批人: `Franke`
- 日期: 2026-12-27
- 结论（通过 / 附条件通过 / 不通过）: **通过（仅代表 PoC 流程验证发布门禁通过，不代表可量产发布）**
- 是否接受保留项/未满足项（逐项勾选: 接受 / 不接受 / 补件）: **1–8 全部接受（无补件；PoC 限定）**
  1. **接受（waiver）**——**未满足**——真机烧录与回滚演练 NOT_RUN（M6-EV-08；§7.2 条 3）；真机/板级/soak/稳定性/性能/功耗/热/吞吐实测 NOT_RUN（M5-EV-04 waiver 延续）
  2. **接受**——**保留**——无固件镜像/交叉构建/DTB/对象产物 hash（PoC host 切片；源码 sha256 替代；M6-EV-04/09）
  3. **接受**——**保留**——无 hw-reviewer 集成复核（M5-EV-10 未满足已接受）、无 driver-engineer S4 独立复核（M4-EV-12 未满足已接受）；test-engineer 审计 / hw-reviewer 安全电源审阅未单独派发
  4. **接受**——**保留**——CR-W1-01…03 待裁决；UNK 36 条开放（含 UNK-AUD-08、UNK-IMU-09）；`rkwifi/bcmdhd/` 未审阅（M6-EV-07）
  5. **接受**——**保留**——`docs/test/cases/*` 与 `docs/test/matrix.md` 缺失；路径/证据偏差（`docs/integration/*`、`docs/evidence/test/*`）；45 项非 HFI 未横向重跑
  6. **接受**——**保留**——安全默认仅 host 静态范围；调试接口/配置/出厂态/镜像检查 NOT_RUN（M6-EV-11）
  7. **接受**——**保留**——无来源字面值核查为自检 + 已归档 reviewer 记录，无自动 grep/独立复核全覆盖（M6-EV-05）
  8. **接受**——**保留**——本轮 M5 同步与 S6 工件未提交 git（NR-30，待 lead 提交）；本 PoC 不打 tag、不发布（注: 签批时仓库已见 S6 文档提交 `952dfc9` + manifest 登记 `5963cae`，本项按签批口径保留，v0.2 签批同步本身仍未提交）

**生效表述（v0.2）**: 上栏已填，**M6 通过（2026-12-27，签批人 `Franke`，结论“通过（仅代表 PoC 流程验证发布门禁通过，不代表可量产发布）”）**；**M6-EV-12 已满足**；**M6-EV-08 保持“未满足（已接受，NOT_RUN）”——不改写为已满足**；**M6-EV-02/04/05/07/09/11 保持“保留（已接受）”**。**M6 通过仅代表 PoC 流程验证发布门禁通过，不代表可量产发布；真机缺项必须保持 NOT_RUN；release-notes.md 的“非量产固件/不得对外发布”声明持续生效；不得打 tag、不得对外发布。** 本文件不代替人工签批（上栏即人工签批记录）。

## 5. 缺口 / 待决定项与 M6 签批条件

- **待用户决定**:
  1. **M6 签批**（§4 签批人/日期/结论 + 接受 §4 保留/未满足项 1–8）——**已办结（2026-12-27：`Franke`，通过（PoC 限定），1–8 全部接受）**。
  2. **是否安排本轮文档提交**（`docs/design/**`、`docs/integration/**`、`docs/release/**` 显式文件）——S6 工件已提交 `952dfc9`（manifest 登记 `5963cae`，NR-30 结清）；**本文件 v0.2 签批同步与 `release-notes.md` v0.2 / `manifest.md` v0.2 / `handoff.md` v0.13 待 lead 安排提交**。
  3. **S6 后续（PoC 范围外）**: 真机/仪器/选型/CR-W1 裁决/镜像与回滚演练——量产阶段重启（见 `not-run-register.md`）。
- **M6 签批条件表述（已满足）**: §4 签批栏已填（签批人 `Franke` / 日期 2026-12-27 / 结论 + 逐项接受）+ §1 状态已随之更新（EV-12 已满足；EV-08 保持未满足（已接受）；保留项保持保留（已接受））；**仍不得宣称量产发布批准、不得打 tag、不得对外发布**。
- **PoC C6 判定**: `release-notes` + `manifest` + `not-run-register` 齐备，NOT_RUN 项与未关闭风险逐条列出、无“已通过”冒名 → **C6 满足（PoC 工件口径；M6 已于 2026-12-27 签批（PoC 限定））**。
- **未改**: `docs/design/m4-checklist.md`（历史）、`docs/evidence/**`、`src/**`、`tests/**`、`hw-review*.md` 均未改；`docs/design/m5-checklist.md` 保持 v0.2（已签）；本文件更新至 v0.2（已签，PoC 限定）。
