# M3 出口物证清单与 DoD 映射（m3-checklist）· S3 代码完成（PoC）

- 版本: v0.2（2026-12-27，**M3 已签批通过**）；状态: **M3 通过**（签批人 `Franke`，日期 2026-12-27，结论“通过（接受所列保留项）”）——物证 M3-EV-01…M3-EV-12 计 12 项: 已满足 9（01/03/04/05/06/08/10/11/12）、有保留满足 2（02/07，保留项已被接受）、部分满足 1（09 CR-W1 待裁决，已作为保留项接受）；**S4 可派发**（条件见 §5；截至本版 S4 尚未派发、未开跑）
- owner: embedded-architect（#high）；验证方: build-engineer（构建与预筛）/ hw-reviewer（#max，高风险触发 W2/W3，无未关闭 critical/major）+ 人工 M3（plan §7.1）
- 上游: `docs/multi-agent-firmware-plan.md` §2.4（S3 DoD）、§7.1（M3 门槛）、`docs/evidence/build/2026-12-27-{w1,w2,w3}/`、`docs/design/hw-review-w2.md`、`docs/design/hw-review-w3.md`、`handoff.md` v0.10、`trace.md` v0.3、`shared-resources.md` v0.8、`decisions.md` v0.7、`design.md` v0.9、`unknowns.md`
- 口径: NOT_RUN/BLOCKED 不得记为 PASS；本清单只登记“S3 出口物证是否成立”，不代替 reviewer 结论与人工签批；S4（`tests/host/**`）归 test-engineer，S4 未跑（UT 42 条未写）。

## 1. M3 出口物证（M3-EV-01…M3-EV-12）

| 物证 ID | 物证 | 对应 DoD（plan §2.4 S3 / §7.1） | 当前状态 | 位置 / 缺口 |
|---|---|---|---|---|
| M3-EV-01 | 38/38 WP 代码实现（W1 11 + W2 21〔20 WP + WIF-05 文档〕+ W3 6〔CAM-01…05 + WP-S3-DTS-01〕） | §2.4 S3 产出物；§7.1 M3 | 已满足（已实现；单测待 S4） | `handoff.md` §3/§6/§7/§8；`trace.md` §1–§9；git commits `48991a9`…`4b008d2`（本地 `master` 与远端同，最新 `4b008d2`）。缺口: UT 42 条未写未跑（见 M3-EV-11） |
| M3-EV-02 | 干净环境可重复编译（主机切片） | DoD 条 1 | 已满足（PoC 口径）+ 保留 | `docs/evidence/build/2026-12-27-w1/{compile.log,compile-2.log}`（10 对象）、`w2/{compile.log,fu-compile.log,compile-final.log}`（37 对象）、`w3/{compile.log,compile-2.log}`（44 对象）：WSL Ubuntu-24.04 gcc 13.3，`-Werror`（含 `-Wconversion`），各两轮 exit 0 / 0 告警；各 `notes.md` 记命令与版本。保留: 仅 `-c` 编译（无链接/无交叉编译/无 DTB）；对象写 mktemp 后丢弃，证据只归档源码 sha256，**对象产物 hash 未归档** |
| M3-EV-03 | CAM-02 生成→可编译 profile 证据 | DoD 条 1/2 | 已满足 | `docs/evidence/build/2026-12-27-w3/gen-compile.log`: generator exit 0 / `CAM_OK`，57 行 / 3532 字节，sha256 `7f08ec2d…`；生成 C 两轮编译 exit 0 / 0 告警（1 对象/轮）；`src/camera/profiles/ov4689_reference.csv` 数值全 UNK + 来源列，schema version=1 非同产品值 |
| M3-EV-04 | 硬件常量来源 / 无来源字面值=0 核查 | DoD 条 2 | 已满足（hw-reviewer 核查） | `hw-review-w2.md` §3 R-3（全 W2 无无来源字面阈值/时序/退避/超时/采样率；结构常量按 G-W2-8 免登记）；`hw-review-w3.md` DTS-01 行 + 出口（去注释后硬件字面值 0 命中；R-2/R-3 通过）。缺口: 无归档的自动 grep 记录（为 reviewer 实读 + 抽查）；S4 须续查 P-*/UNK 注入语义 |
| M3-EV-05 | 变更文件与委派单写入范围一致 / 无越界写入 | DoD 条 3 | 已满足（注: 模块目录口径） | S3 提交文件全在 `src/**`、`dts/**`、`docs/**`（无 `ref/**`、`tests/**`、`docs/requirements/**` 写入）；`dts/**` 仅 W1b/W3 草稿与注释级修订，无基线树修改。判定: `src/camera/cam_log.h`（`4b008d2` 新增，CAM 复核 minor-1 修复）与 W3 minor 修复跨 WP 触及的同模块文件（`cam_error.*`、`cam_profile.h`、`cam_load.c`、`cam_temp_hook.*`、`cam_seq.h`、`cam_seq_run.c`、`cam_profile_gen.c`）均属 `src/camera/**`——按 `shared-resources.md` §3.1“其余路径所有权不变: `src/<mod>/**` 归 driver-engineer”的模块目录写范围口径，不构成越界；注: 该新文件不在 `handoff.md` §3 单一 WP 的字面文件清单内，建议 `handoff.md` §8 追记（非阻断，不要求签批让步） |
| M3-EV-06 | W2 复核（轮次 1 + delta 轮次 2） | DoD 条 3；§7.1 | 已满足 | `docs/design/hw-review-w2.md`: 轮次 1 Critical 0 / Major 2（F-1、F-2）/ Minor 1 / Nit 1，触发项 7/8（仅 IMU-03 FAIL）；轮次 2（delta，fresh reviewer，commit `3520301`）Critical 0 / Major 0 / Minor 0 / Nit 1，**F-1（队列 seqlock 屏障 + 元数据原子）/ F-2（`mono_clock` ISR 安全，CR-W2-03）/ F-3（IMU/SYS 断言）/ F-4 全部闭环**，出口=“可结清” → **W2 出口=通过**。未闭项（不阻塞）: AUD 侧 F-3 断言 follow-up（`src/audio/aud_types.h`）、S4 并发/交替覆写用例 |
| M3-EV-07 | W3 复核（轮次 1） | DoD 条 3；§7.1 | 已满足（有保留） | `docs/design/hw-review-w3.md`: Critical 0 / Major 0 / Minor 3 / Nit 1；CAM-01…05 = 5/5 PASS（CAM-03 触发项 PASS）；DTS-01 PASS（有保留）；出口=“可过”。3 minor + nit 已修（`4b008d2`：`cam_log.h` 单事件表事件号 1..6 + temp 7/8；known 值拒绝 UNSET 哨兵 + 结构一致性 + 共享来源 helper；`gen-compile.log` 归档），修复后 `w3/compile-2.log` 两轮 exit 0 / 0 告警 / 44 对象。保留: ① 修复后**无 fresh reviewer delta 复核记录**；② DTS-01: dtc/DTB NOT_RUN、CR-W1-01…03 待裁决 |
| M3-EV-08 | FU 状态 | §7.1 | 已满足（已派全闭） | FU-W2-01 / FU-W2-02 / FU-W2-03 全部 done（`handoff.md` §7、`shared-resources.md` §3.3）；**待派 FU = 0**。未闭 follow-up（未派、非阻塞）: AUD 断言（`src/audio/aud_types.h`）；条件 follow-up 2 项（不派，待 UNK-IMU-09） |
| M3-EV-09 | CR 状态 | DoD 条 3 | 部分满足（保留，M3 已接受） | `shared-resources.md` §3.2/§3.3: CR 6 条——CR-W2-01/02/03 已复核通过（可关闭）；**CR-W1-01（PWM 归属）、CR-W1-02（i2c1 多 sensor + IMU/电量计总线）、CR-W1-03（SDIO pinmux + USB `vup-gpios`）待裁决**；DTS 草稿保持 `disabled`/`UNKNOWN` 占位语义，SR-03 占用表仍 UNK-SHR-07 |
| M3-EV-10 | trace.md 映射状态 | DoD 条 2（追踪链） | 已满足 | `trace.md` v0.2: 89/89 REQ 行；CAM/IMU 行已同步“已实现（W2/W3）/待 S4 用例”，W3/P-SYS-02 结论见 §10 汇总；DTS 状态见 `handoff.md` §8（草稿未编 DTB）；UT 42 条编号在册（`docs/test/cases/<模块>.md`、`docs/test/matrix.md` 待 S4） |
| M3-EV-11 | NOT_RUN / OUT 显式登记（未测≠通过） | §7.1 / §7.2 | 已登记（均未计通过） | dtc/DTB **NOT_RUN**（6 份 `dts/rv1126-poc-*.dtsi` 共 323 行，仅文本 + sha256 在 `w3/compile.log`）；S4 `tests/host/**` 不存在、UT 42 条未写未跑；S5 真机 22 条 REQ NOT_RUN；OUT 10 条 REQ；S6 未开始 |
| M3-EV-12 | M3 人工签批记录 | §7.1 M3 | **已满足**（2026-12-27 签批：`Franke`，“通过（接受所列保留项）”） | 本文件 §4 签批栏（已填） |

## 2. S3 DoD 对照（plan §2.4 S3）

| S3 DoD 条目 | 对应物证 | 现状 | 差距 / 关闭条件 |
|---|---|---|---|
| 干净环境可重复构建成功（build.log + 产物 hash 入 `evidence/build/`） | M3-EV-02/03 | 部分满足（M3 2026-12-27 已按保留项接受） | 构建 log + 源码 sha256 已归档（w1/w2/w3）；**对象产物 hash 未归档**；PoC 切片为主机 `-c` 编译（ADR-02/13，无链接/交叉/DTB）→ 以“源码 sha256 + 可复现命令”替代产物 hash（§4 保留项 ①，已接受）；后续如做交叉/链接构建再补 |
| 代码中硬件常量均有来源标注（datasheet/SDK/design 章节）或引用配置项；无来源即不通过 | M3-EV-04 | 满足 | hw-reviewer W2 R-3 / W3 R-2、R-3 通过；S4 续查 P-* 约定与 UNK 注入语义（不得写死取值） |
| 变更文件与委派单写入范围一致，无越界写入；高风险变更 hw-reviewer 通过 | M3-EV-05/06/07 | 满足（保留: W3 delta 未复核，M3 2026-12-27 已接受） | 写入范围满足（M3-EV-05，模块目录口径；`handoff.md` §8 追记 `cam_log.h` 为非阻断建议）；高风险复核满足（W2 delta C0/M0、W3 C0/M0）；W3 minor 修复后无 delta 复核记录 → 列为 §4 保留项 ② 并已被接受 |

## 3. 计数与状态快照（2026-12-27）

- 计数: P 44、UNK 36、A 10、ADR 17（**M3 2026-12-27 通过后 ADR-15…17 由 `proposed` 转 `accepted` → 16 accepted + 1 decided〔ADR-12〕+ 0 proposed**）、WP 38/38 已实现、UT 42（0 已写）、CR 6（3 可关闭、3 待裁决）、FU 待派 0。
- 构建证据最终态: 44 `.c` 对象（`src/common`、`led`、`audio`、`imu`、`wifi`、`usb`、`battery`、`camera`）两轮 exit 0 / 0 告警（`docs/evidence/build/2026-12-27-w3/compile-2.log`）。
- DTS 草稿: 6 份 `dts/rv1126-poc-{led,cam,imu,wif,usb,bat}.dtsi`，323 行（`w3/compile.log` sha256）；未合入基线、不编 DTB（NOT_RUN）。

## 4. M3 签批栏（已填写）

- 签批人: `Franke`（用户本人）
- 日期: 2026-12-27
- 结论（通过 / 附条件通过 / 不通过）: **通过（接受所列保留项）**
- 复核项（build-engineer 构建通过 + hw-reviewer 触发项无未关闭 critical/major + §2 DoD 3 条）: 已满足（构建: `docs/evidence/build/2026-12-27-w3/compile-2.log` 两轮 44 对象 exit 0 / 0 告警；hw-reviewer: W2 轮次 2 delta C0/M0、W3 轮次 1 C0/M0，无未关闭 critical/major；§2 DoD: 条 2 满足，条 1/3 的残余项按下列保留项接受）
- 接受的保留项（已勾选）: ① EV-02 无对象产物 hash（以源码 sha256 + 可复现命令替代）；② EV-07 W3 minor 修复后未做 delta 复核（`4b008d2` 修复 + 修复后两轮编译 44 对象 exit 0 / 0 告警）；③ EV-09 DTS-01 dtc/DTB NOT_RUN + CR-W1-01…03 待裁决（草稿保持占位）；④ AUD 侧 F-3 断言 follow-up（`src/audio/aud_types.h`）+ S4 并发/交替覆写用例（P-IMU-06/P-SYS-02 验收前置）；⑤ ADR-15…17 于 M3 确认（已确认 → `accepted`）

**生效表述（v0.2）**: 上栏已填，D-EV 对应物证 M3-EV-01…12 全部成立（已满足 9 / 有保留满足 2 / 部分满足 1 以保留项接受），**M3 通过（2026-12-27，签批人 `Franke`）**；**S4 可派发**（`tests/host/**` + `docs/test/cases/<模块>.md` + `docs/test/matrix.md`，owner test-engineer，由 lead 派发；M4 由 driver-engineer 复核）。S5 真机项维持 NOT_RUN（不因 M3 通过而改变）；S4 尚未派发/开跑，`tests/host/**` 不存在、UT 42 条未写；保留项 ①–④ 在 S4/S5 执行中持续生效。

## 5. 缺口清单与 S4 派发条件

- 未闭 / 保留项:
  1. 对象产物 hash 未归档（M3-EV-02；PoC 主机 `-c` 切片，对象丢弃）。
  2. `src/camera/cam_log.h` 已按模块目录口径判定不越界（M3-EV-05）；建议 `handoff.md` §8 追记 WP 写入范围（非阻断）。
  3. W3 minor 修复后无 fresh reviewer delta 记录（M3-EV-07）；DTS-01 dtc/DTB NOT_RUN、CR-W1-01…03 待裁决（M3-EV-09）。
  4. AUD 侧 F-3 断言 follow-up（`src/audio/aud_types.h`，未派、非阻塞）。
  5. S4 并发/交替覆写用例（P-IMU-06 / P-SYS-02 验收前置）。
  6. ADR-15…17 已随 M3 2026-12-27 通过转 `accepted`（16 accepted + 1 decided〔ADR-12〕）。〔已关闭〕
  7. 历史文档已同步（2026-12-27 收尾 + M3 签批后）: `design.md` v0.9（L3/§5/§12）、`unknowns.md`、`decisions.md` v0.7（ADR-15…17 转 accepted）、`handoff.md` v0.10 §9、`trace.md` v0.3、`shared-resources.md` v0.8、`m2-checklist.md` L63–65 演进注——FU/CR/W2/W3/M3 旧状态均已改为现状；`hw-review-w2.md` 轮次 1 段保留“条件通过”原文（轮次 2 段为其闭环），`design.md` §12 保留“条件通过（历史）”注记；`m2-checklist.md` L13“待复核”属 M2 已签批行，不改。
- **S4 派发条件表述（已满足 → S4 可派发）**: §4 签批栏已填且 M3 于 2026-12-27 判定通过（build-engineer 构建通过 + hw-reviewer 无未关闭 critical/major）；**S4 可派发**——由 lead 派发 test-engineer，范围 `tests/host/**`、`docs/test/cases/<模块>.md`、`docs/test/matrix.md`（M4 由 driver-engineer 复核）。派发输入 = `trace.md` §10 的 UT 42 条映射 + `handoff.md` §8 W3 遗留 + 本文件 §5 保留项 3–6（对应 §4 保留项 ②–⑤）+ 各模块 `unknowns.md` 开放 UNK（不得写死取值）。当前 `tests/host/**` 不存在、UT 42 条未写未跑，不得记为通过；S5 真机项维持 NOT_RUN，不因 M3 通过而改变。
