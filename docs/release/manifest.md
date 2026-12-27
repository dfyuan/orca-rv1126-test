# 发布清单（PoC-0.1）· docs/release/manifest

- 版本标识: **PoC-0.1**（2026-12-27）；工件类型: **S6 发布门禁 PoC 工件（草稿；非量产发布；v0.2 M6 签批同步）**；owner: embedded-architect（#high）；签批: **M6 于 2026-12-27 签批（`Franke`，通过（仅代表 PoC 流程验证发布门禁通过，不代表可量产发布））**（`docs/design/m6-checklist.md` v0.2）
- 上游: `docs/multi-agent-firmware-plan.md` §7.2（发布门禁）、§8.2（发布清单模板）；`docs/requirements-assessment.md` §10.4（C6）；`docs/design/m5-checklist.md` v0.2；`docs/release/release-notes.md`；`docs/release/not-run-register.md`
- 口径: 本清单记录 PoC-0.1 可交付的**代码切片/文档/测试/证据/复核记录/门清单链**与 hash；**无固件镜像、无 DTB、无烧录包**（NOT_RUN，见 `not-run-register.md`）；**未测项不得记为 PASS**；本版本**不得作为量产发布**。
- 写入范围: 仅 `docs/release/**`、`docs/design/m6-checklist.md` + 同步 `docs/design/**`、`docs/integration/**`；未改 `src/**`、`tests/**`、`docs/evidence/**`、`hw-review*.md`；本轮未提交 git。

## 1. 版本标识与 commit 记录链

- **PoC-0.1**；代码/证据基线 = 当前 HEAD **`4b36f02`**（`test(s5): 主机侧故障注入 8/8（129 checks）+ 集成执行记录与 S5 证据`，2026-12-27 18:52:35 +0800）。
- 本轮（M5 签批 v0.2 同步 + S6 发布工件）已作为 S6 文档提交 `952dfc9`（NR-30 结清）；本清单 §1 以该 commit 为文档基线（文档 sha256 见 §4，若后续编辑则以新值重算）。
- **commit 链（21 提交，`738e8ff` → `683cdf8`）**:
  1. `738e8ff` 初始基线（多 agent 方案 v0.1 + 需求评估 + P0 问答）
  2. `ff27495` SDK 基线来源与 commit hash 登记（roll-in）
  3. `dbdabba` M1-PoC 签批通过并收口需求评估 v0.5
  4. `1336a87` S2 PoC 设计、两轮复核与 M2 签批通过
  5. `48991a9` S3 W1 SYS-01 + LED-01..03 公共层与 LED 状态机（build 证据 w1）
  6. `fd35ce9` S3 W1 实现裁定 G-LED-1..3（P-LED-05..08）
  7. `c4bb268` S3 W1b FU-LED-01 + SYS-02 + 6 份 DTS 草稿（compile-2 证据）
  8. `0ee006c` W1 同步（P-LED-05/08、CR-W1-01..03 登记）
  9. `8bbe817` S3 W2 AUD/IMU/WIFI/USB/BAT 模块链与 w2 编译证据
  10. `1819246` W2 缺口裁定 G-W2-1..8（P +13 → 42、ADR-15..17、FU/CR）
  11. `6e2834d` FU-W2-01 `power_evt` 契约 + FU-W2-02 `COMMON_ERR_IO`
  12. `3520301` FU-W2-03 IMU 并发收口（seqlock + ISR 安全 mono_clock）
  13. `145b1b2` S3 W3 CAM-01..05 全链 + WP-S3-DTS-01 汇总（w3 证据）
  14. `4b008d2` CAM 复核 minor 修复 + W2/W3 复核记录与 w3 证据
  15. `fafb415` S3 出口结清（W2/W3 出口通过、CR-W2-03 关闭）+ M3 门清单
  16. `e60cc06` S4 `tests/host` 42 UT + UT-IMU-04 高水位修复 + AUD lock-free 断言 + S4 证据
  17. `5a16c4c` M3 签批同步（M3 通过、ADR-15/16/17 accepted）
  18. `c666c8d` M4 签批（通过，接受保留项）+ S5 集成骨架（plan/matrix）
  19. `4b36f02` S5 主机侧故障注入 8/8（129 checks）+ 集成执行记录 + S5 证据
  20. `952dfc9` docs(release): M5 签批（附条件通过）与 S6 发布门禁工件（release-notes / manifest / not-run-register / m6-checklist）
  21. `683cdf8` docs(release): M6 签批（PoC 限定通过）与发布文档状态一致化
- 本轮（S6 文档提交 `952dfc9`）变更: M5 签批 `m5-checklist.md` v0.2；同步 `docs/integration/{matrix,plan}.md`、`docs/design/{handoff,trace,shared-resources,design,decisions}.md`；新增 `docs/release/{release-notes,manifest,not-run-register}.md`、`docs/design/m6-checklist.md`。
- **S6 文档提交 = `952dfc9`**（manifest 登记本身随本文件后续提交）。

## 2. 基线（SDK / 工具链 / 环境）

| 项 | 值 | 来源 / 说明 |
|---|---|---|
| SDK 参考基线 | **K** = `rockchip-linux/kernel` @ `77168c8d5ab82399f65a80e9f807b50ba37cf483`（`develop-6.1`，2026-07-29，浅克隆）；**O** = `OpenHD/OpenHD-RV1126-OS` @ `978fc46d9f0e8a41af857021f01fb5bec2c9fa28`（`main`，2025-04-22，浅克隆） | `docs/requirements/sdk-baseline-manifest.md` v0.1；`ref/sdk/rv1126/*` 被 `.gitignore` 排除、**不入库**（仅登记 commit hash）；未用于交叉/内核构建（PoC 主机切片，ADR-02/13）；官方整包 SDK 未找到（未核实点） |
| 构建/测试环境 | WSL Ubuntu 24.04.5 LTS（kernel 6.18.58.1-microsoft-standard-WSL2），gcc 13.3.0 | `docs/evidence/test/2026-12-27-s4/run.log`、`docs/evidence/build/2026-12-27-w*/notes.md` |
| 编译选项 | `-std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -pthread`；另有一轮追加 `-Wconversion` | `tests/host/Makefile`（43 行）；`w3/compile.log` 两轮汇总 |
| 依赖 | 仅 libc + pthread（`tests/host`）；无第三方库；CAM 生成器为纯 C11 | `tests/host/Makefile` |
| 目标产物 | **无**（无交叉编译/链接/镜像/DTB） | NOT_RUN：`not-run-register.md` NR-01/02 |
| 配置副本 | `dts/rv1126-poc-*.dtsi` 6 份草稿（323 行）+ `src/camera/profiles/ov4689_reference.csv`（样例，数值全 UNK）；内核 `defconfig` 未改 | `w3/compile.log`；`docs/design/notes/wif-bcmdhd-config.md`（仅建议） |

## 3. 交付物清单

### 3.1 代码（`src/**`，70 文件 / 10049 行；44 个 `.c` 对象参与编译）

| 模块 | 路径 | 文件数 | 行数 | 聚合 sha256（按路径排序 `sha256␠␠path\n`） | 说明 |
|---|---|---|---|---|---|
| 共享/SYS | `src/common/**` | 13 | 781 | `7fb5ce9c1ea6b0b4d3105ce0336e29e13667e6dc384a0d26234ca112454b0977` | 类型/日志/时基/注入/watchdog/power_evt/sys_init_order 占位 |
| LED | `src/led/**` | 5 | 754 | `a38e7f25e49fc92cfb2bb52444b27de421a85d1c6d13834a2d041ea56bbfe02b` | 状态机/policy/sink/mock |
| AUD | `src/audio/**` | 8 | 1481 | `c3fa0bf9b510e62924fc50bddff38c40501966c7e54e56d0643fcf2aa3bc5946` | 增益映射/环形缓冲/状态机/mock |
| IMU | `src/imu/**` | 7 | 1074 | `7ae5fe6a989059414525997935690b5c0e61c9441b6e7f55cce644edb26dbeba` | 解析/事件/队列+seqlock/ISR/探测/mock |
| WIF | `src/wifi/**` | 11 | 1462 | `38d396ef56a32ca5ffd5ef2ec72e8f93a53ef5bdbc4be677257d615911385c27` | 连接/退避/凭据/配网/derate/mock |
| USB | `src/usb/**` | 5 | 899 | `437cb418253136ae195c754be3c77f88d7f0e72e2fba6a796c9a390eaf5a054b` | 插拔去抖/描述符/供电边界 |
| BAT | `src/battery/**` | 7 | 1629 | `66399d7e904884036127636f19c996bd9462a637345c0c0e5649014e7bd13ec9` | 充电/电量/温控/低电/mock |
| CAM | `src/camera/**` | 14 | 1969 | `289b674a81ba79b4b6fcc16d97ccea9ac9503accdcde749cf050523d79b09712` | profile 生成/加载/顺序/执行器/HAL mock/温度 hook/CSV |
| **合计** | `src/**` | **70** | **10049** | `44149cc486366ea2daea71c4b7bcefd250a1e577b7a2d610b9463bed9622d52d` | 无 `src/**` 变更于 S5（`4b36f02`） |

### 3.2 DTS 草稿（`dts/**`，6 文件 / 323 行；仅文本，dtc/DTB **NOT_RUN**）

- 文件: `dts/rv1126-poc-{led,cam,imu,wif,usb,bat}.dtsi`；聚合 sha256 `bd5b2b13fa39cada1166406e576cb010ea384cbc2aa4f2bbff334e47d8129077`；逐文件 sha256 见 `docs/evidence/build/2026-12-27-w3/compile.log`。
- **未编 dtc/DTB、未合入基线**；CR-W1-01…03 待裁决（`not-run-register.md` NR-01、NR-12…14）。

### 3.3 测试（`tests/host/**`，14 文件 / 6239 行；`build/` 生成物不入库）

- 文件: `Makefile`、`run.sh`、`harness.c`、`test_harness.h`、`test_main.c`、`test_{sys,led,audio,imu,wifi,usb,battery,camera}.c`（13，S4）+ `fault_inj_main.c`（700 行，S5）；`tests/host` 聚合 sha256 `964ce266d9d882c15cc22a6d47f5bd7264f2ee8957af7435620ad9aa4b3a3e9c`。
- 入口: `cd tests/host && make clean && make run`（42 UT）；`make fault_inj`（8 模块 HFI）；per-file sha256 见 `docs/evidence/test/2026-12-27-s5/notes.md` L34–46 与 `docs/evidence/test/2026-12-27-s4/run.log` §4。
- 关键文件 sha256: `tests/host/fault_inj_main.c` `5eeff644e2bcd5e1f8dd6155b2804358752932e8b4579e6043b10651cb86d505`；`tests/host/Makefile` `ef7fc228dec8a34d0329f08e8a4ea9185b8568050dca8b1f227ec3a03e1e9c9b`。
- `docs/test/**`（`cases/<模块>.md`、`matrix.md`）**缺失**（M4 保留项①已接受；NR-19）。

### 3.4 文档

| 类别 | 路径（版本） |
|---|---|
| 机制/需求 | `docs/multi-agent-firmware-plan.md` v0.1；`docs/requirements-assessment.md` v0.5；`docs/requirements/p0-batch{1,2}-questionnaire.md`；`docs/requirements/sdk-baseline-manifest.md` v0.1；`docs/requirements/m1-poc-signoff.md` v0.2（已签） |
| 设计 | `docs/design/design.md` v0.11；`shared-resources.md` v1.0；`decisions.md` v0.9；`unknowns.md` v0.2；`trace.md` v0.5；`handoff.md` v0.12；`notes/wif-bcmdhd-config.md`；`hw-review.md`、`hw-review-w2.md`、`hw-review-w3.md` |
| 集成 | `docs/integration/plan.md` v0.2；`matrix.md` v0.2；`record.md` v0.1（81 行） |
| 发布（本轮新增） | `docs/release/release-notes.md` v0.1；`docs/release/manifest.md` v0.1（本文件）；`docs/release/not-run-register.md` v0.1 |
| 门清单链 | `docs/design/m2-checklist.md`（已签）；`m3-checklist.md` v0.2（已签）；`m4-checklist.md` v0.2（已签）；`m5-checklist.md` v0.2（已签，附条件）；`m6-checklist.md` v0.2（**已签：`Franke` / 2026-12-27 / 通过（PoC 限定）**） |

### 3.5 证据（`docs/evidence/**`，22 文件；sha256 见 §4）

- 构建: `docs/evidence/build/2026-12-27-w1/`（`compile.log`、`compile-2.log`、`notes.md`）、`2026-12-27-w2/`（`compile.log`、`fu-compile.log`、`compile-final.log`、`notes.md`）、`2026-12-27-w3/`（`compile.log`、`compile-2.log`、`gen-compile.log`、`notes.md`）。
- 单测: `docs/evidence/test/2026-12-27-s4/`（`run.log` 89 行、`notes.md` 10 行）。
- 集成/HFI: `docs/evidence/test/2026-12-27-s5/`（`notes.md` 46 行、`run.log` 58 行、`fault_inj_all.log` 61 行、8 份 `fault_inj_<mod>.log` = 11 文件）。

### 3.6 复核记录与缺口

- 已归档: `docs/design/hw-review.md`（S2 范围收紧轮，C0/M0/Minor2）；`docs/design/hw-review-w2.md`（W2 轮次 1 条件通过 → 轮次 2 delta 可结清，C0/M0/Minor0/Nit1）；`docs/design/hw-review-w3.md`（W3 轮次 1，C0/M0/Minor3/Nit1，CAM 5/5 PASS、DTS-01 PASS 有保留）。
- 缺口（已接受）: 无 S4 driver-engineer 独立复核（M4-EV-12 未满足已接受）；无 S5 hw-reviewer 集成复核（M5-EV-10 未满足已接受）；W3 修复后无 delta 复核；S6 test-engineer 审计/hw-reviewer 安全电源审阅未单独派发。

### 3.7 门清单链 / CR 链

- 门清单: M1-PoC（`m1-poc-signoff.md`，`Franke` / 2026-12-27 / 通过）→ M2（`m2-checklist.md`，已签）→ M3（`m3-checklist.md` v0.2，`Franke` / 通过，接受保留项）→ M4（`m4-checklist.md` v0.2，`Franke` / 通过，接受保留项，EV-12 未满足已接受）→ M5（`m5-checklist.md` v0.2，`Franke` / 2026-12-27 / **附条件通过**，EV-04/10 未满足已接受/waiver）→ **M6（`m6-checklist.md` v0.2，`Franke` / 2026-12-27 / 通过（仅代表 PoC 流程验证发布门禁通过，不代表可量产发布），接受 §4 所列保留与未满足项）**。
- CR: CR-W2-01/02/03 已复核通过（已关闭）；CR-W1-01/02/03 待裁决（M5 接受为阻塞 NOT_RUN；NR-12…14）。

## 4. 产物 sha256（关键工件；2026-12-27 定稿时）

### 4.1 源码聚合（算法: 对排序后的 `sha256␠␠path` 行按 LF 连接后取 sha256）

| 范围 | 聚合 sha256 |
|---|---|
| `src/**`（70 文件） | `44149cc486366ea2daea71c4b7bcefd250a1e577b7a2d610b9463bed9622d52d` |
| `dts/**`（6 文件） | `bd5b2b13fa39cada1166406e576cb010ea384cbc2aa4f2bbff334e47d8129077` |
| `tests/host/**`（14 文件，不含 `build/`） | `964ce266d9d882c15cc22a6d47f5bd7264f2ee8957af7435620ad9aa4b3a3e9c` |

（分模块聚合见 §3.1；`tests/host` 逐文件 sha256 见 `docs/evidence/test/2026-12-27-s5/notes.md`。）

### 4.2 证据日志（sha256）

| 文件 | 行数 | sha256 |
|---|---|---|
| `docs/evidence/test/2026-12-27-s4/run.log` | 89 | `e334d56b9c95eaaeb51458e25cb24b5a2302227360f3f1a1462d8bab1dfd3fc3` |
| `docs/evidence/test/2026-12-27-s4/notes.md` | 10 | `41ef69843d2599b0010737dd6632d852ed14d2182e9796bd78b9cae0377fab04` |
| `docs/evidence/test/2026-12-27-s5/run.log` | 58 | `f3feee8891838e280b9acbd0b545d9796a21bd11671dbd0d52f17752c79571c4` |
| `docs/evidence/test/2026-12-27-s5/fault_inj_all.log` | 61 | `4b215820bfda517183e5f040c1ab9fcd7bbd8aed086293b365f5864c26c16a58` |
| `docs/evidence/test/2026-12-27-s5/notes.md` | 46 | `1095de1e5e72d5b9b9e6a60aa95dd67d52a3293ddf0fb15c766981e851d97bb7` |
| `docs/evidence/build/2026-12-27-w1/compile.log` | 63 | `38896297f8b5c24f2f895559ceedf9caee294c8ac044d1ed618bc607f22ca89a` |
| `docs/evidence/build/2026-12-27-w1/compile-2.log` | 54 | `eb7f89bd463db3dbb5a98c631f6a6ece102bce878f6f20235d8086acf614c32b` |
| `docs/evidence/build/2026-12-27-w1/notes.md` | 35 | `0275d2e9a7ec8106e1e08662486eb61ccb6b4227da93c896c65e5b6fbc13bdd1` |
| `docs/evidence/build/2026-12-27-w2/compile.log` | 149 | `3d7b4d8b7cebbe90eb356dcc4d41c14b679a971327bf0f174fa5a3a77b040c62` |
| `docs/evidence/build/2026-12-27-w2/fu-compile.log` | 76 | `66a1011c825f1f81045d0597159981b1548f0f7ce0c3999e5137ab0391482916` |
| `docs/evidence/build/2026-12-27-w2/compile-final.log` | 46 | `581998a791c9f2e2179fde6fbc4915f63071192def1ea86b8bb69ff8ee58c08a` |
| `docs/evidence/build/2026-12-27-w2/notes.md` | 11 | `df32358d55a72dc907354bd2a5d4ac69e17f84bcf76c5a8ce4f729c4745dcea4` |
| `docs/evidence/build/2026-12-27-w3/compile.log` | 140 | `cc2f9ea38a7b4f412406af9f53125e745aa9423dd1bec5593aadd4ed60afa80d` |
| `docs/evidence/build/2026-12-27-w3/compile-2.log` | 33 | `1b2397135a33a47967968362eb8e501069739dcdbe858d6da589e88d79eff2ed` |
| `docs/evidence/build/2026-12-27-w3/gen-compile.log` | 92 | `fe6f8ac633fc8c9172b0e0a3714c380ef88f22cf649fe80b8703cd0485d9b381` |
| `docs/evidence/build/2026-12-27-w3/notes.md` | 12 | `67e3718ec37d3a185f5ee458150f61a5e6ae5b2941556dbf85da23b844d66c0f` |

- S5 逐模块日志 sha256（16–19 行/份）: `fault_inj_sys.log`（16 行）`ea3c648de3c72de983691a5c1177bf2113dbb0b0f940e171044c8fa3ba7b40c3`；`fault_inj_led.log`（16 行）`7f624281faffd016efbc2c11246ee4efe8089ac0735c58cbf2194f9a1419ae87`；`fault_inj_cam.log`（18 行）`27f126183b01eb5250b24e110198e93aca36d4b79320fc9c39c46ae6d2293723`；`fault_inj_aud.log`（17 行）`456b8f3e1a8986bbaca94b8c458d93aa2cd20836a891fe1b3cfd9a4faf5a6a91`；`fault_inj_imu.log`（17 行）`46a1b948b54f2395db370549777e19c16aad26baa410c4277abd2cfcd073d85c`；`fault_inj_wif.log`（19 行）`69121d01e60e061f9f7b8940f865a1b60c070bcda199fb0059bc5b6b19611041`；`fault_inj_usb.log`（18 行）`935150ce105814ab07c2d283d97ceeeeb56b8725d8b114697d3ec2ea022aaa1a`；`fault_inj_bat.log`（18 行）`8a0069ed540f4d49c9bd2c7ffe7ee272785e34db94e1fb9da2ab95edceb868e1`。

### 4.3 关键文档（sha256，定稿时）

| 文件 | 行数 | sha256 |
|---|---|---|
| `docs/release/release-notes.md` | 66 | `0a25ca64eb7b49eeb47d877d52e31263999d46371feecbd231b69999ea9ea8eb` |
| `docs/release/not-run-register.md` | 121 | `8707b4ac52202ce16e97450d0b1b178a4bb7077149b2bfaee59e5b9146a2f312` |
| `docs/design/m5-checklist.md`（v0.2） | 65 | `5d47e780a2a343c2895c7c435b0ac594f0ce0e53ed689e47e45ccab0280e21e1` |
| `docs/design/m6-checklist.md`（v0.1，待签） | 69 | `0bbdc79dd1211a759dd939cb040c31c7fd3118d5134b5c9e40fca7a85a93b863` |
| `docs/design/m4-checklist.md`（v0.2） | 73 | `de7bf75ad4cc0a041fea766a30a5fb711b9a0adb492bda076a0e7014be652aa0` |
| `docs/design/m3-checklist.md`（v0.2） | 59 | `6684a0fadce3762c8e74def22e42297c23336bc0390f66f72e9f7ae19cb8f2e9` |
| `docs/design/m2-checklist.md` | 67 | `2bc4f3f30b99ed0eb60ce7993db55743e2773f02be6e45f33d9b180ef72b5233` |
| `docs/requirements/m1-poc-signoff.md` | 80 | `d0b5bd20a786c6fd4d1a3d20cb3cae0edf70a74beccd315fab716603f9667e51` |
| `docs/requirements/sdk-baseline-manifest.md` | 62 | `ebd41414041dc832ecc97e31a955e6a486fbfb5ae999ac813e6e5cb8b8a3f690` |
| `docs/integration/plan.md`（v0.2） | 110 | `d3771a94981e6e95346c6c3a090ac5f49ee29c79eebb59fe6af0a70d36cc27c1` |
| `docs/integration/matrix.md`（v0.2） | 119 | `1bdb8a2cd1325bb29758435ea1f4a5d3ad649fcc2cc7700fd84e7e967425151a` |
| `docs/integration/record.md` | 81 | `5e77bb76adb7026f99e5d528322b4b4ec6e933acdb380608f8d562b295beeafd` |
| `docs/design/handoff.md`（v0.12） | 143 | `676ad911b42fb02100154c6ae055e929eeac7e900c3284e3228535b7ecf27684` |
| `docs/design/trace.md`（v0.5） | 170 | `4d42c307cae9b0775f8a94770f1d3372c11f9c670b19b673c239812cdb019ff4` |
| `docs/design/shared-resources.md`（v1.0） | 100 | `ac68413a41088b65086cef297ba0b688f37b66c7f1e93d2cdf7c9e5d7cf4cc20` |
| `docs/design/design.md`（v0.11） | 308 | `6b4786d940015d3fad5ae56f2fd9b1370172131466fc2a48a8f750bebfa448d4` |
| `docs/design/decisions.md`（v0.9） | 134 | `2062103b3b1c987c0c8dba1b9de790a086148af68e3a51560dce20f537453696` |
| `docs/design/unknowns.md`（v0.2） | 117 | `8821cc145288cb07bd6aa1649077d9bbdef0c97c9598f3448763f199c373c66d` |
| `docs/design/hw-review.md` | 115 | `a861f6ed48c8cc343da2a7be03f5db439f36b95725b6f6b94d54fc556f8374c5` |
| `docs/design/hw-review-w2.md` | 83 | `6920e6e9c8890395b6f57172ceea299762e57b026fdecb8593d7dc54b655dbfb` |
| `docs/design/hw-review-w3.md` | 32 | `9a2ad52cb3bcc6fc4783b01c0a216ba108ed80eb070751d828a7b912a8db9a32` |

- 注: 本轮 9 个被同步的设计/集成文档已计入上表；本清单自身不列 sha256；提交后若再有编辑，以新文件重算为准。
- **M6 签批同步注（2026-12-27，v0.2）**: 签批后更新 `docs/design/m6-checklist.md`（v0.2）、`docs/release/release-notes.md`（v0.2）、`docs/release/manifest.md`（v0.2）、`docs/design/handoff.md`（v0.13）；上表 sha256/行数为定稿时值，**已列 hash 不改**，新值见下表签批注（若后续再有编辑以新文件重算为准）。
  - 签批同步后重算（2026-12-27，v0.2；替换上表对应行的定稿值）: `docs/design/m6-checklist.md`（v0.2，69 行）`f5e5f1466808d0bbe01bdc44c5fcdcd64a602a2768e62f66dfd57bdae43f6b57`；`docs/release/release-notes.md`（v0.2，66 行）`0a25ca64eb7b49eeb47d877d52e31263999d46371feecbd231b69999ea9ea8eb`；`docs/design/handoff.md`（v0.13，152 行）`3fa049fa3ac4b83b89f16f8587f2e19a5d893e6f491cae486f4968260b5a474a`；`docs/release/not-run-register.md`（v0.1，121 行）`8707b4ac52202ce16e97450d0b1b178a4bb7077149b2bfaee59e5b9146a2f312`。本清单自身不再列入；v0.2 同步提交后以新 commit 为准。

## 5. 模块版本（PoC-0.1；无独立语义版本，版本 = commit `4b36f02` + 切片路径）

| 模块 | 驱动/切片版本 | 参数集/配置版本 | 对应 ST-* 验证状态 |
|---|---|---|---|
| CAM | `src/camera/**`（commit `4b36f02`） | `profiles/ov4689_reference.csv`（schema version=1，样例/数值全 UNK，非产品参数集） | ST-CAM-*：NOT_RUN |
| AUD | `src/audio/**`（commit `4b36f02`） | `gain_map_tbl.c`（UNK 空表占位） | ST-AUD-*：NOT_RUN |
| IMU | `src/imu/**`（commit `4b36f02`） | 无产品配置（UNK-IMU-06/07/08/09 开放） | ST-IMU-*：NOT_RUN |
| LED | `src/led/**`（commit `4b36f02`） | `led_policy.c` 默认表全 UNKNOWN→OFF（pattern 表 UNK-LED-04） | ST-LED-*：NOT_RUN |
| WIF | `src/wifi/**`（commit `4b36f02`） | 退避配置为空表（UNK-WIF-06）；无默认凭据 | ST-WIF-*：NOT_RUN |
| USB | `src/usb/**`（commit `4b36f02`） | `usb_desc_tbl.c` 结构模板占位（UNK-USB-04/05） | ST-USB-*：NOT_RUN |
| BAT | `src/battery/**`（commit `4b36f02`） | 阈值/换算表空（UNK-BAT-04/05/06/07） | ST-BAT-*：NOT_RUN |
| 共享/SYS | `src/common/**`（commit `4b36f02`） | `sys_init_order[]` 占位（UNK-SHR-05）；watchdog 超时来自配置（UNK-SYS-05） | ST-SYS-*：NOT_RUN |

## 6. 测试总结（均为 host 侧）

- **UT**: 42/42 PASS，assertions 2716，exit 0（S4 `e60cc06`；S5 复跑 `4b36f02` 一致）——`docs/evidence/test/2026-12-27-s4/run.log`、`docs/evidence/test/2026-12-27-s5/run.log`；分模块 SYS 4(162) / LED 5(250) / AUD 5(455) / IMU 6(235) / WIF 5(677) / USB 4(212) / BAT 6(393) / CAM 7(332)。
- **HFI（C5）**: 8/8 模块 PASS，129 checks，exit 0（SYS 14 / LED 8 / CAM 18 / AUD 16 / IMU 15 / WIF 20 / USB 23 / BAT 15）——`docs/evidence/test/2026-12-27-s5/fault_inj_all.log` + 8 份 per-module log。
- **构建**: 44 `.c` 对象两轮 exit 0 / 0 告警（`w3/compile*.log`）；`tests/host` 全量链接 `build/host_tests`（`s4/run.log`）；CAM 生成→编译 `w3/gen-compile.log`。
- **集成矩阵**: 53 项 = 非 HFI **45 NOT_RUN** + HFI **8 主机侧已执行**（状态集内 PASS 0 / FAIL 0 / BLOCKED 0 / N/A 0）——`docs/integration/matrix.md` v0.2。
- **REQ 终态**: 89 条（A/A* 可测 56、NOT_RUN 22、OUT 10、FACT 1）——`docs/design/trace.md` v0.5 §10；无 REQ 因 host 结果改为真机 PASS。
- **未测项**: 全部见 `docs/release/not-run-register.md`（45 矩阵项 + NR-01…NR-30 + 22 NOT_RUN REQ + 10 OUT）。

## 7. 已知问题与风险接受

- **缺陷**: host 范围 **DEF 0**（`record.md` §7）；首跑 2 处为驱动用例假设错误（LED 时钟计数、CAM mock history 未重置），已修 `tests/host/fault_inj_main.c` 复跑 8/8 PASS，未改 `src/**`；无 `DEF-nn` 缺陷单。真机缺陷未知（NOT_RUN）。
- **未关闭 critical/major**: 无（host 范围；W2 轮次 2 delta C0/M0；W3 轮次 1 C0/M0；M2 复核 C0/M0）；真机缺陷未知（登记）。
- **已接受的风险/保留项**: 见 `not-run-register.md` §3（M3/M4/M5 全部已接受保留项）与 M5 附条件通过（EV-04 waiver、EV-10 不补、45 项不重跑、路径偏差）；CR-W1-01…03 待裁决（阻塞 NOT_RUN）。
- **未关闭风险**: 真机/板级/实测/镜像/回滚/法规全部未验证——**不得据此宣称任何真机/量产结论**；已由 M6 签批（2026-12-27，PoC 限定）逐项接受 waiver/保留项，真机缺项保持 NOT_RUN。

## 8. 回滚演练与安全默认

- **回滚演练**: **NOT_RUN**（无镜像 NR-02、无真机 NR-03、无烧录/回滚执行 NR-04；§7.2 条 3 未满足，待 M6 签批 waiver 接受）。
- **安全默认检查（host 静态范围）**: 无默认生产口令、无明文凭据/内置密钥（`hw-review-w2.md` WIF-02；`UT-WIF-03` 会话时限/畸形拒绝/无默认口令 PASS）；凭据仅经不透明 blob 接口（mock 仅 RAM）；仓库静态 grep 未见密钥（`hw-review-w2.md` R-7 维持 PASS）。
- **未执行（NOT_RUN）**: 镜像内凭据/调试接口/出厂态无配网与测试残留检查（NR-08，无镜像/无真机）。

## 9. 发布结论（PoC 口径）

- **可交付（PoC 工件）**: 7 模块 + 共享层切片、host UT 42/42、host HFI 8/8（129 checks）、构建/测试证据、复核记录、门清单链、本清单/NOTES/NOT_RUN 登记。
- **不可交付**: 固件镜像、DTB、烧录包、OTA 包、量产发布——**均不存在/未验证**。
- **M6 状态**: **通过（PoC 限定，2026-12-27，签批人 `Franke`）**（`docs/design/m6-checklist.md` v0.2）；M6-EV-12 已满足；M6-EV-08 保持“未满足（已接受，NOT_RUN）”。**M6 通过仅代表 PoC 流程验证发布门禁通过，不代表可量产发布；真机缺项必须保持 NOT_RUN；不得对外发布、不得作产品指标。**

## 10. 引用与说明

- 基线 manifest: `docs/requirements/sdk-baseline-manifest.md` v0.1（`ref/sdk/rv1126/*` 不入库，仅登记 commit hash；复现命令见该文件 §复现命令）。
- 证据口径: 未归档的运行结果不计为证据；host PASS 仅覆盖 mock/guard/虚拟时钟注入缝，不构成真机结论。
- 本轮文档已提交 git（S6 文档提交 `952dfc9`，NR-30 结清）；本文件 §1 的 commit 链已由 lead 登记该提交。
