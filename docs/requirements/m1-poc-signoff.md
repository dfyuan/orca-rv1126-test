# M1-PoC 签批记录（已签批）

- 阶段门: M1-PoC（S1 需求出口 → 进入 S2 设计）
- 状态: **已签批 — 通过**（签批人 `Franke`，2026-12-27，见 §6）；EV-P6 已满足，出口物证 6/6
- 日期: 2026-12-27
- 起草: `embedded-architect`（#high）；签批人: `Franke`（用户本人，A-16）
- 上游工件: `docs/requirements-assessment.md` v0.5；`docs/requirements/p0-batch1-questionnaire.md` v0.2；`docs/requirements/p0-batch2-questionnaire.md` v0.2；`docs/multi-agent-firmware-plan.md` v0.1（未改）
- 写入范围: 本文件为签批记录（v0.1 草稿 → v0.2 已签批）；仅填 §6 签批栏并刷新状态行，§1–§5 未改；未改 plan、batch1、`sdk-baseline-manifest.md`；未执行 git 提交
- 出口物证: EV-P1…EV-P6 已满足（6/6）；EV-P6 = 本记录（已签批）

## 1. 签批范围

- 项目: WiFi 相机产品固件 · 多 agent 流程验证 PoC（FACT-USER-05）
- 平台: RV1126 + Linux（FACT-USER-01）
- PoC 终点: 走完 S1–S6 全链工件与证据；硬件/实测项标 `NOT_RUN`（FACT-USER-08）
- 完成判据: `assessment` §10.4 的 C1–C8 全部满足或经用户签署偏离；观察指标 O1–O7 逐阶段记录
- 矩阵依据: `assessment` §10.3（7 模块 × S1–S6，S5 真机列 NOT_RUN）
- 不在签批范围: 真机实测、OTA、法规/认证、量产门禁（NOT_RUN / OUT）；S2 起的设计内容

## 2. 已确认事实与决定清单（不再追问）

| 编号 | 事项 | 状态 |
|---|---|---|
| FACT-USER-01…05 | 平台 RV1126 + Linux；SDK/工具链网络下载；硬件以公开参考为准；烧录/分区参考网络资料、无 OTA；PoC 流程验证 | 用户确认 2026-12-27 |
| 拍板① FACT-USER-07 | 仓库已 `git init`（基线 commit `738e8ff`）；目录 `docs/` + `ref/`；`ref/sdk/rv1126/` 被 `.gitignore` 排除，SDK 树不入库，以 manifest 登记 commit hash（`docs/requirements/sdk-baseline-manifest.md`，`build-engineer` 写） | 用户确认 2026-12-27 |
| 拍板② FACT-USER-08 | PoC 终点 = S1–S6 全链，硬件/实测项 `NOT_RUN`；采用 C1–C8 与 O1–O7（P-04 confirmed） | 用户确认 2026-12-27 |
| 拍板③ FACT-USER-09 | 参考基线 = 官方内核 + 社区 SDK 镜像双基线: `rockchip-linux/kernel`（`develop-6.1`）+ `OpenHD/OpenHD-RV1126-OS`（默认分支）；`build-engineer` 浅克隆 | 用户确认 2026-12-27 |
| Q-45 | 按默认: 最小规格来源 = 双基线仓库内可见参考配置，proposed，不填无来源数值 | 按默认，已关闭（P-05） |
| Q-03 残项 | 按默认: 本机用双基线随附工具链尝试构建；不可构建模块 S3 标 BLOCKED 附解锁路径；host gcc 仅作切片单测证据，不冒充目标侧构建 | 按默认，已关闭（P-06） |
| Q-05、Q-42、Q-43、Q-44、Q-46、Q-02 | 目录/git 基线、双基线来源、PoC 终点等已答 | 已关闭 |
| 第一批降级/删除项 | Q-06、Q-08…Q-22 等降级为 A*；Q-23…Q-41 中产品指标/法规/交互删除或降级 | 见 `assessment` §7.8 |

**Q 状态（v0.4）**: 46 条中已答 11、未决 0、降级 26、删除 7、保留可选 1（Q-35）、已定默认 1（Q-36）。

## 3. 已接受的默认与假设

- 状态标签口径: FACT / A / A*（公开参考假设，proposed）/ NOT_RUN / OUT（`assessment` §1.2）。
- REQ 计数（89 条，v0.4 复核不变）: FACT 1、A 56（A* 15 + A 41）、NOT_RUN 22、OUT 10、UNK 0、B 0。
- 决策默认 D-01…D-12 全部关闭: D-01 device 角色下 USB 供电切换；D-02 充电 IC 自主、固件只读状态（A-03）；D-03 配网不选型、接口占位；D-04 LED 语义表 = A-10 优先级 + 最小占位表；D-05 BAT 广播温控事件；D-06 无真机门禁；D-07 录像分段可播放 + 周期封口（A-07）；D-08 随录像音轨占位；D-09 低电两级（预警广播 + 强制关机，无阈值）；D-10 无 OTA；D-11 媒体协议不在 PoC；D-12 不拍照。
- A-03 充电 IC 自主；A-07 录像格式默认；A-08 不改 bootloader/内核；A-10 LED 优先级基线；A-15 未覆盖硬件事实以 UNK/A* 占位、不伪造；A-16 签批人默认用户本人；A-11/A-12/A-13/A-14 已确认（v0.3）。
- P-04 confirmed（C1–C8 / O1–O7）；P-05（Q-45 默认，规格来源 = 双基线仓库可见参考配置）；P-06（Q-03 默认，本机构建与证据口径）。
- 最小可执行切片 7 条（`assessment` §10.5）全部按 proposed 推进；主机可测项执行，真机项 NOT_RUN。
- A* 15 条（公开参考假设，proposed）: REQ-CAM-02、CAM-06、AUD-02、AUD-05、IMU-01、IMU-02、LED-01、LED-06、BAT-01、BAT-03、SHR-02、SHR-03、SHR-04、SHR-06、SHR-07；来源待 manifest 后抽取登记，未登记前不写入无来源数值。

## 4. 显式 NOT_RUN 与 OUT 清单

**NOT_RUN（22 条；需求保留在册，PoC 不验证，不等于通过也不等于失败）**
- CAM: REQ-CAM-01、REQ-CAM-03、REQ-CAM-04、REQ-CAM-05、REQ-CAM-08
- AUD: REQ-AUD-01、REQ-AUD-03
- WIF: REQ-WIF-01、REQ-WIF-03、REQ-WIF-05、REQ-WIF-06
- USB: REQ-USB-01、REQ-USB-02、REQ-USB-03、REQ-USB-05、REQ-USB-07、REQ-USB-08
- BAT: REQ-BAT-06
- SYS: REQ-SYS-01、REQ-SYS-02、REQ-SYS-03、REQ-SYS-04
- 另: 状态为 A* 的 REQ-CAM-06、REQ-SHR-06 等条目中的实测部分标 NOT_RUN；矩阵 S5 真机列全部 NOT_RUN。

**OUT（10 条；PoC 范围外，真机/量产阶段重启需重新评估）**
- REQ-CAM-12（拍照）、REQ-AUD-04（播放/提示音）、REQ-IMU-05（待机唤醒）、REQ-WIF-10（法规 SKU）、REQ-USB-09（VID/PID/序列号）、REQ-USB-10（量产调试门禁）、REQ-BAT-07（运输模式/出厂电量）、REQ-SYS-07（OTA）、REQ-SYS-08（量产安全门禁）、REQ-SYS-11（产测模式）

## 5. 已知开放项（不阻塞 M1-PoC）

| 编号 | 内容 | 状态 / 责任 |
|---|---|---|
| B-01（唯一活跃阻塞） | `docs/requirements/sdk-baseline-manifest.md` 未落盘（双基线 commit hash 未登记；`ref/sdk/rv1126/` 下两个克隆目录已存在） | 待 `build-engineer` 落 manifest；阻塞 M2 具体源码引用与 M3 构建证据，不阻塞 M1-PoC |
| Q-45（按默认） | 最小规格 = 双基线仓库内可见参考配置（P-05）；数值待 manifest/来源抽取后登记 | 默认生效；不阻塞 |
| Q-03 残项（按默认） | 本机构建环境（P-06）；工具链可用性与是否可交叉编译待 manifest 后实测 | 默认生效；不阻塞 |
| 后续阶段工件 | S2 设计（含 `hw-reviewer` 审查）、S3 切片/构建证据、S4 单测、S5 矩阵、S6 manifest/notes 尚未产出 | 签批后按 `assessment` §10.3/§10.4 执行 |

## 6. 签批栏（已填写）

- 签批人: `Franke`（用户本人，A-16）
- 日期: 2026-12-27
- 结论（通过 / 附条件通过 / 不通过）: 通过，接受本记录所列默认与假设（含按默认项 Q-45/P-05、Q-03/P-06）
- 接受默认处理清单: [x] 已阅 `assessment` v0.4 §7.8 与 §10.1 可选项清单；[x] 接受 P-05、P-06；[x] 接受 NOT_RUN 22 条与 OUT 10 条
- 备注: 无

**签批后生效条件表述**: 用户填写上栏签批人/日期/结论后，EV-P6 即满足（M1-PoC 出口物证 6/6），M1-PoC 置为“通过”，可进入 S2 设计（按 `assessment` §10.3 矩阵执行，高风险模块由 `hw-reviewer` 审查）。签批栏未填前，M1-PoC 状态保持“待签批”，不得记为通过；EV-P6 未满足前不得宣称 M1-PoC 通过。

---

本记录 v0.2（2026-12-27 已签批），与 `docs/requirements-assessment.md` v0.5 一致；签批栏已填: `Franke` / 2026-12-27 / 通过。
