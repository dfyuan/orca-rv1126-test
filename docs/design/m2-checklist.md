# M2 出口物证清单与 DoD 映射（m2-checklist）· S2 设计（PoC）

- 版本: v0.5（2026-12-27，M2 已签批）；状态: **M2 通过**（签批人 `Franke`，日期 2026-12-27，结论“通过（接受所列保留项）”）——D-EV-01…D-EV-10 全部满足（10/10）；**S3 允许派发**（按 `handoff.md` v0.4）；保留项: ① `K:` 下 `drivers/net/wireless/rockchip_wlan/rkwifi/bcmdhd/` 内容未审阅（文档级）；② R-3 有保留——阈值/时序空表，S3 中不得写入无来源字面值
- owner: embedded-architect（#high）；验证方: hw-reviewer（#max，无未关闭 critical/major）+ 人工（plan §7.1 M2）
- 上游: `docs/multi-agent-firmware-plan.md` §2.4（S2 DoD）、§7.1（M2 门槛）、§2.2（高风险触发）、`docs/requirements-assessment.md` v0.5（§10.3 矩阵 S2 行）、`docs/design/*`
- 口径: NOT_RUN/BLOCKED 不得记为 PASS；本清单只登记“设计层物证是否成稿”，不代替 reviewer 结论与人工签批。

## 1. M2 出口物证（D-EV-01…D-EV-10）

| 物证 ID | 物证 | 对应 DoD（plan §2.4 S2 / §7） | 当前状态 | 位置 / 缺口 |
|---|---|---|---|---|
| D-EV-01 | 基线声明与 DTS 族裁定（RV1126 非 B；基线 commit/分支；不引 `rv1126b*`） | §2.4 S2 前置（事实依据）；§5.2 | 已成稿 | `design.md` §0/§1、ADR-01（decisions.md）；待 hw-reviewer 核对 |
| D-EV-02 | 7 模块设计章节齐备且覆盖 8 个方面（架构与数据/控制流、硬件接口、时序与预算、并发与缓冲、错误恢复、构建/烧录/配置、可观测与可测、安全与量产限制） | §2.4 S2 条 1 | 已成稿（7/7） | `design.md` §3–§9；覆盖核对见 §3 表；待复核 |
| D-EV-03 | REQ→设计→handoff→UT/验证→证据 追踪表（89 条 REQ 全覆盖；含 NOT_RUN/OUT 去向） | §2.4 S1/S2（追踪链）、§2.4 S1 条 2（验证路径） | 已成稿（89/89） | `trace.md`；S4 用例文件/日志待后续阶段 |
| D-EV-04 | shared-resources.md 完成（SR-01…SR-12 每项：唯一 writer/顺序/依据/状态；初始化顺序模型；运行时权威源；CR 规则） | §2.4 S2 条 2、§2.5 | 已成稿（12 项；依据缺项标 UNK） | `shared-resources.md`；UNK-SHR-05/06/07/08 待补来源 |
| D-EV-05 | unknowns.md：全部设计 UNK 有编号、验证方法、责任人、关闭条件；A-* 假设登记；无来源数值为 0 | §2.4 S2 条 3（未验证数值有 UNK 与验证方法） | 已成稿（UNK 34 条、A 9 条） | `unknowns.md` §1/§2；抽检无来源字面数值（复审时执行） |
| D-EV-06 | decisions.md：ADR-01…ADR-14（备选（含取舍理由）/影响；状态 13 条 accepted + ADR-12 decided） | §2.4 S2 条 3（评审留痕）；§2.4 S2 条 1 | 已成稿（14 条） | `decisions.md` v0.2；13 条 accepted（M2 2026-12-27 通过），ADR-12 decided（用户 2026-12-27） |
| D-EV-07 | handoff.md：工作包（WP-S3-* × 38）写范围/入口/交付物/验证方/出口证据/依赖；原 2 项待确认已关闭（① `src/common/**` 写范围；② `dts/rv1126-poc-*.dtsi` 落位与 CR 路径） | §2.4 S2 条 4 | **已满足**（v0.4: 2 项已确认——用户 2026-12-27 决议〔ADR-12 decided〕: ① `src/common/**` 写范围、② `dts/rv1126-poc-*.dtsi` 落位均进 PoC 写白名单；写者 `driver-engineer`、`build-engineer` 只读、变更走 CR 队列；minor-3 已补 WP-S3-WIF-06） | `decisions.md` ADR-12 decided；`shared-resources.md` §3.1；`handoff.md` v0.3（含 WP-S3-WIF-06: `dts/rv1126-poc-wif.dtsi`）；unknowns.md §3 缺口已关闭 |
| D-EV-08 | PoC 切片边界与不做清单（真机/量产/法规不混入；NOT_RUN 22 条、OUT 10 条显式） | §2.4 S2 条 1（范围）、§7.2（未测≠通过） | 已成稿 | `design.md` §2.2；沿用 assessment v0.5 §2.3 |
| D-EV-09 | hw-reviewer（#max）设计复核记录：R-1…R-8 逐条结论；高风险触发模块（CAM/AUD/IMU/LED/WIF/USB/BAT 及 DTS 合并）无未关闭 critical/major | §2.4 S2 条 3、§7.1 M2（hw-reviewer） | **已满足**（v0.4: 轮次 2 全量复核完成——R-1…R-8 逐条结论 7 PASS + R-3 有保留〔minor-2 已修〕；Critical 0 / Major 0 / Minor 3（Minor-1/2/3 已修）/ Nit 3（Nit-1/2/3 已修）；轮次 1 的 M-1、M-2 已闭环；结论“可提交人工签批（M2 可签）”）。第 1 轮仅为收紧 4 项范围（8/8 行号抽查命中），已被轮次 2 覆盖 | 记录 `docs/design/hw-review.md`（build-engineer 写，含“轮次 = 2”；本文件只引用，不修改）；风险点见 `design.md` §11 / `unknowns.md` §3 |
| D-EV-10 | M2 人工批准记录（签批人、日期、结论、接受默认/风险清单） | §2.4 S2 条 4（人工批准 M2）、§7.1 M2 | **已满足**（v0.5: 签批人 `Franke`，日期 2026-12-27，结论“通过（接受所列保留项）”；保留项见 §4） | 本文件 §4 签批栏（已填） |

## 2. S2 DoD 对照（plan §2.4）

| S2 DoD 条目 | 对应物证 | 现状 | 差距 / 关闭条件 |
|---|---|---|---|
| 每模块设计章节覆盖 8 个方面 | D-EV-02 | 满足（草稿 7/7） | hw-reviewer 复核 |
| shared-resources.md 完成（每资源唯一 writer、串行顺序、依据） | D-EV-04 | 满足（12 项；依据缺项标 UNK-SHR-*） | 依据补齐或维持 UNK + 评审接受 |
| 每个未验证数值有 UNK 编号与验证方法 | D-EV-05 | 满足（34 条） | 抽检 |
| 高风险触发项经 hw-reviewer 审查、无未关闭 critical/major | D-EV-09 | **满足**（轮次 2 全量: R-1…R-8 逐条结论，7 PASS + R-3 有保留〔minor-2 已修〕；C 0 / M 0） | — |
| handoff.md 每个工作包写明写入范围/验证方/出口证据 | D-EV-07 | **满足**（38 包；2 项已确认: ① `src/common/**` 写范围；② `dts/rv1126-poc-*.dtsi` 落位——ADR-12 decided，用户 2026-12-27；写者 driver-engineer、build-engineer 只读、走 CR 队列；WP-S3-WIF-06 已补） | — |
| 人工批准 M2 | D-EV-10 | **满足**（签批人 `Franke`，2026-12-27，结论“通过（接受所列保留项）”；M2 通过，S3 允许派发） | — |

## 3. 8 个方面覆盖核对（D-EV-02，7/7）

| 模块 | ①架构/数据流 | ②硬件接口 | ③时序/预算 | ④并发/缓冲 | ⑤错误恢复 | ⑥构建/烧录/配置 | ⑦可观测/可测 | ⑧安全/量产限制 | 对应节 |
|---|---|---|---|---|---|---|---|---|---|
| CAM | 有 | 有（节点/驱动/defconfig 引用） | 有（顺序模型+UNK） | 有 | 有（错误码/有限重试/回退） | 有 | 有 | 有 | design §3 |
| AUD | 有 | 有 | 有（容量配置化/UNK） | 有（SPSC/_Atomic） | 有 | 有 | 有 | 有 | design §4 |
| IMU | 有 | 有（自建节点草稿） | 有 | 有（有界队列/无阻塞 ISR） | 有（自检/解析） | 有 | 有 | 有 | design §5 |
| LED | 有 | 有 | 有（pattern 占位） | 有（单消费者/抢占栈） | 有（未知事件） | 有 | 有 | 有 | design §6 |
| WIF | 有 | 有（SDIO/bcmdhd 事实） | 有 | 有（事件循环） | 有（退避/超时/擦除失败） | 有（配置建议文档） | 有 | 有（凭据/无默认口令） | design §7 |
| USB | 有 | 有 | 有 | 有（异步上报） | 有（去抖/幂等） | 有 | 有 | 有（OUT 项声明） | design §8 |
| BAT | 有 | 有（charger 例/gauge 候选） | 有（空表不猜） | 有（单发布者） | 有（gauge 异常/超时继续） | 有 | 有 | 有（保护边界） | design §9 |

## 4. M2 签批栏（已填写）

- 签批人: `Franke`（用户本人）
- 日期: 2026-12-27
- 结论（批准 / 附条件批准 / 不批准）: 通过（接受所列保留项）
- 复核项: 已满足（D-EV-09: hw-reviewer 轮次 2 全量复核——R-1…R-8 逐条 7 PASS + R-3 有保留〔minor-2 已修〕，Critical 0 / Major 0；记录 `docs/design/hw-review.md` 轮次=2）
- 接受条件/风险（保留项）: ① `K:` 下 `drivers/net/wireless/rockchip_wlan/rkwifi/bcmdhd/` 内容未审阅（文档级，bcmdhd 仅配置建议）；② R-3 有保留——阈值/时序空表，S3 中不得写入无来源字面值（UNK-WIF-06/UNK-SYS-05 等配置类仅 UNKNOWN/注入，不得内嵌字面默认）

**生效表述（v0.5）**: 上栏已填，D-EV-01…10 全部满足（10/10），**M2 通过（2026-12-27，签批人 `Franke`）**；**S3 允许派发**（按 `handoff.md` v0.4 由 lead 派发）。S5 真机项维持 NOT_RUN（不因 M2 通过而改变）；两项保留项在 S3 执行中持续生效。

## 5. 遗留提醒

- 两项已确认（用户 2026-12-27 决议，ADR-12 decided，方案 1）: ① `src/common/**` 写范围；② `dts/rv1126-poc-*.dtsi` 落位——写者 `driver-engineer`，`build-engineer` 只读，变更走 CR 队列（`shared-resources.md` §3.1；`handoff.md` v0.3 同步）。
- 轮次 2 处理（2026-12-27）: Minor-1 → `design.md` 改 `rv1126-bat-ipc-v10.dts:68`、`bus-width = <4>`（evb-v10:1250）；Minor-2 → `unknowns.md` UNK-WIF-06/UNK-SYS-05 移出“纯配置类”豁免，统一“仅 UNKNOWN/注入、不得内嵌字面默认”（34/34 同口径）；Minor-3 → 新增 `WP-S3-WIF-06`（`dts/rv1126-poc-wif.dtsi`，WP 37→38，design §7 与 handoff 同步）；Nit-1 → decisions 约定行补 `decided`；Nit-2 → design §6/§11、unknowns R-2、shared-resources SR 表后补装配链 v13/v12 覆盖注；Nit-3 → D-EV-06 措辞改“备选（含取舍理由）/影响”。
- D-EV-09 已于轮次 2 全量复核后满足（R-1…R-8 逐条 7 PASS + R-3 有保留〔minor-2 已修〕，Critical 0 / Major 0）；第 1 轮“收紧 4 项”口径不再使用。
- `K:` 下 `drivers/net/wireless/rockchip_wlan/rkwifi/bcmdhd/` 内容未审阅；bcmdhd 仅文档级建议（M2 保留项，S3 持续生效）。
- M2 签批（2026-12-27）: 签批人 `Franke`，结论“通过（接受所列保留项）”；D-EV-01…D-EV-10 = 10/10 全部满足，**M2 通过，S3 允许派发**（保留项: bcmdhd 未审阅；R-3 有保留——阈值/时序空表，S3 不得写入无来源字面值）。本文档后续只做记录追加，不改已签批内容。
- 计数演进注（2026-12-27，S3 W1/W2 裁定及 W2 复核轮次 1 后，不改本表已签批行）: 设计侧现为 P 项 44（W2 复核追加 +2: P-IMU-06、P-SYS-02）、UNK 36（+UNK-AUD-08、UNK-IMU-09）、A 10（+A-BAT-02）、ADR 17（+ADR-15…17 proposed 待 M3）、32/38 WP 已实现（W1 11 + W2 21〔20 WP + WIF-05 文档〕）、FU-W2-01/02 done 且复核通过、FU-W2-03 进行中〔当时状态；已由下条演进注闭环〕、CR 6 条（W1 3 待裁决；W2-01/02 已复核通过可关闭；W2-03 实施中〔当时状态；已复核通过可关闭，见下条演进注〕）；本表 D-EV-01…10 状态不变（仍 10/10）。
- 演进注（2026-12-27，W2 复核轮次 2〔delta〕与 W3 收口后；不改本表已签批行）: **W2 出口 = 通过**（delta 轮次 2: C0/M0/m0/nit1，F-1/F-2/F-3〔IMU、SYS〕/F-4 闭环，FU-W2-03 done）；**W3 出口 = 通过**（轮次 1: C0/M0/minor3/nit1，CAM-01…05 5/5 PASS、DTS-01 PASS 有保留——dtc/DTB NOT_RUN、CR-W1-01…03 待裁决）；WP **38/38** 已实现（W3 6 包）；FU-W2-01/02/03 全部 done 且复核通过；CR 6 条（CR-W2-01/02/03 已复核通过可关闭；CR-W1-01…03 待裁决）；计数 P 44 / UNK 36 / A 10 / ADR 17（不变）；S4 未派、tests/host/** 不存在；M3 门见 `m3-checklist.md`（当时待签，后续见下条）。
- 演进注（2026-12-27，M3 签批后；不改本表已签批行）: **M3 签批通过**（签批人 `Franke`，日期 2026-12-27，结论“通过（接受所列保留项）”；`m3-checklist.md` v0.2 §4）；物证 M3-EV-01…12 全部成立（已满足 9 / 有保留满足 2 / 部分满足 1 以保留项接受）；**S4 可派发**（`tests/host/**`，尚未派发）；ADR-15…17 转 `accepted`（16 accepted + 1 decided）；计数 P 44 / UNK 36 / A 10 / ADR 17（不变）；本表 D-EV-01…10 状态不变（仍 10/10）。
- 演进注（2026-12-27，S4 完成与 M4 签批后；不改本表已签批行）: **S4 完成**（42/42 UT PASS、断言 2716、`tests/host` 13 文件、`docs/evidence/test/2026-12-27-s4/{run.log,notes.md}`，commit `e60cc06`）；**M4 签批通过**（`Franke`，2026-12-27，结论“通过，接受 §4 所列保留项”；`m4-checklist.md` v0.2 §4；EV-12 无独立复核记录保持未满足但被签批接受；`docs/test/cases`+`matrix.md` 缺失、证据路径 `docs/evidence/test/…` 偏差被接受）；**S5 可派发（PoC 口径：真机/板级 NOT_RUN）**；CR-W2-01/02/03 已复核通过（已关闭，`shared-resources.md` v0.9），CR-W1-01…03 待裁决；ADR 不变（16 accepted + 1 decided）；计数 P 44 / UNK 36 / A 10 / ADR 17 不变；本表 D-EV-01…10 状态不变（仍 10/10）。
- 若 hw-reviewer 指出 R-1…R-8 中任一条 critical → 回修设计并重跑本节；不跨 M2 带着 critical 开工。
