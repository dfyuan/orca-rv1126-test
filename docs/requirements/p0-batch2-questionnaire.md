# P0 第二批问答表: PoC 最小规格 / 构建执行环境（Q-45、Q-03 残项）

- 版本: v0.2（2026-12-27，第二批按默认回填）——与 `docs/requirements-assessment.md` v0.4 一致
- 来源: `docs/requirements-assessment.md` §7（编号沿用，Q 状态见其 §7.8）与 §v0.3 变更块
- 本批仅 2 条: Q-45（PoC 最小规格）、Q-03 残项（构建执行环境）；Q-05、Q-42、Q-43、Q-44、Q-46 已由用户 2026-12-27 拍板关闭，本表不重问
- 用户已确认前提（2026-12-27，FACT-USER-07/08/09）: 仓库已 `git init`（基线 commit `738e8ff`）；目录 `docs/` + `ref/`；`ref/sdk/rv1126/` 存下载的 SDK 且被 `.gitignore` 排除（SDK 树不入库，以 `docs/requirements/sdk-baseline-manifest.md` 登记 commit hash）；双基线 = `rockchip-linux/kernel`（分支 `develop-6.1`）+ `OpenHD/OpenHD-RV1126-OS`（默认分支）；PoC 终点 = S1–S6 全链，硬件/实测项 `NOT_RUN`，采用 C1–C8 与 O1–O7
- 阅读约定: `答:` = 用户答复；`状态:` = 已答（按默认，已关闭）

## 回填结果（v0.2，2026-12-27）

- 用户答复: 本批 2 条均**按默认**（采用各题“无答复时的默认处理”）。
- Q-45 → 默认生效: 最小规格来源 = 双基线仓库内可见参考配置，proposed，不填无来源数值（登记 P-05）。
- Q-03 残项 → 默认生效: 本机用双基线随附工具链尝试构建；无法构建的模块 S3 标 BLOCKED 并写解锁路径；host gcc 仅作切片单测证据，不冒充目标侧构建（登记 P-06）。
- 本批 2 条已关闭，未决 Q 归零；结论并入 `docs/requirements/m1-poc-signoff.md` 签批记录。

## 回填说明

1. 用户答复直接填入各题 `答:`；未答项按各题“无答复时的默认处理”执行，不阻塞 M1-PoC。
2. 两条均不阻塞 M1-PoC 签批；Q-45 影响 A* 条目的规格来源与粒度，Q-03 残项影响 S3 构建证据形式（M3）。
3. 本表不新增 Q 编号，不重问已答项；`sdk-baseline-manifest.md` 由 `build-engineer` 落盘，不属用户问答。

---

## 本批总览

| 序 | 编号 | 主题 | 状态 | 影响 |
|---|---|---|---|---|
| 1 | Q-45 | PoC 最小规格（CPU/内存/存储/外设与器件粒度） | 已答（按默认，已关闭） | A* 规格来源与粒度；默认登记 P-05 |
| 2 | Q-03（残项） | 构建执行环境（在哪跑/是否 Docker/是否需真实编译成功作为证据） | 已答（按默认，已关闭） | S3 构建证据形式（M3）；默认登记 P-06 |

已关闭、不重问: Q-05、Q-42、Q-43、Q-44、Q-46（见 `docs/requirements-assessment.md` §v0.3 变更块）。

---

## 1. Q-45 优先级: P0

- 问题: PoC 的最小规格基线是什么——CPU 核数/主频、内存容量、存储介质与容量、外设组合（sensor、音频 codec、IMU、WiFi 模组、USB 角色、电池与充电/电量计、LED 数量），以及器件粒度（按参考设计整机快照，还是逐器件选型）？
- 为什么问: 是 EV-01 最小规格子集的输入（v0.2 中由 Q-29 收敛而来）；决定 A*/proposed 条目取哪份参考配置、切片参数表与占位粒度，以及 S2 共享资源表（电源轨/时钟/pinmux）的引用范围。不阻塞 M1-PoC。
- 回答格式提示: 规格档位（“双基线仓库内可见配置”或指定某份公开公版/参考设计）+ 逐项: CPU 核数/内存/存储 + 外设清单 + 器件粒度（整机/单器件/仅接口占位）。
- 答: 按默认处理（用户 2026-12-27 确认）。采用默认: 取双基线仓库（`ref/sdk/rv1126/` 下 `rockchip-linux-kernel` develop-6.1、`OpenHD-RV1126-OS` 默认分支）内可见的参考配置作为规格来源，proposed，不填无来源数值；A* 条目的数值位留空待 manifest/来源页抽取。
- 状态: 已答（按默认，已关闭）；登记 P-05（不阻塞 M1-PoC 签批）。
- 无答复时的默认处理: 取双基线仓库（`ref/sdk/rv1126/` 下 `rockchip-linux-kernel` develop-6.1、`OpenHD-RV1126-OS` 默认分支）内可见的参考配置作为规格来源，proposed；不填无来源数值，A* 条目的数值位留空待 manifest/来源页抽取。
- 前置: 依赖 Q-01（已答 RV1126 + Linux）、Q-44（已答双基线）；manifest 落盘（`build-engineer`）。

## 2. Q-03（残项） 优先级: P1

- 问题: PoC 的构建在哪执行（本机 Windows / WSL / ssh 远端 Linux 构建机）、是否使用 Docker/容器、S3 证据是否必须包含一次目标侧真实编译成功（build.log + 退出码 + 产物 hash），还是主机侧编译（host gcc）即可作为切片证据？
- 为什么问: 决定 M3 构建证据能否产出与判据 C3 的满足方式（“构建或主机编译证据”的口径）、S3 每模块“可构建”的定义与 `build-engineer` 委托单；属 UNK-SYS-01 剩余部分。
- 回答格式提示: 执行位置（本机/WSL/远端 ssh 主机 + 访问方式）+ 是否 Docker（是/否/可选）+ 成功定义（目标侧交叉编译 / 主机编译即可 / 两者都要）。
- 答: 已答部分: 工具链随 SDK 从网络下载（FACT-USER-02）；双基线已浅克隆至 `ref/sdk/rv1126/`。
- 答（残项）: 按默认处理（用户 2026-12-27 确认）。采用默认: 在本机用双基线随附工具链尝试构建；无法构建的模块 S3 标 BLOCKED 并写解锁路径；主机编译（host gcc）仅作切片单测证据，不冒充目标侧构建，不伪造 build.log。
- 状态: 已答（按默认，已关闭；Q-03 整题关闭）；登记 P-06（不阻塞 M1-PoC 签批）。
- 无答复时的默认处理: 在本机用双基线随附工具链尝试构建；无法构建的模块 S3 标 BLOCKED 并写解锁路径；主机编译（host gcc）仅作切片单测证据，不冒充目标侧构建，不伪造 build.log。
- 前置: 依赖 Q-02/Q-43（已答双基线）、manifest 落盘（`build-engineer`）。

---

## 附件投放入口（与第一批一致；仅列本批相关）

| 资料类型 | 投放路径（约定） | 放置后由 lead 派生 |
|---|---|---|
| SDK / 内核 / 社区镜像（commit hash 登记） | `docs/requirements/sdk-baseline-manifest.md`（`build-engineer` 写） | `sdk-explorer`（codemap）、`build-engineer`（构建验证） |
| 构建环境说明（Q-03 默认 P-06 采纳后，如需登记） | `ref/sdk/TOOLCHAIN.md` | 不派生 agent；lead/architect 登记 |
| 最小规格来源（Q-45 指定时） | 沿用双基线仓库；如需指定公版资料则 `ref/reference-design/` | `schematic-analyst`/`datasheet-researcher` |

---

本表 v0.2（2026-12-27 按默认回填），与 `docs/requirements-assessment.md` v0.4 一致；两条均已关闭（P-05、P-06），未决 Q 归零；M1-PoC 签批记录草稿见 `docs/requirements/m1-poc-signoff.md`。
