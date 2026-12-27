# WiFi 相机产品固件 · 需求评估与需求拆解（S1）

- 版本: **v0.5（M1-PoC 已签批通过）**；v0.4 为第二批按默认回填，v0.3 为用户拍板回填，v0.2 为 PoC 范围修订，v0.1 为量产口径初稿
- 日期: 2026-12-27
- owner: `embedded-architect`（#high）
- 阶段: S1 需求（出口为 M1-PoC 需求冻结；本文不含 S2 设计内容）
- 上游依据: `docs/multi-agent-firmware-plan.md` v0.1（§0 阶段矩阵、§2.2 模块定义、§2.4 阶段门 DoD、§2.5 共享资源、§5 证据纪律、§7.2 发布门禁、§9 未知项清单）；用户 2026-12-27 PoC 路线确认与第一批 P0 问答答复（`docs/requirements/p0-batch1-questionnaire.md`）；用户 2026-12-27 三项拍板（仓库/git 基线、PoC 终点、参考基线，见 §v0.3 变更块）；用户 2026-12-27 第二批答复（Q-45、Q-03 残项按默认；`docs/requirements/p0-batch2-questionnaire.md` v0.2）；用户 2026-12-27 M1-PoC 签批（签批人 `Franke`，结论通过；`docs/requirements/m1-poc-signoff.md`）
- 写入范围声明: 本次修订本文档（v0.4→v0.5 增量）与 `docs/requirements/m1-poc-signoff.md`（填 §6 签批栏并刷新状态行）；未修改 `docs/multi-agent-firmware-plan.md`、`docs/requirements/p0-batch1-questionnaire.md`、`docs/requirements/sdk-baseline-manifest.md`（由 `build-engineer` 写入）；未开启 S2 设计；未执行 git 提交
- 编号沿用: 阶段 S1–S6、阶段门 M1–M6、标签 FACT/A/P/UNK/Q/B、Q-01…Q-36 原文编号、REQ/UNK/B/EV/D 编号全部沿用 v0.1；新增对象仅：状态标签 `NOT_RUN`/`A*`/`OUT`、获取项 `ACQ-01…04`、PoC 物证 `EV-P1…P6`、预留问题 Q-43…Q-46、v0.3 事实 `FACT-USER-07…09` 与 `FACT-REPO-01`、v0.4 默认项 `P-05`/`P-06`

---

## v0.2 · PoC 范围修订（变更块）

**范围变化**: 项目首要目标从“交付量产级 WiFi 相机固件”改为“**验证多 agent 流程可行**”（FACT-USER-05）。产出物是流程与工件本身的有效性——阶段×模块矩阵、委托单、证据链——而非可发布固件。板级实测、OTA、法规、真机证据不强制，标 `NOT_RUN`；无自有板卡、无自有原理图/BOM/器件手册，硬件事实以网络下载的公开资料（参考设计/公版资料等）为准（FACT-USER-03）。平台确定为 RV1126 + Linux；SDK 与工具链从网络下载（FACT-USER-01/02）。

**状态标签调整（沿用 v0.1 基础，新增 3 个）**:
- `A*` = 按公开参考假设，proposed：硬件事实待 ACQ-01/ACQ-02 下载后登记来源；PoC 内按参考典型值推进，不得当作 confirmed。
- `NOT_RUN` = 需求保留在册但 PoC 不验证（需真机/板卡仪器/网络环境/长稳）；既不视为通过也不视为失败，真机阶段接续。
- `OUT` = 从 PoC 范围剔除（量产/法规/制造/产品未定项）；真机或量产阶段重启需重新评估。
- 保留 `FACT` / `A`（方案默认假设）/ `UNK` / `B`；`UNK`、`B` 在 v0.2 仅剩真正卡当前 PoC 的条目（见 §5、§6）。

**被降级 / 剔除的要求（逐条）**

| 需求 ID | v0.1 | v0.2 | 说明 |
|---|---|---|---|
| REQ-CAM-12 | UNK | OUT | 拍照功能未入 PoC 范围（Q-41 删除） |
| REQ-AUD-04 | UNK | OUT | 播放/提示音产品形态未定，PoC 不纳入（Q-25 降级） |
| REQ-IMU-05 | UNK | OUT | 待机唤醒不属 PoC（Q-29 降级） |
| REQ-WIF-10 | UNK | OUT | 法规 SKU 配置，量产阶段（Q-31 删除） |
| REQ-USB-09 | UNK | OUT | VID/PID/序列号量产规则（Q-31 删除） |
| REQ-USB-10 | A | OUT | 量产调试接口门禁，PoC 不适用 |
| REQ-BAT-07 | UNK | OUT | 运输模式/出厂电量属量产制造（Q-31 删除） |
| REQ-SYS-07 | UNK | OUT | OTA 不要求（用户确认；D-10 关闭） |
| REQ-SYS-08 | A | OUT | 量产安全门禁检查，PoC 不执行 |
| REQ-SYS-11 | UNK | OUT | 产测模式属量产制造（Q-31 删除） |
| REQ-CAM-01 | B | NOT_RUN | 录像落盘需真机 |
| REQ-CAM-03 | B | NOT_RUN | 首帧/起录时延需真机 |
| REQ-CAM-04 | B | NOT_RUN | 存储异常注入需真机 |
| REQ-CAM-05 | B | NOT_RUN | 断电文件完整性需真机 |
| REQ-CAM-08 | B | NOT_RUN | 推流并发吞吐需真机 |
| REQ-AUD-01 | B | NOT_RUN | 采录音频需真机 |
| REQ-AUD-03 | B | NOT_RUN | 音视频同步需真机 |
| REQ-WIF-01 | B | NOT_RUN | 配网需真机与网络 |
| REQ-WIF-03 | B | NOT_RUN | 吞吐需真机实测 |
| REQ-WIF-05 | B | NOT_RUN | 续航需真机实测 |
| REQ-WIF-06 | UNK | NOT_RUN | 共存预算需真机实测 |
| REQ-USB-01 | B | NOT_RUN | 主机枚举需真机 |
| REQ-USB-02 | UNK | NOT_RUN | MSC 需真机 |
| REQ-USB-03 | UNK | NOT_RUN | UVC 需真机 |
| REQ-USB-05 | UNK | NOT_RUN | 供电切换需示波器 |
| REQ-USB-07 | B | NOT_RUN | 主机兼容实测 |
| REQ-USB-08 | UNK | NOT_RUN | 枚举时延实测 |
| REQ-BAT-06 | UNK | NOT_RUN | 边充边用需真机 |
| REQ-SYS-01 | B | NOT_RUN | 启动时间需真机计时 |
| REQ-SYS-02 | B | NOT_RUN | 功耗/续航需仪器实测 |
| REQ-SYS-03 | B | NOT_RUN | 温升需实测 |
| REQ-SYS-04 | A | NOT_RUN | 长稳 soak 需真机（P-01/P-02 仅真机阶段） |
| REQ-CAM-02 | B | A* | 性能目标取公开参考典型值，proposed |
| REQ-CAM-06 | B | A* | 上电时序按公开参考假设；实测 NOT_RUN |
| REQ-AUD-02 | B | A* | 音频参数取公开参考典型值，proposed |
| REQ-AUD-05 | UNK | A* | 增益/回声按公开参考假设，proposed |
| REQ-IMU-01 | B | A* | 采样率/量程按公开参考假设，proposed |
| REQ-IMU-02 | B | A* | 事件语义取 PoC 最小占位表，proposed |
| REQ-LED-01 | B | A* | LED 最小状态语义表，proposed |
| REQ-LED-06 | UNK | A* | 共享 PWM 按公开参考设计占位 |
| REQ-BAT-01 | B | A* | 充电策略按“IC 自主、固件跟踪”假设 |
| REQ-BAT-03 | B | A* | 温度门限按公开参考资料占位，proposed |
| REQ-SHR-02 | UNK | A* | 电源轨按公开参考设计（ACQ-02），proposed |
| REQ-SHR-03 | UNK | A* | 时钟树按公开 TRM/参考资料，proposed |
| REQ-SHR-04 | UNK | A* | pinmux 按公开参考/DTS，proposed |
| REQ-SHR-06 | UNK | A* | 上电初始化顺序按公开参考假设；实测 NOT_RUN |
| REQ-SHR-07 | UNK | A* | 启动链按公开 SDK 文档假设（ACQ-01） |
| REQ-CAM-09、REQ-IMU-03、REQ-IMU-04、REQ-LED-02、REQ-LED-03、REQ-WIF-02、REQ-WIF-09、REQ-BAT-02、REQ-BAT-04、REQ-BAT-05、REQ-SYS-09、REQ-SYS-10、REQ-SHR-11、REQ-SHR-10 | B/UNK | A | 降级为方案默认/主机可测逻辑（14 条逐条见 §3/§4 表格） |

**其他变化摘要**:
- 阻塞项: v0.1 的 13 条 B 中，12 条随上述重判解除/降级/删除；仅 B-01 重切为“SDK 尚未下载入仓”（ACQ-01，阻塞 M2/M3，不阻塞 M1-PoC）。见 §6。
- M1 门禁重切为 **M1-PoC**：出口物证由 EV-01…EV-12 改为 6 项必需子集 EV-P1…EV-P6 + 可选项清单；新增获取项 ACQ-01…ACQ-04；新增 PoC 完成判据 C1–C8 与观察指标 O1–O7；新增每模块最小可执行切片（7 条）。见 §10。
- 开放问题: Q-01/02/03/04/07 已答（部分为部分答复）；其余按 PoC 降级/删除/保留，见 §7.8；第二批候选 7 条（Q-43、Q-44、Q-45、Q-46、Q-03 残项、Q-05、Q-42）。
- 目录建议: §10.6（`docs/` + `ref/`，待用户确认 Q-05）；git 不初始化，Q-42 待确认。
- 不变: 所有 v0.1 编号（REQ/UNK/B/D/EV/P）保留原义；方案文档未改。

---

## v0.3 · 用户拍板回填（变更块，增量）

**用户已拍板（FACT，2026-12-27）**
- ① 仓库: 已 `git init`，首个基线 commit `738e8ff`；目录约定 `docs/`（工件）+ `ref/`（下载物）；`ref/sdk/rv1126/` 存下载的 SDK 且被 `.gitignore` 排除（SDK 树不入库，改以 manifest 登记 commit hash，manifest 落 `docs/requirements/sdk-baseline-manifest.md`，由 `build-engineer` 写）→ FACT-USER-07。
- ② PoC 终点: 走完 S1–S6 全链，硬件/实测项标 `NOT_RUN`；采用 C1–C8 完成判据与 O1–O7 观察指标 → FACT-USER-08；P-04 由 proposed 转 confirmed。
- ③ 参考基线: 官方内核 + 社区 SDK 镜像双基线——`rockchip-linux/kernel`（分支 `develop-6.1`）+ `OpenHD/OpenHD-RV1126-OS`（默认分支）；由 `build-engineer` 浅克隆，其 manifest 落 `docs/requirements/sdk-baseline-manifest.md` → FACT-USER-09。

**状态刷新（只改状态/注明去向，不改 v0.1/v0.2 实质结论）**

| 对象 | v0.2 | v0.3 | 依据 |
|---|---|---|---|
| Q-05 | 保留（第二批候选） | 已答 | FACT-USER-07（`docs/`+`ref/`、git 已初始化） |
| Q-42 | 保留（第二批候选） | 已答 | FACT-USER-07（git 已初始化，基线 commit 738e8ff） |
| Q-43 | 预留（第二批候选） | 已答 | FACT-USER-09（双基线及分支） |
| Q-44 | 预留（第二批候选） | 已答 | FACT-USER-09（双基线） |
| Q-46 | 预留（第二批候选） | 已答 | FACT-USER-08（S1–S6 全链 + C1–C8/O1–O7） |
| Q-02 | 已答（部分） | 已答（版本/来源收口到双基线） | FACT-USER-09 |
| A-13 | 默认假设（文件快照基线） | 已确认（修订为 git commit 基线 + SDK 树 gitignored） | FACT-USER-07 |
| A-14 | 默认假设（待确认） | 已确认 | FACT-USER-08 |
| P-04 | proposed，待用户确认 | confirmed | FACT-USER-08 |
| A-11 / A-12 | 待 Q-44 / Q-43 | 基线已定（双基线）；来源登记待 manifest | FACT-USER-09 |
| REQ-SHR-12 | A（文件快照，A-13） | A（标签不变；基线机制确认 = git commit 738e8ff） | FACT-USER-07 |
| B-01 | SDK 尚未下载入仓 | 部分解除: 双基线已浅克隆落 `ref/sdk/rv1126/`，manifest（commit hash）待落 | FACT-USER-09、FACT-REPO-01 |
| B-13 | 降级（不阻塞） | 已解除 | FACT-USER-07 |
| EV-P1 / EV-P2 / EV-P4 | 已具备 / 已成稿 | 已满足（EV-P1 附 manifest 待落，不阻塞） | 同上 |
| EV-P3 / EV-P5 | 待用户确认 | 已满足 | FACT-USER-08 / FACT-USER-07 |

**计数（v0.3 复核，REQ 状态与 v0.2 相同）**: REQ 89 条: FACT 1、A 56（A* 15 + A 41）、UNK 0、B 0、NOT_RUN 22、OUT 10。三项拍板属仓库/流程/基线来源事实，未产出新的已核实硬件或源码事实，A* 维持 proposed，故不换签（manifest 登记后如出现来源页，由 S2 评审逐条决定）。Q 46 条: 已答 10（Q-02、Q-03 为部分答复）、未决 1（Q-45）、降级 26、删除 7、保留可选 1（Q-35）、已定默认 1（Q-36）；第二批待答 2 条 = Q-45、Q-03 残项（已下发 `docs/requirements/p0-batch2-questionnaire.md`）。

**不做**: 不改 v0.2 的降级/剔除/状态标签判定；不重问 Q-05、Q-42、Q-43、Q-44、Q-46；不写 RV1126 数值；不落 `sdk-baseline-manifest.md`；不执行 git 提交。

---

## v0.4 · 第二批按默认回填（变更块，增量）

**用户答复（2026-12-27）**: 第二批问答 2 条均按默认 —— Q-45 采用“取双基线仓库内可见参考配置，proposed，不填无来源数值”；Q-03 残项采用“本机用双基线随附工具链尝试构建；无法构建模块 S3 标 BLOCKED 附解锁路径；host gcc 仅作切片单测证据”。

| 对象 | v0.3 | v0.4 | 依据 |
|---|---|---|---|
| Q-45 | 未决（第二批已下发） | 已答（按默认，已关闭） | 用户 2026-12-27；默认值登记 P-05 |
| Q-03（残项） | 已答（部分；残项在第二批） | 已答（按默认，已关闭；整题关闭） | 用户 2026-12-27；默认值登记 P-06 |
| P-05 / P-06 | — | 新增默认项（Q-45 最小规格默认 / Q-03 构建环境默认） | 同上 |
| UNK-SYS-01 | 唯一活跃 UNK（Q-45、Q-03 残项） | 关闭（平台/SDK 来源为 FACT；工具链随 SDK；规格来源与构建环境为默认） | P-05/P-06 |
| EV-P6 | 待签批 | 签批记录草稿已成稿 `docs/requirements/m1-poc-signoff.md`，签批栏留空待用户签 | 本次新建 |

**计数**: REQ 状态不变（89 条: FACT 1、A 56〔A* 15 + A 41〕、UNK 0、B 0、NOT_RUN 22、OUT 10）——按默认不产生新的已核实硬件/源码事实，A* 维持 proposed。Q 46 条: 已答 11、未决 0、降级 26、删除 7、保留可选 1（Q-35）、已定默认 1（Q-36）。活跃 UNK 0 条；活跃阻塞 1 条（B-01，待 manifest，不阻塞 M1-PoC）。EV-P: EV-P1…EV-P5 已满足（5/6），EV-P6 待签批。

**不做**: 不改 v0.2/v0.3 的降级/剔除/标签判定；不替用户签批；不落 `sdk-baseline-manifest.md`；不执行 git 提交。

---

## v0.5 · M1-PoC 签批（变更块，增量）

**签批（2026-12-27）**: 签批人 `Franke`（用户本人，A-16），日期 2026-12-27，结论“通过，接受本记录所列默认与假设（含按默认项 Q-45/P-05、Q-03/P-06）”；记录 = `docs/requirements/m1-poc-signoff.md`（§6 已填）。

| 对象 | v0.4 | v0.5 |
|---|---|---|
| EV-P6 | 待签批 | **已满足**（签批记录已填: `Franke` / 2026-12-27 / 通过） |
| EV-P1…EV-P6 满足数 | 5/6 | **6/6** |
| M1-PoC 阶段门 | 待签批 | **通过**（签批人 `Franke`，2026-12-27）→ 可进入 S2（由 lead 另行派发；本文不开启 S2） |
| §10.2 DoD 末项“M1-PoC 人工签批” | 未满足 | **满足** |

**不变**: REQ 计数（FACT 1、A 56〔A* 15 + A 41〕、NOT_RUN 22、OUT 10、合计 89）、Q 状态（已答 11、未决 0、降级 26、删除 7、可选 1、默认 1）、活跃 UNK 0、活跃阻塞 1 条（B-01，待 manifest；不阻塞 M1-PoC 与 S2 启动，阻塞 M2 具体源码引用与 M3 构建证据）、P-05/P-06 默认、NOT_RUN 22 条与 OUT 10 条清单均不变。

**不做**: 不改 v0.2–v0.4 的判定与清单；不开启 S2 设计；不落 `sdk-baseline-manifest.md`；不执行 git 提交。

---

## 0. 结论摘要（PoC 版）

1. **已有事实**: 平台 RV1126 + Linux（FACT-USER-01）；SDK 与工具链网络下载（FACT-USER-02）；硬件以公开参考资料为准（FACT-USER-03）；项目为流程验证 PoC（FACT-USER-05）；v0.3: 仓库已 `git init`、基线 commit `738e8ff`、目录 `docs/`+`ref/`、`ref/sdk/rv1126/` 双基线已浅克隆且被 `.gitignore` 排除（FACT-USER-07/09、FACT-REPO-01）；仍无板卡/原理图（FACT-USER-06）。
2. **结论（PoC 可行）**: 在 PoC 口径下，v0.1 中 58 条阻塞/未知需求全部重判完毕：NOT_RUN 22 条、A（公开参考假设 A* 15 + 方案默认 A 41）56 条、OUT 10 条、FACT 1 条、UNK 0 条、B 0 条。7 个模块各有一条主机可执行的最小切片（§10.5）。v0.3 计数不变。
3. **M1-PoC 判定**: **通过**（签批人 `Franke`，2026-12-27，结论“通过，接受本记录所列默认与假设”；记录 `docs/requirements/m1-poc-signoff.md`）——EV-P1…EV-P6 全部满足（6/6）。可进入 S2（由 lead 另行派发）。第二批 2 条已按默认关闭（P-05/P-06），未决 Q 0 条、活跃 UNK 0 条；唯一活跃阻塞 B-01（manifest 待落）不阻塞 M1-PoC 与 S2 启动，manifest 落位后接续 M2 codemap 与 M3 构建证据。
4. **未做任何参数推测**: RV1126 的时钟/寄存器/器件参数一律不写，统一标 UNK 或 A* + ACQ 获取途径。

---

## 1. 依据、输入事实、标签与获取项

### 1.1 事实登记（FACT）

| 编号 | 事实 | 来源 / 验证方式 |
|---|---|---|
| FACT-ENV-01 | 工作目录 `I:\workspace\02-wifi-camera` 仅 `docs/` 下 3 份文件（plan、assessment、p0-batch1-questionnaire）；无 SDK、源码、DTS、手册、原理图、BOM、构建脚本、测试脚本、CI | 目录全量枚举（2026-12-27，本会话）；v0.2 时点快照，v0.3 更新见 FACT-REPO-01 |
| FACT-ENV-02 | 当前目录不是 git 仓库；基线以文件快照方式登记（处理见 Q-42 / A-13） | 环境检测（本会话）；v0.2 时点快照，v0.3 已 git init（FACT-USER-07） |
| FACT-PLAN-01 | 功能模块 CAM/AUD/IMU/LED/WIF/USB/BAT；生命周期 S1 需求→S2 设计→S3 代码开发→S4 单元测试→S5 系统集成→S6 版本发布；阶段门 M1–M6 | plan §0、§2.1 |
| FACT-PLAN-02 | 阶段门、四类标签与登记格式定义于方案文档；其状态为“提议方案”，引用属已入仓约定 | plan 头部、§5.2、§7.1 |
| FACT-PLAN-03 | 硬件操作只由人工执行；agent 只给可证伪假设与最小验证步骤 | plan §5.3 |
| FACT-PLAN-04 | 共享资源单一 writer + CR；运行时权威源划分见 plan §2.5 | plan §2.5、§6.1 |
| FACT-PLAN-05 | 7 模块 S2/S3 高风险触发项已定义 | plan §2.2 |
| FACT-PLAN-06 | 发布门禁含安全默认与“未测不等于通过” | plan §7.2 |
| FACT-USER-01 | 平台为 RV1126 + Linux（硅版本未提供，降级为可选，见 §7.8 Q-01） | 用户确认 2026-12-27 |
| FACT-USER-02 | SDK 从网络下载获取 | 用户确认 2026-12-27 |
| FACT-USER-03 | 硬件参考以网络下载的公开资料（参考设计/公版资料等）为准；不要求自有原理图/BOM/器件手册 | 用户确认 2026-12-27 |
| FACT-USER-04 | 烧录/分区参考网络下载资料即可（Q-04 平台/硬件部分；OTA 不要求） | 用户确认 2026-12-27 |
| FACT-USER-05 | 项目性质变更: 首要目标是验证多 agent 流程可行，不是交付量产固件；板级实测、OTA、法规、真机证据不强制，可标 NOT_RUN；产出物为流程与工件（阶段×模块矩阵、委托单、证据链）有效性 | 用户确认 2026-12-27 |
| FACT-USER-06 | 无自有板卡；仓库仍为空仓库（仅 docs/ 下三份文件），非 git | 用户确认 2026-12-27；v0.3: 仍无板卡/原理图；仓库已 git init（FACT-USER-07） |
| FACT-USER-07 | 仓库已 `git init`，首个基线 commit `738e8ff`；目录约定 `docs/` + `ref/`；`ref/sdk/rv1126/` 存下载的 SDK 且被 `.gitignore` 排除，SDK 树不入库，改以 manifest 登记 commit hash（manifest 落 `docs/requirements/sdk-baseline-manifest.md`，`build-engineer` 写） | 用户确认 2026-12-27 |
| FACT-USER-08 | PoC 终点 = 走完 S1–S6 全链，硬件/实测项标 `NOT_RUN`；采用 C1–C8 完成判据与 O1–O7 观察指标 | 用户确认 2026-12-27 |
| FACT-USER-09 | 参考基线 = 官方内核 + 社区 SDK 镜像双基线: `rockchip-linux/kernel`（分支 `develop-6.1`）+ `OpenHD/OpenHD-RV1126-OS`（默认分支）；`build-engineer` 浅克隆，其 manifest 落 `docs/requirements/sdk-baseline-manifest.md` | 用户确认 2026-12-27 |
| FACT-REPO-01 | 仓库现状: `git log -1` = `738e8ff8b7fbd5f7c61570260b8b5ed7b886dd5d`（2026-12-27，init 基线 commit）；`git ls-files` 跟踪 5 个文件（`.gitignore`、plan、assessment、batch1、`ref/sdk/rv1126/.gitkeep`）；`ref/sdk/rv1126/` 下有 `rockchip-linux-kernel/`（分支 develop-6.1，浅克隆，HEAD `77168c8d5`）与 `OpenHD-RV1126-OS/`（克隆未检出 HEAD）两个目录；`docs/requirements/sdk-baseline-manifest.md` 尚不存在 | 本会话只读核实（`git log`/`git ls-files`/`git -C … rev-parse`）；commit hash 以 `build-engineer` 的 manifest 为准 |

### 1.2 标签与状态口径

- 沿用 plan §5.2: `FACT-<域>-nn`、`A-nn`、`P-nn`、`UNK-<域>-nn`、`Q-nn`、`B-nn`。
- v0.2 状态主标签（单值）:
  - **FACT**: 需求来自已入仓且已核实的来源。
  - **A**: 无已入仓依据，按方案默认假设推进（含“公开参考假设”细类 `A*`）：`A*` = 硬件事实取自公开参考资料假设，proposed，待 ACQ-01/02 下载后登记来源；未带星号的 `A` = 流程/安全/设计默认假设。
  - **UNK**: 仍需外部输入且 PoC 内必须关闭的未知占位。
  - **B**: 被 B-nn 阻塞，当前无法定稿。
  - **NOT_RUN**: 需求保留在册，PoC 不验证（需真机/仪器/网络/长稳）；不等于通过也不等于失败。
  - **OUT**: 从 PoC 范围剔除（量产/法规/制造/产品未定）；真机/量产阶段重新评估。

### 1.3 假设登记（A）与提议目标登记（P）

| 编号 | 内容 | 验证方法 | 若证伪的影响 |
|---|---|---|---|
| A-01 | 单主控 SoC/单实例器件形态 | 公开参考设计（ACQ-02） | 多实例需求需重开 |
| A-02 | 带可充电电池的便携 WiFi 相机形态，至少本地录像 + WiFi + USB | 公开参考设计 + Q-44 | 范围重定 |
| A-03 | 充电决策默认由充电 IC 自主，固件只读状态（PoC 按此占位） | ACQ-02 / D-02（已按默认关闭） | BAT 切片调整 |
| A-04 | 默认无屏/无蜂鸣器，提示仅 LED + 按键（PoC 不验证） | Q-38（已降级） | 不影响 PoC |
| A-05 | PoC 不开发云/客户端，协议不在范围 | D-11 已关闭 | 不影响 PoC |
| A-06 | 时间基准默认开机单调时钟 | Q-40 已降级 | 不影响 PoC |
| A-07 | 录像文件格式按 D-07 默认（分段可播放 + 周期封口），proposed | D-07 默认 / Q-24 降级 | CAM 切片不影响 |
| A-08 | 固件修改限于 SDK 之上驱动/应用层与配置；不改 bootloader/内核 | ACQ-01 核对（Q-22 已降级） | 启动链条目需重估 |
| A-09 | 无 OTA，仅烧录 | 用户确认（FACT-USER-04） | 已关闭 |
| A-10 | LED 状态优先级讨论基线: 低电 > 充电异常/错误 > 充电中 > 录像 > 配网 > 连接 > 待机 | A* 语义表，proposed | 不改 PoC |
| A-11 | PoC 硬件事实基线 = 公开参考设计/公版资料；v0.3 已定 = 双基线仓库（FACT-USER-09），来源登记待 manifest | manifest 登记 + 来源抽取 | 所有 A* 条目需重取基线 |
| A-12 | PoC 使用 RV1126 Linux SDK 公开版本；v0.3 已定 = 双基线仓库（FACT-USER-09），commit hash 待 manifest | manifest 登记 + 入仓核对 | 构建与源码引用需重核 |
| A-13 | 已确认（v0.3）: `docs/` 放工件、`ref/` 放下载物；git 已初始化，基线 = commit hash（`738e8ff`）；`ref/sdk/rv1126/` 被 `.gitignore` 排除、以 manifest 登记 commit hash（FACT-USER-07） | 用户确认 + 仓库只读核实 | 已落实 |
| A-14 | 已确认（v0.3）: PoC 终点为 S1–S6 工件全链，硬件/实测项 NOT_RUN；采用 C1–C8 与 O1–O7（FACT-USER-08） | 用户确认 | 已落实 |
| A-15 | 公开资料未覆盖的硬件事实以 UNK / A*（proposed）占位，不伪造 | 全文自检 | 违反则证据链无效 |
| A-16 | 已落实（v0.5）: M1-PoC 签批人 = 用户本人 `Franke`（Q-33 已降级） | 签批记录 `docs/requirements/m1-poc-signoff.md` | 已签批，无变更 |

| 编号 | 提议目标（不是承诺） | 依据 | 状态 |
|---|---|---|---|
| P-01 | 长稳 soak ≥ 120 min（仅真机阶段执行，PoC 标 NOT_RUN） | 常规基线，待真机阶段确认 | proposed（PoC 不执行） |
| P-02 | 长稳期资源无单调增长（同上，PoC 不执行） | 通用基线 | proposed（PoC 不执行） |
| P-03 | 出厂态无残留/无默认口令（量产阶段，PoC OUT） | plan §7.2 | proposed（PoC OUT） |
| P-04 | PoC 完成判据 = §10.4 的 C1–C8 全部满足或经用户签署偏离；观察指标 O1–O7 逐阶段记录 | 用户 PoC 目标（FACT-USER-05/08） | confirmed（用户 2026-12-27 拍板） |
| P-05 | Q-45 默认（PoC 最小规格）: 规格来源 = 双基线仓库内可见参考配置；proposed，不填无来源数值，A* 数值位留空待 manifest/来源页抽取 | 用户 2026-12-27 按默认 | 默认生效（已关闭 Q-45） |
| P-06 | Q-03 残项默认（构建执行环境）: 在本机用双基线随附工具链尝试构建；无法构建的模块 S3 标 BLOCKED 并写解锁路径；host gcc 仅作切片单测证据，不冒充目标侧构建，不伪造 build.log | 用户 2026-12-27 按默认 | 默认生效（已关闭 Q-03） |

### 1.4 获取项（ACQ，PoC 平台侧新增输入）

| 获取项 | 内容 | 责任 | 入仓位置（约定） | 取到后派生 | 关闭的条目 | 阻塞 |
|---|---|---|---|---|---|---|
| ACQ-01 | RV1126 Linux SDK（v0.3: 双基线 = `rockchip-linux/kernel` 分支 `develop-6.1` + `OpenHD/OpenHD-RV1126-OS` 默认分支，已浅克隆至 `ref/sdk/rv1126/`；SDK 树不入库，commit hash 由 `docs/requirements/sdk-baseline-manifest.md` 登记；Q-43 已答） | `build-engineer` 浅克隆 + manifest（克隆已执行，manifest 待落） | `ref/sdk/rv1126/`（gitignored）+ `docs/requirements/sdk-baseline-manifest.md` | `sdk-explorer`（建 `.opencode/codemap.md`，提取版本/内核/驱动/DTS/pinctrl/工具链线索）；`build-engineer`（构建验证） | Q-02、Q-22、Q-43、UNK-SYS-01、UNK-SHR-04、REQ-SHR-07 | **B-01**（待 manifest；M2 源码引用 / M3 构建证据） |
| ACQ-02 | 公开参考设计/公版资料（v0.3: Q-44 已答，来源收敛为双基线仓库内的 DTS/板级配置/文档，随 ACQ-01 落位；不再单独等待参考设计 PDF） | `build-engineer` manifest 登记；`sdk-explorer`/`schematic-analyst` 抽取 | `ref/sdk/rv1126/`（manifest 登记）；`ref/reference-design/` 仅作可选投放位 | `schematic-analyst`（若资料为 PDF/图，解读电源轨/通路/引脚）；`datasheet-researcher`（补充公开手册来源） | Q-07、Q-08、Q-09、Q-10、Q-44、UNK-SHR-01/02/03、UNK-CAM-01、UNK-AUD-01、UNK-IMU-01、UNK-LED-01、UNK-WIF-01、UNK-BAT-01 | 不阻塞 M1-PoC；A* 条目来源登记待 manifest |
| ACQ-03 | 工具链随 SDK 获取与构建环境确认（本机/远端构建机） | 用户/lead；`build-engineer` 执行验证 | 随 ACQ-01 或 `ref/sdk/TOOLCHAIN.md` | `build-engineer` | Q-03 | S3 构建证据（M3） |
| ACQ-04 | 公开器件手册（可选，按参考设计器件清单） | lead 派生 | `ref/datasheets/` | `datasheet-researcher` | A* 器件参数来源（可选） | 非阻塞 |

> v0.3 注: ACQ-01/ACQ-02 的 SDK/参考来源按 Q-43/Q-44 答复统一为双基线仓库（`ref/sdk/rv1126/` 下两个浅克隆目录，gitignored），commit hash 由 `build-engineer` 的 manifest 登记；`ref/reference-design/` 与 `ref/datasheets/` 仅保留为可选投放位置。

---

## 2. 产品目标与范围（PoC 版）

### 2.1 目标

| 条目 | 标注 |
|---|---|
| GOAL-01 首要目标: 验证多 agent 流程（S1–S6 × 7 模块矩阵、委托单、证据链）可行且有效 | FACT（FACT-USER-05） |
| GOAL-02 功能模块: CAM/AUD/IMU/LED/WIF/USB/BAT（作为流程承载的 7 条纵向线） | FACT-PLAN-01 |
| GOAL-03 所有进入实现的常量与行为可追溯来源（公开参考/SDK/方案默认），无来源不进入实现 | FACT-PLAN-02（plan §5.1） |
| GOAL-04 量产性能/功耗/体验指标承诺 | 删除（PoC 不承诺；取参考典型值 proposed，见 A*） |
| GOAL-05 PoC 产出物 = 阶段×模块矩阵、委托单、证据链本身的有效性（可审计、可复现路径、非伪造） | FACT（FACT-USER-05） |
| GOAL-06 平台 = RV1126 + Linux；SDK/工具链网络下载；硬件参考 = 公开参考资料 | FACT（FACT-USER-01/02/03） |

### 2.2 做什么（PoC 范围内）

| 编号 | 范围条目 | 标注 |
|---|---|---|
| SC-01 | 7 个模块在 PoC 口径下的 S1–S6 工件与证据（见 §10.3 矩阵） | FACT |
| SC-02 | 每模块 1 条主机可执行最小切片 + 主机端单测（§10.5） | FACT-USER-05（P-04 confirmed，FACT-USER-08） |
| SC-03 | RV1126 Linux SDK 获取与 codemap（ACQ-01，`sdk-explorer`） | FACT-USER-02 |
| SC-04 | 公开参考设计/公版资料获取与事实抽取（ACQ-02，`schematic-analyst`/`datasheet-researcher`） | FACT-USER-03 |
| SC-05 | 共享资源（电源轨/时钟/pinmux/初始化顺序/运行时权威源）以 A*（proposed）登记与设计约束 | FACT-PLAN-04 + FACT-USER-03 |
| SC-06 | 阶段×模块矩阵、委托单、回报增量、证据链与复盘指标（O1–O7） | FACT-USER-05 |
| SC-07 | 主机制交付: 录像/音频/IMU 事件/LED 状态/WiFi 连接管理/USB 设备/BAT 管理的**设计 + 切片 + 单测**；真机行为 NOT_RUN | FACT-USER-05 |

### 2.3 明确不做（PoC 剔除）与降级（NOT_RUN）

| 编号 | 条目 | 类别 | 标注 |
|---|---|---|---|
| NS-01 | 手机 App / 云端后端 / PC 客户端 | 不做 | A-05 |
| NS-02 | 硬件设计、原理图/PCB 修改、器件选型 | 不做 | FACT |
| NS-03 | 以 demo 能跑作为验收 | 不做 | FACT |
| NS-04 | ISP 图像质量调优算法开发 | 不做 | A（NS-04） |
| NS-05 | 显示 UI / 屏幕交互 | 不做 | A-04 |
| NS-06 | 法规/射频/认证测试执行 | 不做（PoC） | OUT（Q-31 删除） |
| NS-07 | 需求阶段给出引脚/寄存器/时序/阈值设计细节 | 不做 | FACT |
| NS-08 | 电池硬件保护电路设计 | 不做 | FACT |
| NS-09 | OTA 固件升级/回滚 | 不做（PoC） | OUT（FACT-USER-04） |
| NS-10 | 产线工装/治具软件 | 不做（PoC） | OUT |
| NS-11 | 电池循环寿命等电池本体可靠性 | 不做 | FACT |
| NS-12 | 自有原理图/BOM/器件手册准备 | 不做（以公开资料为准） | FACT-USER-03 |
| NS-13 | 真机板级实测、真机 soak、功耗/热实测、主机枚举实测、射频/吞吐实测 | 降级 NOT_RUN | FACT-USER-05 |
| NS-14 | 量产安全门禁、序列号/标识量产规则、运输模式、产测模式 | 剔除 OUT | FACT-USER-05 |
| NS-15 | 产品指标 confirmed 承诺（分辨率/帧率/续航/时延等） | 降级 proposed | FACT-USER-05 |

### 2.4 待裁决项（PoC 已按默认/OUT 关闭）

v0.1 的 D-01…D-12 在 PoC 下全部关闭：默认生效或 OUT（见 §7.6 表格最右列），不再阻塞 M1；涉及真机/量产的裁决延后到真机阶段重启。

---

## 3. 模块需求拆解（REQ，v0.2 PoC 状态）

图例: 类型 FR/NFR/CON 同 v0.1；状态见 §1.2。验收判据形式与证据形式沿用 v0.1 含义，`NOT_RUN` 条目在 PoC 矩阵中登记为 NOT_RUN（附真机阶段步骤），不出具通过结论。每模块最小切片见 §10.5。

### 3.1 CAM（相机）

| 需求 ID | 类型 | 功能描述 | 验收判据形式（初拟） | 证据形式 | 状态 v0.2 / 关联 |
|---|---|---|---|---|---|
| REQ-CAM-01 | FR | 录像采集与编码落盘 | ST-CAM-01（真机阶段） | 录像元数据 + 日志 | NOT_RUN（真机落盘；ACQ-02 后可为切片提供参考参数） |
| REQ-CAM-02 | NFR | 采集性能目标（分辨率/帧率/码率/格式） | 参考设计典型值，proposed | facts.md 来源页（ACQ-02） | A*（公开参考典型值，proposed） |
| REQ-CAM-03 | NFR | 起录/首帧时延 | ST-CAM-02（真机阶段） | 时间戳日志 | NOT_RUN |
| REQ-CAM-04 | FR | 长时录像与存储异常处理 | ST-CAM-03（真机阶段） | 注入日志 + 文件校验 | NOT_RUN |
| REQ-CAM-05 | FR | 异常断电文件完整性 | ST-CAM-04（真机阶段） | 断电注入记录 | NOT_RUN |
| REQ-CAM-06 | CON | sensor 上电/时钟/复位/初始化时序符合器件规格与共享顺序（REQ-SHR-06） | 来源页核对（设计评审）+ 实测留真机 | design 时序表来源页 | A*（公开参考时序假设；实测 NOT_RUN） |
| REQ-CAM-07 | FR | 链路错误恢复（有限重试/上报/不阻塞） | UT-CAM 错误注入 | 单测日志 | A |
| REQ-CAM-08 | NFR | 与 WIF 并发（推流同时录像） | ST-CAM-06（真机阶段） | soak 日志 | NOT_RUN |
| REQ-CAM-09 | FR | 温度联动（执行 BAT 广播降级） | UT-CAM 联动逻辑 | 单测日志 | A（主机可测联动逻辑） |
| REQ-CAM-10 | FR | 追溯性（sensor 初始化表/参数集/驱动版本可读出） | 抽查日志/清单字段 | manifest + 日志 | A |
| REQ-CAM-11 | FR | 参数集加载（版本校验与失败回退） | UT-CAM 参数集校验 | 单测日志 | A |
| REQ-CAM-12 | FR | 单帧拍照（默认不做） | N/A | 裁决记录 | OUT（PoC 范围外；Q-41 删除） |

模块 M1-PoC 判定: **可冻结（切片: §10.5 CAM 行；ACQ-02 依赖）**。

### 3.2 AUD（音频）

| 需求 ID | 类型 | 功能描述 | 验收判据形式（初拟） | 证据形式 | 状态 v0.2 / 关联 |
|---|---|---|---|---|---|
| REQ-AUD-01 | FR | 音频采集输出 | ST-AUD-01（真机阶段） | 音频文件 + 日志 | NOT_RUN（真机采集） |
| REQ-AUD-02 | NFR | 音频参数目标 | 参考典型值，proposed | facts.md 来源页 | A* |
| REQ-AUD-03 | NFR | 音视频同步 | ST-AUD-03（真机阶段） | 偏差实测记录 | NOT_RUN |
| REQ-AUD-04 | FR | 播放/提示音（形态未定） | N/A | 裁决记录 | OUT（PoC 不纳入；Q-25 降级） |
| REQ-AUD-05 | FR | 增益控制与回声/降噪 | 参考假设，proposed | design 假设表 | A* |
| REQ-AUD-06 | NFR | 并发不丢帧（缓冲/溢出可观测） | UT-AUD 环形缓冲 | 单测日志 | A |
| REQ-AUD-07 | FR | 错误恢复（初始化/总线失败有限重试） | UT-AUD 错误注入 | 单测日志 | A |
| REQ-AUD-08 | FR | 录音关闭/静音状态可观测 | UT-AUD 状态机 | 单测日志 | A |

模块 M1-PoC 判定: **可冻结（切片: §10.5 AUD 行）**。

### 3.3 IMU

| 需求 ID | 类型 | 功能描述 | 验收判据形式（初拟） | 证据形式 | 状态 v0.2 / 关联 |
|---|---|---|---|---|---|
| REQ-IMU-01 | FR | 采样与数据获取 | 参考假设，proposed；实测 NOT_RUN | facts.md 来源页 | A* |
| REQ-IMU-02 | FR | 事件检测与语义（PoC 最小占位事件表，如“数据就绪中断”+1 类示例事件） | UT-IMU 事件解析；语义表无空项（占位表） | 语义表 + 单测日志 | A*（占位表 proposed） |
| REQ-IMU-03 | NFR | 时间戳分辨率与相对时基偏差 | UT-IMU 时基对齐逻辑；精度 NOT_RUN | 单测日志 | A |
| REQ-IMU-04 | FR | 数据/事件输出格式 | UT-IMU 序列化 | 输出样本 | A |
| REQ-IMU-05 | FR | 低功耗唤醒 | N/A | — | OUT（PoC 不做待机唤醒；Q-29 降级） |
| REQ-IMU-06 | NFR | 溢出可观测、ISR 不阻塞 | UT-IMU 队列溢出用例 | 单测日志 | A |
| REQ-IMU-07 | FR | 器件自检（ID 校验、mock 可测） | UT-IMU ID 校验 | 单测日志 | A |

模块 M1-PoC 判定: **可冻结（切片: §10.5 IMU 行）**。

### 3.4 LED

| 需求 ID | 类型 | 功能描述 | 验收判据形式（初拟） | 证据形式 | 状态 v0.2 / 关联 |
|---|---|---|---|---|---|
| REQ-LED-01 | FR | 状态语义映射（PoC 最小状态集: 上电/就绪/录像/充电/低电/错误/配网/连接，proposed） | UT 覆盖占位表全部状态；真机对照 NOT_RUN | 语义表 + 单测覆盖报告 | A*（占位语义表 proposed） |
| REQ-LED-02 | FR | 优先级与并发（抢占/恢复，基线 A-10） | UT-LED 转换覆盖 100% | 单测覆盖报告 | A |
| REQ-LED-03 | FR | 上电/启动默认态 | UT-LED（proposed 行为） | 单测日志 | A |
| REQ-LED-04 | NFR | 非阻塞 | UT-LED + 时延测量 | 单测日志 | A |
| REQ-LED-05 | CON | 状态消费边界（硬件唯一写者，REQ-SHR-13） | code-review 控制点唯一 | code-review 记录 | A |
| REQ-LED-06 | CON | 共享 PWM/控制器（参考设计占位） | shared-resources 表登记 | 共享资源表 | A*（公开参考设计） |

模块 M1-PoC 判定: **可冻结（切片: §10.5 LED 行，完全脱硬件可测）**。

### 3.5 WIF（WiFi）

| 需求 ID | 类型 | 功能描述 | 验收判据形式（初拟） | 证据形式 | 状态 v0.2 / 关联 |
|---|---|---|---|---|---|
| REQ-WIF-01 | FR | 配网 | ST-WIF-01（真机阶段） | 配网日志 | NOT_RUN（真机配网） |
| REQ-WIF-02 | FR | 连接管理与重连退避（状态机/退避参数 proposed） | UT-WIF 状态机 + 退避逻辑 | 单测日志 | A |
| REQ-WIF-03 | NFR | 媒体传输吞吐 | ST-WIF-03（真机阶段） | 实测数据 | NOT_RUN（吞吐实测） |
| REQ-WIF-04 | CON | 凭据不以明文落盘/入镜像；恢复出厂清除 | 设计 + 静态检查（PoC）；镜像检查 NOT_RUN | 检查记录 | A |
| REQ-WIF-05 | NFR | 省电与续航 | ST-WIF（真机阶段） | 测量记录 | NOT_RUN（续航实测） |
| REQ-WIF-06 | NFR | 共存预算（与 CAM-08 同一约束） | ST-WIF-05（真机阶段） | soak 日志 | NOT_RUN |
| REQ-WIF-07 | NFR | 配网安全（会话时限/无默认口令/畸形输入拒绝） | UT-WIF 安全用例 | 单测日志 | A |
| REQ-WIF-08 | FR | 版本追溯 | 抽查日志/清单字段 | manifest + 日志 | A |
| REQ-WIF-09 | FR | 温度联动 | UT-WIF 联动逻辑 | 单测日志 | A |
| REQ-WIF-10 | CON | 法规配置（SKU 信道/功率） | N/A | — | OUT（量产/法规；Q-31 删除） |
| REQ-WIF-11 | FR | 恢复出厂状态机 | UT-WIF 状态机 | 单测日志 | A |

模块 M1-PoC 判定: **可冻结（切片: §10.5 WIF 行，mock 驱动）**。

### 3.6 USB

| 需求 ID | 类型 | 功能描述 | 验收判据形式（初拟） | 证据形式 | 状态 v0.2 / 关联 |
|---|---|---|---|---|---|
| REQ-USB-01 | FR | 枚举与功能组合（PoC 占位: device 角色通用组合） | ST-USB-01（真机阶段） | 枚举记录 | NOT_RUN（主机枚举） |
| REQ-USB-02 | FR | MSC 访问（占位，若参考组合含） | ST-USB-02（真机阶段） | 主机记录 | NOT_RUN |
| REQ-USB-03 | FR | UVC 取流（占位，若参考组合含） | ST-USB-03（真机阶段） | 取流记录 | NOT_RUN |
| REQ-USB-04 | FR | 插入/拔出检测上报 BAT（权威源 REQ-SHR-08） | UT-USB 状态机 | 单测日志 | A |
| REQ-USB-05 | CON | 供电切换时序（参考资料占位） | 示波器实测 NOT_RUN；hw-reviewer 设计审查 | 审查记录 + 表 | NOT_RUN（需实测；设计审查留 S2） |
| REQ-USB-06 | FR | 插拔鲁棒性（状态机层） | UT-USB 插拔注入 | 单测日志 | A |
| REQ-USB-07 | NFR | 主机兼容 | ST-USB-05（真机阶段） | 矩阵记录 | NOT_RUN |
| REQ-USB-08 | NFR | 枚举时间 | ST-USB-06（真机阶段） | 实测数据 | NOT_RUN |
| REQ-USB-09 | CON | VID/PID/序列号量产规则 | N/A | — | OUT（量产标识；Q-31 删除） |
| REQ-USB-10 | CON | 量产调试接口关闭 | N/A | — | OUT（量产门禁） |

模块 M1-PoC 判定: **可冻结（切片: §10.5 USB 行）**。

### 3.7 BAT（电池充放电）

| 需求 ID | 类型 | 功能描述 | 验收判据形式（初拟） | 证据形式 | 状态 v0.2 / 关联 |
|---|---|---|---|---|---|
| REQ-BAT-01 | FR | 充电管理（PoC 按“IC 自主、固件跟踪上报”假设） | ST-BAT-01（真机阶段）；设计按假设 | 假设登记 + 设计记录 | A*（默认假设 A-03） |
| REQ-BAT-02 | NFR | 电量上报（换算逻辑单测；精度 NOT_RUN） | UT-BAT 换算 | 单测日志 | A |
| REQ-BAT-03 | CON | 温度保护与降级阈值（占位 proposed） | ST-BAT-03（真机阶段） | 参考资料表 | A* |
| REQ-BAT-04 | FR | 低电分级与动作（结构: 预警广播 + 强制关机两级，无阈值） | UT-BAT 状态机 | 单测日志 | A |
| REQ-BAT-05 | CON | 低电关机顺序（默认: 业务落盘→断 WiFi→停外设→断电） | UT-BAT 顺序断言 | 单测日志 | A |
| REQ-BAT-06 | FR | 边充边用 | ST-BAT-06（真机阶段） | 实测记录 | NOT_RUN |
| REQ-BAT-07 | FR | 运输模式/出厂电量 | N/A | — | OUT（量产制造；Q-31 删除） |
| REQ-BAT-08 | CON | 硬件保护边界 | 设计评审记录 | 评审记录 | A |
| REQ-BAT-09 | CON | 充放电决策权威源（REQ-SHR-08/09） | UT + code-review | 单测/审查记录 | A |
| REQ-BAT-10 | FR | 电量计异常降级（mock） | UT-BAT 故障注入 | 单测日志 | A |

模块 M1-PoC 判定: **可冻结（切片: §10.5 BAT 行）**。

### 3.8 系统级需求（SYS）

| 需求 ID | 类型 | 功能描述 | 验收判据形式（初拟） | 证据形式 | 状态 v0.2 / 关联 |
|---|---|---|---|---|---|
| REQ-SYS-01 | NFR | 启动时间 | ST-SYS-01（真机阶段） | 计时记录 | NOT_RUN |
| REQ-SYS-02 | NFR | 功耗与续航 | ST-SYS-02（真机阶段） | 测量记录 | NOT_RUN |
| REQ-SYS-03 | NFR | 热设计 | ST-SYS-03（真机阶段） | 实测记录 | NOT_RUN |
| REQ-SYS-04 | NFR | 长稳 soak | ST-SYS-04（真机阶段；P-01/P-02 仅真机阶段） | soak 日志 | NOT_RUN |
| REQ-SYS-05 | NFR | 故障注入与恢复（主机侧逻辑可做；真机注入 NOT_RUN） | UT/主机注入日志 | 注入记录 | A |
| REQ-SYS-06 | FR | 可观测性（日志/统计/故障码） | 日志导出演示 | 导出样本 | A |
| REQ-SYS-07 | FR | 固件升级/OTA | N/A | — | OUT（用户确认 OTA 不要求；D-10 关闭） |
| REQ-SYS-08 | CON | 安全默认（量产门禁检查） | N/A | — | OUT（量产门禁） |
| REQ-SYS-09 | FR | 时间基准（默认单调时钟） | 日志抽查 | 日志样本 | A（A-06） |
| REQ-SYS-10 | FR | 看门狗与自恢复（默认启用策略） | UT-SYS 复位原因记录逻辑 | 单测日志 | A |
| REQ-SYS-11 | FR | 产测支持 | N/A | — | OUT（量产制造） |
| REQ-SYS-12 | CON | 证据纪律（未测≠通过；硬件操作仅人工；无来源数值不入实现） | 流程与工件审计 | 审计记录 | FACT（FACT-PLAN-03/06） |

系统级 M1-PoC 判定: **可冻结（PoC 切片由 SYS-06/REQ-SYS-05 主机用例承载）**。

### 3.9 需求计数与追踪（v0.2；v0.3 复核不变）

| 模块 | REQ 数 | FACT | A（含 A*） | UNK | B | NOT_RUN | OUT | M1-PoC 可冻结 |
|---|---|---|---|---|---|---|---|---|
| CAM | 12 | 0 | 6 | 0 | 0 | 5 | 1 | 是 |
| AUD | 8 | 0 | 5 | 0 | 0 | 2 | 1 | 是 |
| IMU | 7 | 0 | 6 | 0 | 0 | 0 | 1 | 是 |
| LED | 6 | 0 | 6 | 0 | 0 | 0 | 0 | 是 |
| WIF | 11 | 0 | 6 | 0 | 0 | 4 | 1 | 是 |
| USB | 10 | 0 | 2 | 0 | 0 | 6 | 2 | 是 |
| BAT | 10 | 0 | 8 | 0 | 0 | 1 | 1 | 是 |
| SYS | 12 | 1 | 4 | 0 | 0 | 4 | 3 | 是 |
| SHR（§4） | 13 | 0 | 13 | 0 | 0 | 0 | 0 | 是 |
| **合计** | **89** | **1** | **56（A* 15 + A 41）** | **0** | **0** | **22** | **10** | **7/7** |

前后对比（v0.1 → v0.2）: FACT 1→1；A 30→56；UNK 28→0；B 30→0；NOT_RUN 0→22；OUT 0→10。

v0.3 复核: **计数不变**——FACT 1、A 56（A* 15 + A 41）、UNK 0、B 0、NOT_RUN 22、OUT 10、合计 89，7/7 模块可冻结。理由: 三项用户拍板（FACT-USER-07/08/09）属仓库/流程/基线来源，未产出新的已核实硬件或源码事实，A* 保持 proposed；manifest 登记后如产生来源页，交 S2 评审逐条决定是否换签。

v0.4 复核: **计数不变**——Q-45/Q-03 按默认（P-05/P-06）属规格来源与构建环境口径，不改变任何 REQ 的状态标签，A* 维持 proposed；无 REQ 换签。

追踪说明: 每条 REQ 的验证形式与证据形式沿用 v0.1；正式 `docs/design/trace.md` 在 M1-PoC 后由 architect 落位（本次写入范围不含）。

---

## 4. 跨模块共享约束（REQ-SHR，PoC 版状态）

PoC 口径: 数值来源改为公开参考设计/SDK 文档（ACQ-01/02），未下载前全部按 `A*`（proposed）登记；实测项 NOT_RUN。

### 4.1 电源轨

| 需求 ID | 类型 | 约束描述 | 验收判据形式 | 证据形式 | 状态 v0.2 / 关联 |
|---|---|---|---|---|---|
| REQ-SHR-01 | CON | 电源轨归属唯一 | 代码/设计表控制点唯一 | shared-resources 表 + 评审 | A |
| REQ-SHR-02 | CON | 电源轨事实可追溯（轨清单/能力/上下电顺序） | 轨表每行有来源页（ACQ-02） | shared-resources 表 | A*（公开参考设计 proposed） |
| REQ-SHR-11 | CON | 低电关机顺序（与 REQ-BAT-05 同） | UT 顺序断言（主机） | 单测日志 | A（默认序列） |

### 4.2 时钟

| 需求 ID | 类型 | 约束描述 | 验收判据形式 | 证据形式 | 状态 v0.2 / 关联 |
|---|---|---|---|---|---|
| REQ-SHR-03 | CON | 时钟树归属（源/频率/门控，共享初始化统一配置） | 时钟表每项有来源（ACQ-01/02） | 时钟表（proposed） | A* |

### 4.3 pinmux 与共享 DTS

| 需求 ID | 类型 | 约束描述 | 验收判据形式 | 证据形式 | 状态 v0.2 / 关联 |
|---|---|---|---|---|---|
| REQ-SHR-04 | CON | pinmux 无冲突（单引脚单一功能） | 引脚表无冲突（公开 DTS/参考） | pinmux 表（proposed） | A* |
| REQ-SHR-05 | CON | 共享文件单一 writer（CR 队列） | CR 记录作者唯一 | CR 队列记录 | A |
| REQ-SHR-12 | CON | 基线变更复验（v0.3: git commit 基线；SDK 树不入库、以 manifest 登记 commit hash） | commit hash + 重建/复验记录 | status.md 基线记录 | A（基线机制已确认: commit `738e8ff`，FACT-USER-07；标签不变） |

### 4.4 初始化顺序

| 需求 ID | 类型 | 约束描述 | 验收判据形式 | 证据形式 | 状态 v0.2 / 关联 |
|---|---|---|---|---|---|
| REQ-SHR-06 | CON | 上电初始化顺序（电源轨→时钟→复位→总线→功能链路） | 时序表每步有来源（ACQ-02）；实测 NOT_RUN | 时序表（proposed） | A*（公开参考假设；实测 NOT_RUN） |
| REQ-SHR-07 | CON | 启动链边界（bootloader/内核职责） | 说明有 SDK 文档来源（ACQ-01） | facts.md 启动链条目 | A*（公开 SDK 文档假设） |

### 4.5 运行时权威源（唯一决策方）

| 需求 ID | 类型 | 约束描述 | 验收判据形式 | 证据形式 | 状态 v0.2 / 关联 |
|---|---|---|---|---|---|
| REQ-SHR-08 | CON | 供电/充电: USB 检测上报，BAT 决策（D-01 默认 A） | UT + code-review | 接口表 + 单测 | A |
| REQ-SHR-09 | CON | 低电保护: 仅 BAT 决策并广播，其它模块订阅 | UT + code-review | 接口表 + 单测 | A |
| REQ-SHR-10 | CON | 温度: BAT 汇总，降级接口在 S2 定稿（D-05 默认 A） | 接口表唯一 owner | 接口表 + UT | A |
| REQ-SHR-13 | CON | LED 只消费状态事件，硬件唯一写者 | code-review | code-review 记录 | A |

> 编号说明: 功耗/吞吐预算由 REQ-CAM-08 与 REQ-WIF-06 承载（两者均 NOT_RUN）；REQ-SHR 编号 01…13 不变。

---

## 5. UNK 登记索引（v0.2 处理）

| UNK ID | 一句话描述 | v0.2 处理 | 新状态 / 去向 |
|---|---|---|---|
| UNK-CAM-01 | sensor 型号/接口/时序 | 转公开参考假设 | A*（ACQ-02；CAM 切片参数来源） |
| UNK-CAM-02 | ISP/VENC 能力上限 | 转公开参考/SDK 假设 | A*（ACQ-01/02） |
| UNK-CAM-03 | 分辨率/帧率/码率/时延目标 | 降级为 proposed | A*（参考典型值） |
| UNK-CAM-04 | 存储/格式/时长 | 按 D-07 默认 | A（A-07） |
| UNK-CAM-05 | CAM 供电/时钟/复位来源 | 转公开参考假设 | A*（ACQ-02） |
| UNK-AUD-01 | codec 型号/接口/通路 | 转公开参考假设 | A*（ACQ-02） |
| UNK-AUD-02 | 音频指标/同步/回声 | 降级为 proposed | A* |
| UNK-AUD-03 | 录放产品形态 | 按 D-08 默认占位 | A（PoC 不验证） |
| UNK-IMU-01 | IMU 型号/总线/中断脚 | 转公开参考假设 | A*（ACQ-02） |
| UNK-IMU-02 | 事件类型/采样率/精度 | 最小占位表 | A*（占位表 proposed） |
| UNK-IMU-03 | 时间戳基准 | 按 A-06 单调时钟 | A |
| UNK-LED-01 | LED 数量/电路/PWM | 转公开参考假设 | A*（ACQ-02） |
| UNK-LED-02 | 状态语义表/优先级 | 最小占位表 + A-10 优先级 | A*（占位表 proposed） |
| UNK-WIF-01 | WiFi 模组/主机接口/驱动 | 转公开参考假设 | A*（ACQ-01/02） |
| UNK-WIF-02 | 配网方式/凭据存储介质 | 不选型；切片用接口占位 | A |
| UNK-WIF-03 | 配网/重连/吞吐/省电指标 | 降级 proposed（吞吐 NOT_RUN） | A* / NOT_RUN |
| UNK-WIF-04 | 媒体协议/客户端 | PoC 不涉及 | OUT（删除） |
| UNK-USB-01 | USB 角色/连接器/功能组合 | PoC 取 device 通用组合占位 | A |
| UNK-USB-02 | VBUS/充电检测与切换电路 | 转公开参考假设 | A*（ACQ-02） |
| UNK-USB-03 | 主机兼容目标 | 删除（NOT_RUN） | OUT（删除） |
| UNK-BAT-01 | 充电 IC/电量计/热敏/电池规格 | 转公开参考假设 | A*（ACQ-02） |
| UNK-BAT-02 | 充电管理归属 | 按 A-03 默认 | A |
| UNK-BAT-03 | 温度门限/低电阈值 | 结构占位（无阈值） | A* / proposed |
| UNK-SHR-01 | 电源轨清单与上下电顺序 | 转公开参考假设 | A*（ACQ-02） |
| UNK-SHR-02 | 时钟树 | 转公开参考假设 | A*（ACQ-01/02） |
| UNK-SHR-03 | pinmux/引脚占用 | 转公开参考假设 | A*（ACQ-01/02） |
| UNK-SHR-04 | 启动链与初始化入口 | 待 ACQ-01 查证 | A*（ACQ-01；B-01） |
| UNK-SYS-01 | 平台/SDK/工具链 | **关闭（v0.4）**: 平台=FACT-USER-01；SDK 来源=网络=FACT-USER-02；双基线已定且已浅克隆（FACT-USER-09；Q-43/Q-44 已答）；工具链随 SDK 下载（Q-03）；v0.4: 最小规格 = 默认（Q-45→P-05）、构建执行环境 = 默认（Q-03 残项→P-06）；manifest commit hash 待 `build-engineer`（B-01，不阻塞 M1-PoC） | **关闭（默认口径；无活跃 UNK）** |
| UNK-SYS-02 | 启动时间/功耗/续航/热目标 | 删除（NOT_RUN） | OUT（删除） |
| UNK-SYS-03 | 法规/认证/产测/序列号 | 删除（OUT） | OUT（删除） |
| UNK-SYS-04 | 人工角色/样机/仪器 | 删除（PoC 不要求） | OUT（删除） |

活跃 UNK 统计: **0 条**（v0.4: UNK-SYS-01 按默认关闭；v0.2/v0.3 时为 1 条）；转为 A/A* 22 条；转为 OUT/删除 8 条（含 UNK-WIF-04、UNK-USB-03、UNK-SYS-02/03/04 与并入 OUT 项）。

---

## 6. 阻塞项清单（v0.2 重切；v0.3 状态刷新）

| 阻塞 ID | v0.2 状态 | 缺失信息 | 阻塞范围 | 阻塞阶段门 | 解锁路径 / 责任方 |
|---|---|---|---|---|---|
| B-01 | **保留（唯一活跃，部分解除）** | v0.3: 双基线已由 `build-engineer` 浅克隆至 `ref/sdk/rv1126/`（FACT-USER-09）；剩余缺口 = manifest（commit hash）未落 `docs/requirements/sdk-baseline-manifest.md`（ACQ-01；Q-43 已答）。v0.4: 构建环境口径已按默认（P-06） | S2 具体源码/驱动引用（UNK-SHR-04、REQ-SHR-07 来源）、S3 构建证据（REQ-SYS 构建相关） | **不阻塞 M1-PoC**；阻塞 M2 具体引用、M3 构建证据 | `build-engineer` 落 manifest → `sdk-explorer` 建 codemap、`build-engineer` 验证构建（按 P-06 默认在本机尝试） |
| B-02 | 解除 | 自有原理图/BOM/电源/时钟/pinmux | 转 A*（公开参考，ACQ-02） | 不阻塞 | 已按 FACT-USER-03 重判 |
| B-03 | 解除 | CAM 器件与目标 | NOT_RUN/A*/OUT 混合（§3.1） | 不阻塞 M1-PoC | ACQ-02 登记来源 |
| B-04 | 解除 | AUD 器件与指标 | NOT_RUN/A*/OUT（§3.2） | 不阻塞 | 同上 |
| B-05 | 解除 | IMU 器件/事件/时基 | A*（最小占位，§3.3） | 不阻塞 | 同上 |
| B-06 | 解除 | LED 电路与语义表 | A*（最小占位表，§3.4） | 不阻塞 | 同上 |
| B-07 | 解除 | WiFi 模组/配网/协议 | NOT_RUN/A（§3.5）；协议删除 | 不阻塞 | ACQ-01/02 |
| B-08 | 解除 | USB 角色/组合/切换电路 | NOT_RUN/A/OUT（§3.6） | 不阻塞 | ACQ-02 |
| B-09 | 解除 | BAT 器件/策略 | A*/NOT_RUN/OUT（§3.7） | 不阻塞 | ACQ-02 |
| B-10 | 解除 | 系统级产品目标 | NOT_RUN/OUT（§3.8）；最小规格 → Q-45 | 不阻塞 | Q-45 按默认已关闭（P-05） |
| B-11 | 删除 | 人工角色/真机/仪器 | PoC 不要求真机与仪器 | 不适用 | — |
| B-12 | 解除 | 范围裁决 D-01…D-12 | 全部按默认/OUT 关闭（§7.6） | 不阻塞 | — |
| B-13 | 解除（v0.3） | 仓库/git 基线 | git 已初始化，基线 commit `738e8ff`，`docs/` + `ref/`（FACT-USER-07） | 不阻塞 | Q-05、Q-42 已答；关闭 |

活跃阻塞: 1 条（B-01，不阻塞 M1-PoC；v0.4 剩余缺口仅 manifest 登记，责任方 `build-engineer`）。PoC 启动后新增阻塞只走 §10.4 的 C1–C8 口径登记。

---

## 7. 开放问题清单（Q-01…Q-46）

### 7.1 约定

- Q-01…Q-36 沿用方案原编号；Q-37…Q-42 为 v0.1 新增；Q-43…Q-46 为 v0.2 预留；v0.3: Q-05、Q-42、Q-43、Q-44、Q-46 已由用户拍板关闭，第二批问答已下发 `docs/requirements/p0-batch2-questionnaire.md`（2 条: Q-45、Q-03 残项）；v0.4: 该 2 条按默认关闭，未决 Q 归零。
- 本版新增 **§7.8 Q 状态总表**（每条 Q 的 v0.2 处理：已答/第二批候选/降级不追问/删除）。§7.2–7.5 保留问题原文与 v0.1 默认处理，供被降级项在真机阶段重启时直接复用。
- 优先级沿用 v0.1 P0/P1/P2；PoC 下不再按旧 P0 全量追问，改为 §7.8 状态表与“v0.4 未决 0 条”。

### 7.2 平台、SDK 与构建（Q-01…Q-06、Q-42）——原文保留

| 编号 | 问题 | 影响 | 无答复默认（v0.1） | 获取途径 | 优先级 | v0.2 |
|---|---|---|---|---|---|---|
| Q-01 | SoC/平台型号与硅版本 | 全部 | 全部 UNK | 用户/原厂资料 | P0 | 已答: RV1126 + Linux（FACT-USER-01）；硅版本降级可选 |
| Q-02 | SDK 名称/版本/路径/内核/驱动 | 全部 | 不引用未核实 API | 用户/SDK | P1 | 已答（v0.3 收口）: 网络下载 + 双基线（FACT-USER-02/09）；commit hash 待 manifest |
| Q-03 | 工具链与构建环境 | 全部 | M3 无 build.log | 用户/构建负责人 | P1 | 已答（v0.4 整题关闭）: 工具链随 SDK 下载；残项按默认（本机构建/失败标 BLOCKED/host gcc 仅单测证据，P-06） |
| Q-04 | 烧录/分区/OTA | 全部 | 无 OTA；分区 UNK | 产品/硬件 | P0 | 已答: 参考下载资料；OTA=OUT |
| Q-05 | 仓库结构/可复用资产/git | 全部 | 沿用 §8.1 提议 | 用户/lead | P0 | 已答（v0.3）: `docs/`+`ref/`、git 已初始化（FACT-USER-07） |
| Q-06 | CI/自动化环境 | S4/S5 | 全人工 | 用户 | P2 | 降级不追问（本地命令证据） |
| Q-42 | git 初始化与基线规则 | 全部 | 文件快照 | lead/用户 | P1 | 已答（v0.3）: git 已初始化，基线 commit `738e8ff`；SDK 树 gitignored、manifest 登记 commit hash |

### 7.3 硬件事实（Q-07…Q-22）——原文保留（PoC 全部降级）

| 编号 | 问题 | 影响 | v0.1 默认 | 获取途径 | 优先级 | v0.2 |
|---|---|---|---|---|---|---|
| Q-07 | 板卡版本/原理图/BOM | 全部 | 引脚/电源 UNK | 硬件 | P0 | 已答（政策）: 以公开参考为准（FACT-USER-03）；v0.3 基线已定 = 双基线（Q-44 已答，FACT-USER-09） |
| Q-08 | 电源轨清单/上下电顺序 | 共享 | UNK-SHR-01 | 原理图/PMIC 手册 | P0 | 降级: 公开参考提取（ACQ-02） |
| Q-09 | 时钟树 | CAM/AUD/IMU/WIF | UNK-SHR-02 | TRM | P1 | 降级: TRM/公开资料（ACQ-01/02） |
| Q-10 | pinmux 来源/引脚占用 | 全部 | UNK-SHR-03 | DTS/pinctrl | P1 | 降级: 公开 DTS/pinctrl（ACQ-01/02） |
| Q-11 | CAM sensor 型号/接口/时序 | CAM | REQ-CAM 保持 B | BOM/datasheet | P0 | 降级: 取参考设计器件 |
| Q-12 | ISP/VENC 能力上限 | CAM | 可行性不可判 | TRM/SDK | P0 | 降级: 公开 TRM/SDK 提取 |
| Q-13 | codec 型号/通路 | AUD | REQ-AUD 保持 B | 原理图/codec 手册 | P0 | 降级: 取参考设计器件 |
| Q-14 | IMU 型号/总线/中断 | IMU | REQ-IMU 保持 B | 原理图/IMU 手册 | P0 | 降级: 取参考设计器件 |
| Q-15 | LED 数量/电路/PWM | LED | REQ-LED 保持 B | 原理图/BOM | P0 | 降级: 取参考设计 |
| Q-16 | WiFi 模组/接口/驱动 | WIF | REQ-WIF 保持 B | 模组规格书 | P0 | 降级: 取参考设计/ACQ-01 |
| Q-17 | 配网方式/凭据介质 | WIF | 仅状态机骨架 | 产品 | P0 | 降级: 不选型；切片用接口占位 |
| Q-18 | USB 角色/连接器/组合 | USB | 最小集占位 | 产品/SoC 能力 | P0 | 降级: device 通用组合占位 |
| Q-19 | VBUS/充电检测与切换电路 | USB/BAT | 接口 UNK | 原理图 | P1 | 降级: 公开参考提取（ACQ-02） |
| Q-20 | BAT IC/电量计/热敏/电池规格 | BAT | REQ-BAT 保持 B | 手册/规格书 | P0 | 降级: 公开参考提取/占位 |
| Q-21 | 低电动作与关机顺序 | BAT/CAM/WIF/LED | 默认顺序，阈值 UNK | 产品 | P0 | 降级: D-09 默认结构（无阈值） |
| Q-22 | 启动链/bootloader/内核修改 | 共享 | 不改 bootloader/内核 | SDK 文档 | P1 | 降级: ACQ-01 后 sdk-explorer 查证 |

### 7.4 产品定义与指标（Q-23…Q-32、Q-37…Q-41）——原文保留（PoC 删除/降级）

| 编号 | 问题 | 影响 | v0.1 默认 | 获取途径 | 优先级 | v0.2 |
|---|---|---|---|---|---|---|
| Q-23 | 相机分辨率/帧率/码率/首帧时延 | CAM | UNK | 产品 | P0 | 删除: 不设承诺；取参考典型值 proposed |
| Q-24 | 录像时长/介质/格式/循环 | CAM/MSC | UNK | 产品 | P0 | 降级: D-07 默认（A-07） |
| Q-25 | 音频参数/同步/回声/形态 | AUD | 不可定 | 产品 | P0 | 降级: D-08 默认占位 |
| Q-26 | IMU 采样/事件/精度/用途 | IMU | 语义表为空 | 产品 | P0 | 降级: 最小占位事件表 |
| Q-27 | LED 状态语义表/优先级 | LED | 语义表留空 | 产品 | P0 | 降级: A-10 基线最小表 |
| Q-28 | WiFi 流程/重连/吞吐/省电 | WIF | 全部 UNK | 产品 | P0 | 降级: 切片不依赖指标 |
| Q-29 | 启动时间/功耗/续航/热 | 系统 | 全部 UNK | 产品/硬件 | P0 | 删除（NOT_RUN）；最小规格→Q-45 |
| Q-30 | 温控降级/低电分级阈值 | BAT/CAM/WIF | UNK | 产品 | P0 | 降级: D-05/D-09 默认结构 |
| Q-31 | 法规/认证/产测/序列号 | S6/制造 | 无产测分支 | 合规/制造 | P1 | 删除（OUT） |
| Q-32 | USB 主机兼容目标 | USB 测试 | 兼容矩阵待定 | 产品 | P1 | 删除（NOT_RUN） |
| Q-37 | 媒体协议/客户端/发现方式/云 | WIF/CAM/USB | UNK | 产品 | P0 | 删除: PoC 不涉及协议 |
| Q-38 | 按键/交互/其他外设 | 系统 | 默认 1 键 | 产品/原理图 | P0 | 降级: PoC 不做交互 |
| Q-39 | 看门狗/自恢复要求 | 系统 | 默认启用策略 | 产品/SoC | P1 | 降级: 按方案默认 |
| Q-40 | 时间基准/RTC/校时 | IMU/CAM/AUD | 单调时钟 | 产品 | P1 | 降级: A-06 默认 |
| Q-41 | 拍照/抓拍 | CAM/存储 | 默认不做 | 产品 | P0 | 删除（OUT） |

### 7.5 协作与人工角色（Q-33…Q-36）——原文保留

| 编号 | 问题 | 影响 | v0.1 默认 | 获取途径 | 优先级 | v0.2 |
|---|---|---|---|---|---|---|
| Q-33 | 签批人与人工操作者 | M 门 | 默认用户本人 | 用户 | P0 | 降级: 默认用户本人（A-16），仅 M1-PoC 签批 |
| Q-34 | 样机数量与仪器 | S4–S6 | 证据 NOT_RUN/BLOCKED | 用户 | P1 | 删除: PoC 无真机/仪器 |
| Q-35 | 是否新增仓库级 agent 配置 | 机制落地 | 沿用全局 | 用户 | P2 | 保留可选（P2），不追问 |
| Q-36 | 文档语言 | 全部工件 | 中文 | 用户 | P2 | 已定默认: 中文 |

### 7.6 待裁决的取舍（D-nn）——v0.2 全部关闭

| 裁决 ID | 议题 | v0.2 处理（即 PoC 默认） | 原关联 Q |
|---|---|---|---|
| D-01 | USB 供电切换与 BAT 边界 | 默认 A: 仅 device 角色下的充电/供电切换 | Q-18、Q-19 |
| D-02 | 充电管理归属 | 默认 A: IC 自主，固件只读状态 | Q-20 |
| D-03 | 配网方式 | 降级: 不选型，切片用接口占位 | Q-17 |
| D-04 | LED 语义表 | 默认: A-10 优先级 + 最小占位语义表（A*） | Q-27 |
| D-05 | 温控降级接口归属 | 默认 A: BAT 广播事件，CAM/WIF/LED 订阅 | Q-30 |
| D-06 | 无真机时门禁处理 | 删除: PoC 不存在真机门禁 | Q-34 |
| D-07 | 录像文件格式与断电恢复 | 默认 A: 分段可播放 + 周期封口（proposed） | Q-24 |
| D-08 | 音频产品形态 | 默认 A: 随录像音轨占位（proposed） | Q-25 |
| D-09 | 低电分级与关机 | 默认结构: 预警广播 + 强制关机两级，无阈值 | Q-21、Q-30 |
| D-10 | OTA 是否在范围 | OUT: 无 OTA | Q-04 |
| D-11 | 媒体协议与客户端 | 删除: PoC 不涉及 | Q-37 |
| D-12 | 拍照是否在范围 | OUT: 不拍照 | Q-41 |

### 7.7 回答回执格式（保留）

```
Q-nn: <答复内容> | 来源: <文档页/路径/裁决人> | 答复人: <姓名/角色> | 日期: <YYYY-MM-DD>
D-nn: 选择 <选项> | 理由: <一句话> | 裁决人: <姓名/角色> | 日期: <YYYY-MM-DD>
```

### 7.8 Q 状态总表（v0.2）

| 编号 | v0.2 状态 | 去向 / 说明 |
|---|---|---|
| Q-01 | 已答 | RV1126 + Linux（FACT-USER-01）；硅版本可选 |
| Q-02 | 已答（v0.3 收口） | 网络下载（FACT-USER-02）；双基线及分支已定（Q-43 已答，FACT-USER-09） |
| Q-03 | 已答（v0.4，按默认） | 工具链随 SDK 下载；构建执行环境按默认（本机构建、失败标 BLOCKED、host gcc 仅单测证据，P-06） |
| Q-04 | 已答 | 参考下载资料（FACT-USER-04）；OTA → OUT |
| Q-05 | 已答（v0.3） | `docs/`+`ref/` 约定；git 已初始化（FACT-USER-07） |
| Q-06 | 降级 | 无 CI；本地命令/日志为证据 |
| Q-07 | 已答（政策） | 公开参考为准（FACT-USER-03）；基线已定（Q-44 已答，FACT-USER-09） |
| Q-08 | 降级 | ACQ-02 提取（A*） |
| Q-09 | 降级 | ACQ-01/02 提取（A*） |
| Q-10 | 降级 | ACQ-01/02 提取（A*） |
| Q-11 | 降级 | 取参考设计器件（A*） |
| Q-12 | 降级 | 公开 TRM/SDK 提取（A*） |
| Q-13 | 降级 | 取参考设计器件（A*） |
| Q-14 | 降级 | 取参考设计器件（A*） |
| Q-15 | 降级 | 取参考设计（A*） |
| Q-16 | 降级 | 取参考设计/ACQ-01（A*） |
| Q-17 | 降级 | 不选型；切片接口占位 |
| Q-18 | 降级 | device 通用组合占位 |
| Q-19 | 降级 | ACQ-02 提取（A*） |
| Q-20 | 降级 | ACQ-02/占位（A*） |
| Q-21 | 降级 | D-09 默认结构 |
| Q-22 | 降级 | ACQ-01 后 sdk-explorer 查证 |
| Q-23 | 删除 | 不设性能承诺；参考典型值 proposed |
| Q-24 | 降级 | D-07 默认（A-07） |
| Q-25 | 降级 | D-08 默认占位 |
| Q-26 | 降级 | 最小占位事件表 |
| Q-27 | 降级 | A-10 基线最小表 |
| Q-28 | 降级 | 切片不依赖指标 |
| Q-29 | 删除/降级 | 最小规格 → Q-45；其余 NOT_RUN |
| Q-30 | 降级 | D-05/D-09 默认 |
| Q-31 | 删除 | OUT（量产/法规） |
| Q-32 | 删除 | NOT_RUN |
| Q-33 | 降级 | 默认用户本人签批 M1-PoC（A-16） |
| Q-34 | 删除 | PoC 无真机/仪器 |
| Q-35 | 保留可选 | P2，不追问 |
| Q-36 | 已定默认 | 中文 |
| Q-37 | 删除 | PoC 不涉及协议 |
| Q-38 | 降级 | PoC 不做交互 |
| Q-39 | 降级 | 方案默认看门狗策略 |
| Q-40 | 降级 | A-06 单调时钟 |
| Q-41 | 删除 | OUT |
| Q-42 | 已答（v0.3） | git 已初始化，基线 commit `738e8ff`；SDK 树不入库、manifest 登记 commit hash（FACT-USER-07） |
| Q-43 | 已答（v0.3） | 双基线: `rockchip-linux/kernel` 分支 `develop-6.1` + `OpenHD/OpenHD-RV1126-OS` 默认分支（FACT-USER-09）；commit hash 待 manifest |
| Q-44 | 已答（v0.3） | 同 Q-43 双基线（FACT-USER-09）；manifest 落 `docs/requirements/sdk-baseline-manifest.md` |
| Q-45 | 已答（v0.4，按默认） | 最小规格来源 = 双基线仓库内可见参考配置（P-05）；proposed，不填无来源数值 |
| Q-46 | 已答（v0.3） | S1–S6 全链，硬件/实测项 NOT_RUN；采用 C1–C8 与 O1–O7（FACT-USER-08） |

**第二批问答（v0.3 已下发 `docs/requirements/p0-batch2-questionnaire.md`，2 条）**: Q-45（PoC 最小规格）、Q-03 残项（构建执行环境）；原 7 条候选中 Q-05、Q-42、Q-43、Q-44、Q-46 已由用户拍板关闭，不重问。**v0.4: 2 条均按默认关闭（Q-45→P-05，Q-03 残项→P-06），问答表回填 v0.2。**

**v0.4 Q 状态统计（46 条）**: 已答 11（Q-01、Q-02、Q-03、Q-04、Q-05、Q-07、Q-42、Q-43、Q-44、Q-45、Q-46）；未决 0；降级 26；删除 7；保留可选 1（Q-35）；已定默认 1（Q-36）。

---

## 8. 开放性区分（PoC 版）

### 8.1 已由用户答复/确认（不再追问）

| 主题 | 结论 | 来源 |
|---|---|---|
| 平台 | RV1126 + Linux | FACT-USER-01 / Q-01 |
| SDK 获取方式 | 网络下载 | FACT-USER-02 / Q-02 |
| 工具链 | 随 SDK 网络下载；构建执行环境按默认（本机构建、失败标 BLOCKED、host gcc 仅单测证据，P-06） | Q-03（已答，按默认） |
| 第二批 | Q-45（最小规格 → P-05）、Q-03 残项（构建环境 → P-06）均按默认关闭（2026-12-27） | `p0-batch2-questionnaire.md` v0.2 |
| 硬件资料 | 公开参考资料为准；无需自有原理图/BOM/手册 | FACT-USER-03 / Q-07 |
| 烧录/分区 | 参考网络资料；无 OTA | FACT-USER-04 / Q-04 |
| 项目性质 | PoC 流程验证；真机/OTA/法规不强制 | FACT-USER-05 |
| 仓库/git 基线 | git 已初始化，首个基线 commit `738e8ff`；目录 `docs/` + `ref/`；`ref/sdk/rv1126/` 被 `.gitignore` 排除，SDK 树不入库，manifest 登记 commit hash | FACT-USER-07 / Q-05、Q-42 |
| PoC 终点 | S1–S6 工件全链；硬件/实测项 `NOT_RUN`；采用 C1–C8 与 O1–O7 | FACT-USER-08 / Q-46 |
| 参考基线 | 双基线: `rockchip-linux/kernel`（`develop-6.1`）+ `OpenHD/OpenHD-RV1126-OS`（默认分支）；manifest 落 `docs/requirements/sdk-baseline-manifest.md`（`build-engineer` 写） | FACT-USER-09 / Q-43、Q-44 |
| 仓库现状 | v0.2 时点: 3 份 docs 文件、非 git、无板卡；v0.3: 已 `git init`（见 FACT-USER-07），仍无板卡/原理图 | FACT-USER-06、FACT-REPO-01 |

### 8.2 第二批已按默认关闭（v0.4，无待确认 Q）

| 编号 | 用户答复 | 生效默认 |
|---|---|---|
| Q-45 | 按默认（用户 2026-12-27） | 规格来源 = 双基线仓库内可见参考配置，proposed；不填无来源数值（P-05） |
| Q-03（残） | 按默认（用户 2026-12-27） | 本机用双基线随附工具链尝试构建；无法构建模块 S3 标 BLOCKED 附解锁路径；host gcc 仅作切片单测证据（P-06） |

当前无待用户确认的 Q；EV-P6 已于 2026-12-27 签批（`Franke`，通过；`docs/requirements/m1-poc-signoff.md`），M1-PoC 通过。`docs/requirements/sdk-baseline-manifest.md` 由 `build-engineer` 落盘，不属用户问答。

### 8.3 仓库内可自行验证（不需用户口答）

**当前可做（纯文档/流程）**: 编号与状态标签自检；REQ→切片→证据映射完整性；矩阵状态合法性（仅 PASS/FAIL/BLOCKED/NOT_RUN/N/A）；PoC 完成判据 C1–C8 核对；观察指标 O1–O7 记录。
**ACQ-01/ACQ-02 入仓后由 agent 自查**: SDK 版本/内核/驱动/目录（`sdk-explorer`）；DTS/pinctrl 引脚与时钟线索（`sdk-explorer`）；公开参考设计电源轨/通路/引脚（`schematic-analyst`）；公开手册时序与能力（`datasheet-researcher`）；构建验证（`build-engineer`）。

---

## 9. 可行性评估与工作量粗估（PoC 版）

### 9.1 可行性表

| 维度 | PoC 判定 | 依赖 | 说明 |
|---|---|---|---|
| 硬件事实 | 可行（A*） | 双基线 manifest（FACT-USER-09） | 公开参考（内核 DTS/板级配置/社区 SDK 镜像）；自有硬件不要求 |
| 驱动/内核 | 可行 | 双基线已浅克隆，manifest 待落 | manifest 后 `sdk-explorer`/`build-engineer` 查证与构建；构建环境见 Q-03 残项 |
| 切片实现 | 可行 | 主机环境 | 7 条切片均以主机可测边界设计（§10.5） |
| 集成/真机 | NOT_RUN | 无真机 | 真机阶段接续 |
| 量产/发布 | OUT | — | 不在 PoC 目标 |

### 9.2 工作量粗估（PoC 口径，proposed，低置信度）

只统计 PoC（S1–S6 工件 + 主机切片/单测），不含真机与量产。基于 A-11/A-12/A-13/A-14 假设。

| 工作包 | 粗估人日（低–高） | 依赖 |
|---|---|---|
| S1 回填与 M1-PoC 工件（本文档 v0.2 + 矩阵计划） | 2–3 | 已完成主体 |
| S2 设计（7 模块 + 共享资源 A* 表） | 8–15 | 双基线 manifest（来源登记） |
| S3 每模块最小切片代码 | 10–18 | 双基线（ACQ-01）+ Q-03 残项（是否需真实 SDK 编译） |
| S4 主机单测 | 5–8 | S3 |
| S5 矩阵/主机故障注入/证据归档 | 3–6 | S4 |
| S6 manifest/notes 草稿 | 2–4 | S5 |
| 流程复盘（O1–O7 统计） | 1–2 | 全链 |
| **合计** | **约 30–60 人日** | 置信度低；不含真机阶段 |

---

## 10. 需求阶段出口证据与 M1-PoC 门禁（进入 S2 前）

### 10.1 PoC 必需物证子集（EV-P1…EV-P6）与原 EV-01…EV-12 的去向

**M1-PoC 必需（6 项）**

| 证据 ID | 物证 | 当前状态 | 关闭/支撑对象 |
|---|---|---|---|
| EV-P1 | 平台与 SDK 路线: RV1126 + Linux；SDK=RV1126 Linux SDK 从网络下载（含 ACQ-01 获取项与入仓位置）；v0.3: 双基线 = `rockchip-linux/kernel`（`develop-6.1`）+ `OpenHD/OpenHD-RV1126-OS`（默认分支）已浅克隆至 `ref/sdk/rv1126/`，commit hash 由 manifest 登记 | **已满足**（FACT-USER-01/02/09；Q-43 已答；manifest 待 `build-engineer`，不阻塞） | 关闭 UNK-SYS-01 的路线部分；B-01 待 manifest |
| EV-P2 | 阶段×模块矩阵跑通计划（§10.3） | **已满足**（已成稿，本次会话复核） | M1-PoC 出口；S2–S6 执行依据 |
| EV-P3 | PoC 完成判据 C1–C8 与观察指标 O1–O7（§10.4），经用户确认 | **已满足**（用户 2026-12-27 拍板采用，FACT-USER-08） | P-04 confirmed |
| EV-P4 | 每模块一条最小可执行切片定义（§10.5，7 条） | **已满足**（已成稿，本次会话复核） | S3 切片与 S4 单测依据 |
| EV-P5 | 目录结构与工作区约定（§10.6；Q-05/Q-42） | **已满足**（用户 2026-12-27 确认；git 已 init，commit `738e8ff`，FACT-USER-07/FACT-REPO-01） | 替代 EV-11；A-13 |
| EV-P6 | M1-PoC 签批记录（签批人、日期、接受默认处理清单） | **已满足**（v0.5: `docs/requirements/m1-poc-signoff.md` §6 已填；签批人 `Franke`，日期 2026-12-27，结论“通过，接受本记录所列默认与假设（含 Q-45/P-05、Q-03/P-06）”） | M1-PoC 出口 |

**原 EV-01…EV-12 去向（PoC 子集 / 可选 / 删除）**

| 原 EV | 内容 | v0.2 归属 |
|---|---|---|
| EV-01 | 产品规格/答复表 | 必需子集已缩小为 PoC 最小规格与参考基线（Q-44/Q-45/Q-46）；量产指标答复删除 |
| EV-02 | SoC + SDK | 必需子集 → EV-P1 + ACQ-01；v0.3: 双基线已定（Q-43 已答），commit hash 待 manifest |
| EV-03 | 构建环境说明 | 可选（ACQ-03；随 ACQ-01；Q-03 残项第二批） |
| EV-04 | 板卡版本/原理图/BOM | 替换为 ACQ-02（公开参考设计，可选入仓） |
| EV-05 | 器件手册 | 可选（ACQ-04 公开手册） |
| EV-06 | 烧录/启动说明 | 可选（参考公开资料，Q-04 已答） |
| EV-07 | 配网方式 | 删除（D-03 降级） |
| EV-08 | LED 状态语义表 | 降级为 A* 最小占位表（§3.4） |
| EV-09 | USB 功能组合 | 删除（device 通用组合占位） |
| EV-10 | 人工角色/样机/仪器 | 删除（PoC 无真机；A-16 默认签批人） |
| EV-11 | 仓库/版本约定 | 必需子集 → EV-P5（v0.3: §10.6 已确认并落位，git commit `738e8ff`，FACT-USER-07） |
| EV-12 | M1 签批 | 必需子集 → EV-P6 |

**可选项清单（v0.4）**: ① ACQ-04 公开器件手册；② 独立 PDF 参考设计投放 `ref/reference-design/`（Q-44 已按双基线答，非必需）；③ 远端构建机（默认本机，P-06）；④ 把 manifest 提交入库（`build-engineer` 落盘后由 lead 安排，非用户问题）。`docs/requirements/sdk-baseline-manifest.md` 由 `build-engineer` 落盘（属 EV-P1/ACQ-01 收尾，缺失不阻塞 M1-PoC）。Q-03 残项与 Q-45 已按默认关闭（P-05/P-06），移出清单。

### 10.2 M1-PoC DoD 核对

| DoD 条目（PoC 版） | 当前状态 | 差距 / 关闭条件 |
|---|---|---|
| 范围与平台事实入档: PoC 范围、RV1126+Linux、公开参考基线 | **满足**（v0.2 变更块 + §1.1；v0.3 双基线已定，FACT-USER-09） | — |
| 每模块 REQ 有状态标签与验证/证据形式，无 B/UNK 悬空 | **满足**（89/89；UNK 0、B 0、NOT_RUN 22、A 56、OUT 10、FACT 1；v0.3 复核不变） | — |
| 阶段×模块矩阵跑通计划存在（§10.3） | **满足** | — |
| PoC 完成判据与观察指标存在（§10.4） | **满足**（v0.3 用户已采用，FACT-USER-08；P-04 confirmed） | — |
| 每模块 1 条最小可执行切片定义（§10.5） | **满足** | manifest 后可补参考参数 |
| 目录/工作区约定（§10.6） | **满足**（v0.3 已确认并落位，FACT-USER-07） | — |
| 未关闭未知项与阻塞项有负责人与解锁路径 | **满足**（v0.4: 活跃 UNK 0；B-01 → manifest，`build-engineer`） | — |
| M1-PoC 人工签批 | **满足**（v0.5: 签批人 `Franke`，2026-12-27，结论通过；EV-P6 已满足） | — |

**M1-PoC 出口结论（v0.5）**: 物证 6 项 EV-P1…EV-P6 全部满足（6/6）；**M1-PoC 通过**（签批人 `Franke`，日期 2026-12-27，结论“通过，接受本记录所列默认与假设（含 Q-45/P-05、Q-03/P-06）”；记录 `docs/requirements/m1-poc-signoff.md`），可进入 S2（由 lead 另行派发）。B-01 剩余缺口为 manifest 登记（双基线已浅克隆），不阻塞 M1-PoC 与 S2 启动；manifest 落位后由 `sdk-explorer` 建 codemap、`build-engineer` 按 P-06 默认在本机验证构建。Q-45、Q-03 残项已按默认关闭（P-05/P-06），无待答 Q。

### 10.3 PoC 阶段×模块矩阵跑通计划（EV-P2）

状态定义: EXECUTE = 本阶段真实执行并产证据；NOT_RUN = 登记不执行（真机/量产项）。

| 模块 | S1 需求 | S2 设计（含高风险审查） | S3 最小切片 | S4 主机单测 | S5 真机实测 | S6 发布工件 | PoC 切片主题（§10.5） |
|---|---|---|---|---|---|---|---|
| CAM | EXECUTE | EXECUTE（hw-reviewer） | EXECUTE | EXECUTE | NOT_RUN | EXECUTE（manifest 草稿） | sensor 初始化序列表生成+校验 |
| AUD | EXECUTE | EXECUTE（hw-reviewer） | EXECUTE | EXECUTE | NOT_RUN | EXECUTE | 增益映射+环形缓冲+录放状态机 |
| IMU | EXECUTE | EXECUTE | EXECUTE | EXECUTE | NOT_RUN | EXECUTE | 事件解析+时间戳+队列溢出 |
| LED | EXECUTE | EXECUTE | EXECUTE | EXECUTE | NOT_RUN | EXECUTE | 纯逻辑状态机 |
| WIF | EXECUTE | EXECUTE（hw-reviewer） | EXECUTE | EXECUTE | NOT_RUN | EXECUTE | 连接检查+退避（重连）+凭据接口 |
| USB | EXECUTE | EXECUTE（hw-reviewer） | EXECUTE | EXECUTE | NOT_RUN | EXECUTE | 插拔检测+供电状态机+描述符校验 |
| BAT | EXECUTE | EXECUTE（hw-reviewer） | EXECUTE | EXECUTE | NOT_RUN | EXECUTE | 充电/电量/温控/低电状态机 |
| 共享/SYS | EXECUTE | EXECUTE（shared-resources A*） | EXECUTE（公共接口/日志） | EXECUTE | NOT_RUN | EXECUTE | 证据/可观测性切片 |

说明:
- S2 高风险触发项（clock/power/reset、ISR/并发、DMA/cache、DTS/pinmux、flash/OTA、时序）中，涉及真机实测的子项标 NOT_RUN；设计审查仍由 `hw-reviewer`（#max）执行（对 A* 来源与假设引用是否合规）。OTA 已 OUT 不触发。
- S3 每个模块至少 1 个产物文件 + 构建或主机编译证据（build.log / host-test log；路径可查）；无法构建的模块必须标 BLOCKED 并写解锁路径，不得伪造。
- S5 矩阵每格只能是 PASS/FAIL/BLOCKED/NOT_RUN/N/A；本 PoC 的 S5 真机格默认 NOT_RUN，主机故障注入格可 PASS/FAIL。
- S6 生成 `docs/release/<poc-version>/manifest.md` + `notes.md` 草稿，NOT_RUN 项透明列出。

### 10.4 PoC 完成判据（C1–C8）与观察指标（O1–O7）

**完成判据（可核对清单；全部满足或用户签署偏离即 PoC 完成 = 流程可行）**

v0.3: C1–C8 与 O1–O7 已由用户 2026-12-27 拍板采用（FACT-USER-08）。

| 编号 | 判据 | 核对方式 |
|---|---|---|
| C1 | 需求阶段: 7 模块 REQ 均有状态标签与验证/证据形式；v0.2 状态表无遗留 B/UNK 悬空（除已登记且有 unlock 路径的） | 本文档 §3.9 + 审计脚本 |
| C2 | 设计阶段: 每模块 `design.md` 章节 + `handoff.md` 工作包存在（按 plan §8.2 模板）；高风险触发模块有 hw-reviewer 审查记录 | 工件存在性 + 审查记录路径 |
| C3 | 代码阶段: 每模块 ≥1 切片文件落盘且构建/主机编译证据存在（build.log 或 host-test log，含退出码）；无法构建者已按 BLOCKED 登记并附解锁路径 | 证据路径存在 + 日志退出码 |
| C4 | 单测阶段: 每模块主机单测日志存在且含 pass/fail 计数；板级项标 NOT_RUN 并附人工步骤 | `docs/evidence/unit/**` 日志计数 |
| C5 | 集成阶段: `matrix.md` 存在，所有格属 {PASS, FAIL, BLOCKED, NOT_RUN, N/A}；至少每模块 1 条主机故障注入记录 | 矩阵文件 + 注入日志 |
| C6 | 发布阶段: `manifest.md` + `notes.md` 草稿生成，NOT_RUN 项与未关闭风险逐条列出、无“已通过”冒名 | 工件审阅 |
| C7 | 追踪链完整: 每条 PoC 切片 REQ 可追到 委托单 → 产物 → 证据 → 矩阵状态；抽检 10 条无断链；全链无编造硬件数值（抽查） | 追踪表 + 抽样记录 |
| C8 | 流程纪律: 无写入越界、无跳过门禁、无把 NOT_RUN/BLOCKED 记为 PASS、无编号体系破坏 | 审计结论 |

**观察指标（衡量“流程可行”的证据，逐阶段记录）**

| 编号 | 指标 | 记录形式 |
|---|---|---|
| O1 | 交接只经仓库工件: 下一阶段能否仅凭工件（无会话记忆）复述任务并执行 | 每阶段交接检查记录（是/否 + 缺项） |
| O2 | 委托单完备率: 允许写入范围 + 出口证据 + 验证方齐备的委托单占比 | 委托单清单统计 |
| O3 | 需求终态率: REQ 中有明确终态（证据/ NOT_RUN / OUT / BLOCKED 附解锁）的占比 | 统计表（目标 100%） |
| O4 | 事实/假设/未知可追踪: 每阶段 FACT/A*/A/UNK/NOT_RUN/OUT 计数变化可解释 | 前后对比表 |
| O5 | 返工率: 需二次修订的工件数量与原因 | 返工记录 |
| O6 | 失败分类与重试遵循策略: 每次失败有分类（transient/recoverable/fatal/empty）与策略变更记录 | failures 记录 |
| O7 | 证据可独立核验: 证据路径存在、日志含计数、无空口“已通过” | 抽检记录 |

### 10.5 每模块最小可执行切片（EV-P4，7 条，全部 proposed）

| 模块 | 最小可执行切片 | 运行边界 | 验证形式 | 依赖 |
|---|---|---|---|---|
| CAM | sensor 初始化序列/参数表生成器 + 校验器（纯数据驱动，不接真硬件） | 主机可测 | UT-CAM（生成/校验/错误注入）；真机项 ST NOT_RUN | ACQ-02 参考序列（v0.3: 来源 = 双基线，manifest 后抽取；缺失则退化为参数表结构校验器） |
| AUD | 增益映射 + 环形缓冲 + 录放状态机（mock codec 接口） | 主机 | UT-AUD（缓冲/增益边界/溢出/状态机） | 无 |
| IMU | 事件解析 + 时间戳打标 + 队列溢出（mock 总线） | 主机 | UT-IMU（解析/溢出/时间戳/ID 校验） | 无 |
| LED | 纯逻辑状态机（状态→行为映射、优先级/抢占/恢复） | 主机 | UT-LED 转换覆盖 100%（含冲突） | 无 |
| WIF | 连接/重连退避状态机 + 凭据存储接口（mock 驱动） | 主机 | UT-WIF（重连退避/安全/恢复出厂） | 无 |
| USB | 插拔检测 + 供电状态机 + 描述符结构校验 | 主机 | UT-USB（插拔注入/状态机/描述符字段） | ACQ-01 双基线（SDK 描述符结构可选，manifest 后） |
| BAT | 充电/电量换算/温控/低电动作状态机（mock charger/gauge） | 主机 | UT-BAT（阈值边界/关机顺序/异常降级） | 无 |

### 10.6 PoC 目录结构（v0.3 已确认并落位；Q-05/Q-42 已答，FACT-USER-07）

```
I:\workspace\02-wifi-camera\                # git 仓库，首个基线 commit 738e8ff
  .gitignore                                # 排除 ref/sdk/rv1126/*，仅保留 .gitkeep
  docs\
    multi-agent-firmware-plan.md            # 机制文档（不改）
    requirements-assessment.md              # 本文档（v0.3）
    requirements\
      p0-batch1-questionnaire.md            # 第一批（已回填，不改）
      p0-batch2-questionnaire.md            # 第二批（v0.2 已按默认回填）
      m1-poc-signoff.md                     # M1-PoC 签批记录（v0.4 新建，v0.5 已签批: Franke / 2026-12-27 / 通过）
      sdk-baseline-manifest.md              # 双基线 commit hash 登记（build-engineer 写；当前尚未落盘）
    requirements\ facts.md / unknowns.md / open-questions.md / intake.md   # M1-PoC 后由 architect 拆分落位
    design\ design.md / shared-resources.md / decisions.md / trace.md / handoff.md
    test\ testplan.md / matrix.md / cases\<模块>.md
    evidence\ build|unit|system|bringup\<date>-<rev>\
    workflow\ status.md / delegations.md / failures.md
    release\<poc-version>\manifest.md / notes.md
  ref\                                      # 下载物根（A-13）
    sdk\rv1126\                             # gitignored（仅 .gitkeep 入库）；SDK 树不入库
      .gitkeep
      rockchip-linux-kernel\                # 官方内核（分支 develop-6.1，浅克隆）
      OpenHD-RV1126-OS\                     # 社区 SDK 镜像（默认分支，浅克隆）
    reference-design\                       # 可选投放位（Q-44 已按双基线答，非必需）
    datasheets\                             # 可选投放位（ACQ-04）
  .opencode\codemap.md                      # sdk-explorer 产物（manifest 落位后生成）
```

- git: 已初始化，首个基线 commit `738e8ff`；后续提交由 lead 安排，本版不执行提交。
- SDK 树: `ref/sdk/rv1126/*` 被 `.gitignore` 排除、不入库；commit hash 由 `docs/requirements/sdk-baseline-manifest.md` 登记（该文件由 `build-engineer` 写，本文档不创建/修改）。
- 上述 `design/`、`test/`、`evidence/`、`workflow/`、`release/` 及 `ref/reference-design/`、`ref/datasheets/` 仍为约定、尚未创建。

---

## 11. 未决与后续动作

1. **M1-PoC 已签批通过（v0.5）**: `docs/requirements/m1-poc-signoff.md` 签批栏已填（`Franke` / 2026-12-27 / 通过）；EV-P6 已满足，EV-P1…EV-P6 = 6/6。下一步 S2 设计由 lead 另行派发，本文档不开启 S2。
2. **第二批问答已按默认关闭（v0.4）**: Q-45 → P-05（规格来源 = 双基线仓库内可见参考配置，proposed）；Q-03 残项 → P-06（本机构建、不可构建标 BLOCKED、host gcc 仅单测证据）。无待答 Q；`docs/requirements/p0-batch2-questionnaire.md` 已回填 v0.2。
3. **manifest 登记（`build-engineer`）**: 双基线已浅克隆至 `ref/sdk/rv1126/`；`docs/requirements/sdk-baseline-manifest.md` 落盘后由 lead 派生 `sdk-explorer`（codemap）、`build-engineer`（构建验证，按 P-06 在本机尝试）、`schematic-analyst`/`datasheet-researcher`（来源抽取，ACQ-02 → 双基线 DTS/板级配置）。
4. **本文档不新增设计内容**: 引脚/寄存器/驱动实现/测试脚本属 S2–S4；真机/量产阶段重启的条目见 §7.8 的降级/删除标注。
