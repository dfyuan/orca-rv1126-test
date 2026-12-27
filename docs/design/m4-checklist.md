# M4 出口物证清单与 DoD 映射（m4-checklist）· S4 单元测试（PoC）

- 版本: v0.2（2026-12-27，**M4 已签批通过**）；状态: **M4 通过**（签批人 `Franke`（用户本人），日期 2026-12-27，结论“通过，接受 §4 所列保留项”）——物证 M4-EV-01…M4-EV-13 计 13 项: **已满足 9**（01/03/04/05/06/07/09/10/13；其中 04/06/07/10 的保留项已被签批接受）、**保留（已接受）3**（02/08/11）、**未满足（已被签批接受）1**（12，无独立复核记录，不改为已满足）；§4 签批栏**已填**；**S5 可派发**（PoC 口径：真机/板级 NOT_RUN；条件见 §5）
- owner: embedded-architect（#high）；验证方: driver-engineer（M4 复核，plan §7.1 M4；**无书面记录，已被签批接受**）+ 人工（板级项）+ 人工签批人 `Franke`（M4 结论）；S4 执行方: test-engineer（#low）
- 上游: `docs/multi-agent-firmware-plan.md` §2.1（S4 产出物）、§2.4（S4 DoD）、§7.1（M4 门槛）、`docs/design/m3-checklist.md` v0.2、`docs/design/trace.md` v0.4（§10 UT 42 条映射）、`docs/evidence/test/2026-12-27-s4/{run.log,notes.md}`、`tests/host/**`、`docs/evidence/build/2026-12-27-w3/compile-2.log`、`docs/design/handoff.md` v0.11（§10）、`shared-resources.md` v0.9、`decisions.md` v0.8、`unknowns.md` v0.2、commit `e60cc06`、`docs/integration/plan.md`（S5 骨架）
- 口径: NOT_RUN/BLOCKED 不得记为 PASS；本清单只登记“S4 出口物证是否成立”，不代替 driver-engineer 复核结论与人工签批（本案: 复核无书面记录、签批人为 `Franke`、签字接受保留项）；取证以仓库现有文件为准，未归档的运行结果不记为证据。

## 1. M4 出口物证（M4-EV-01…M4-EV-13）

| 物证 ID | 物证 | 对应 DoD（plan §2.1 S4 / §2.4 / §7.1） | 当前状态 | 位置 / 缺口 |
|---|---|---|---|---|
| M4-EV-01 | 42/42 UT 全过（42 PASS 行、断言 2716、exit 0） | 产出物；DoD 条 1 | 已满足 | `docs/evidence/test/2026-12-27-s4/run.log` L13–65: `TOTAL: 42 UTs, passed=42 failed=0 assertions=2716`、`make run exit=0`；分模块 SYS 4（162）/ LED 5（250）/ AUD 5（455）/ IMU 6（235）/ WIF 5（677）/ USB 4（212）/ BAT 6（393）/ CAM 7（332）断言，合计 2716。缺口: 仅终轮 1 份 log 归档；回报“三轮一致”（修前 41/42、一次 UT-IMU-04 FAIL）无归档日志，notes.md 未记轮次历史 |
| M4-EV-02 | UT 42 条与 trace 映射 42/42 | DoD 条 1；S4 产出物（`docs/test/cases/<模块>.md`） | 已满足（映射）+ 保留（用例文档缺失，已被签批接受） | `trace.md` §1–§9 行内 UT 列 + §10；42 个 UT ID（UT-SYS-01…04、UT-LED-01…05、UT-AUD-01…05、UT-IMU-01…06、UT-WIF-01…05、UT-USB-01…04、UT-BAT-01…06、UT-CAM-01…07）在 `trace.md` 与 `run.log` 均可 42/42 检索命中（脚本核对 0 缺失）。缺口: 无独立反向映射/矩阵表；**`docs/test/` 目录不存在**，plan §2.1 第 4 项所列 `docs/test/cases/<模块>.md` 与 `docs/test/matrix.md` 未落盘（→ §4 保留项①，已被签批接受；`trace.md` v0.4 已同步，行内不再写“待 S4 用例”） |
| M4-EV-03 | `tests/host` 文件与入口 | 产出物（主机端单测） | 已满足 | 13 个受版本控制文件: `Makefile`、`run.sh`、`harness.c`、`test_harness.h`、`test_main.c` + `test_{sys,led,audio,imu,wifi,usb,battery,camera}.c`（`git ls-files tests/host` = 13；`build/` 已 `.gitignore`，不计）。入口: `cd tests/host && make run`（`run.sh` 包装 `make run`）；工具链 gcc 13.3.0（WSL Ubuntu 24.04.5），`-std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -pthread`，仅 libc/pthread，无第三方依赖；`test_main.c` 校验总数 == 42 |
| M4-EV-04 | S4 测试证据路径与行数 | 产出物；证据归档 | 已满足（路径偏差与归档保留已被签批接受） | `docs/evidence/test/2026-12-27-s4/run.log` 89 行（环境、命令、42 UT 逐行 PASS、编译两轮汇总、14 个源码 sha256、build/ 不入库说明 L89）+ `notes.md` 10 行。缺口: 目录为 `docs/evidence/test/…`，非 plan §2.1 所列 `docs/evidence/unit/…`（命名偏差 → §4 保留项③，已被签批接受；仅终轮 log 归档） |
| M4-EV-05 | S4 期间缺陷修复（UT-IMU-04 + 断言；AUD 断言） | DoD 条 2（失败用例有修复记录） | 已满足 | 缺陷: 初跑 UT-IMU-04 FAIL（高水位未钳位，满队列时 `used+1 > capacity`）→ 修复 `src/imu/imu_queue.c` L102–109: `occupancy = (used >= capacity) ? capacity : used + 1` 后再取 max；断言 `tests/host/test_imu.c:451` `high_water <= capacity`，UT-IMU-04 复跑 PASS（73 断言，run.log L35）；修复记录: commit `e60cc06`（提交说明）+ `notes.md` L6。附: `src/audio/aud_types.h` L213–218 增 lock-free `_Static_assert`（`ATOMIC_LLONG/LONG/INT_LOCK_FREE == 2`），闭合 M3 保留项④的 AUD 侧 F-3 follow-up。缺口: 无独立 `DEF-nn` 缺陷单（plan S4 DoD 条 2 接受“缺陷单或修复记录”）；初跑 FAIL 日志未归档；2 个 `src/` 文件不在 M3 §5 所列 S4 写入范围（`tests/host/**`、`docs/test/**`），**无 driver-engineer 复核确认 → §4 保留项④，已被签批接受** |
| M4-EV-06 | 编译证据（S4 期间） | S4 入口“S3 代码构建通过”；证据链 | 已满足（有保留） | `run.log` L12 全量编译链接 `build/host_tests`（44 src 对象 + 10 test 对象）；§2/§3: round1 `-Wall -Wextra -Wpedantic -Werror` exit 0 / 44 objects，round2 追加 `-Wconversion` exit 0 / 44 objects；`notes.md` L7。W1/W2/W3 编译证据仍在 `docs/evidence/build/2026-12-27-w{1,2,3}/`。保留: S4 两轮编译仅有汇总行（无逐对象清单）；对象产物 hash 未归档（延续 M3 保留项①，源码 sha256 在 run.log §4） |
| M4-EV-07 | S4 DoD 条 1: 每模块主机端 UT 覆盖状态机/边界/错误注入，日志含 pass/fail 计数 | DoD 条 1 | 已满足（有保留） | 42 UT 覆盖 8 模块（见 EV-01）；边界/溢出/错误注入例: `fault_inject_arm`（WIF `test_wifi.c:203/315/319/322/661`）、`cam_hal_mock_inject`（`test_camera.c:500+`）、BAT 非法组合→FAULT（`test_battery.c:116+`）；并发压力: UT-AUD-05（pthread 生产/消费 + pull 并发）、UT-IMU-03（4 线程 `mono_clock`）、UT-IMU-04（交替覆写 + 生产/消费 stress，含 P-IMU-06/P-SYS-02 验收前置用例）；日志含逐 UT PASS 与断言数（run.log L14–64）。保留: 无 gcov/覆盖率报告（plan S4 产出物 LED“状态表转换覆盖 100%”、WIF“状态机分支覆盖报告”未单独产出，仅以用例遍历 + 断言计数体现）；“覆盖设计状态机/边界/错误注入”的充分性判定无 driver-engineer 复核记录（→ EV-12，已被签批接受） |
| M4-EV-08 | S4 DoD 条 2: 板级项标 NOT_RUN 并附人工步骤；失败用例有修复记录 | DoD 条 2 | 保留（部分满足，**已被 M4 签批接受**） | 已做到: 真机/板级/镜像/OTA 在 `notes.md` L9 与 trace.md 标 NOT_RUN，不计通过；失败用例修复记录见 EV-05。缺口: **人工步骤清单未落盘**——`docs/test/cases/<模块>.md`（含板上回环/板上触发/枚举等 NOT_RUN 项与人工步骤）缺失，板级项仅在证据 notes 与 trace.md 登记去向（→ §4 保留项①，签批人显式接受；S5 补人工步骤的候选去向见 `docs/integration/plan.md`） |
| M4-EV-09 | NOT_RUN / OUT 显式登记（未测≠通过） | plan §7.1 / §7.2 纪律 | 已登记（均未计通过） | NOT_RUN: dtc/DTB（6 份 `dts/rv1126-poc-*.dtsi` 未编，NOT_RUN）、板级 bring-up 与板上回环/触发、镜像构建与 OTA、S5 系统集成（22 条 REQ，登记于 `docs/integration/matrix.md`）、S6 发布；OUT: 10 条 REQ（trace.md §10）。缺口: `docs/test/matrix.md` 未落盘（§4 保留项①，已接受），登记在本清单 / evidence notes / `trace.md` / `docs/integration/matrix.md` |
| M4-EV-10 | 无来源字面值核查（S4 范围） | M3 DoD 条 2 延续 / 纪律 | 已满足（自检，有保留） | `tests/host` 源码头注声明测试数值为注入合成值/符号化 UNK: `test_wifi.c:14`、`test_camera.c:16`、`test_battery.c:10`、`test_led.c:10`（pattern id 为 UNK-LED-04 符号）、`test_audio.c`/`test_imu.c` 注入时钟与原始样本；抽查未发现把 UNK-*/硬件阈值/时序/寄存器值断言为产品真值；`src/` 本次仅改钳位逻辑与静态断言，未新增硬件字面常量。保留: 无归档自动 grep 记录；hw-reviewer 未独立核查 S4 测试/修复 |
| M4-EV-11 | 未覆盖/保留项清单（承接 M3） | 出口透明 | 保留（已登记，**已被 M4 签批接受**） | ① **M3 保留项延续（已接受）**: 对象产物 hash 未归档、W3 minor 修复后无 fresh delta 复核、DTS dtc/DTB NOT_RUN、CR-W1-01…03 待裁决；② AUD F-3 断言已补（`e60cc06`：`src/audio/aud_types.h` L213–218），S4 并发/交替覆写用例已写且 PASS（UT-AUD-05 / UT-IMU-03 / UT-IMU-04）→ M3 保留项④ 已在 S4 闭合（EV-05）；③ 开放 UNK: UNK-AUD-08、UNK-IMU-09 等（`unknowns.md` v0.2）；④ `rkwifi/bcmdhd/` 未审阅（文档级，`docs/design/notes/wif-bcmdhd-config.md`）；⑤ CR-W2-01…03 已在 `shared-resources.md` v0.9 §3.3 标“已复核通过（已关闭）”；CR-W1-01…03 仍待裁决 |
| M4-EV-12 | S4 测试与 2 个 src 变更的独立复核 | plan §7.1 M4（driver-engineer 复核） | **未满足（已被 M4 签批显式接受；无复核记录——不记为已满足）** | 无 driver-engineer M4 复核记录；无 hw-reviewer 对 S4 的复核记录。签批人在 §4 结论中接受该项（§4 保留项④/⑤） |
| M4-EV-13 | M4 签批记录 | §7.1 M4 | **已满足**（2026-12-27 签批：`Franke`，结论“通过，接受 §4 所列保留项”） | 本文件 §4（已填） |

## 2. S4 DoD 对照（plan §2.4 S4）

| S4 DoD 条目 | 对应物证 | 现状 | 差距 / 关闭条件 |
|---|---|---|---|
| 每模块主机端单测覆盖设计中的状态机、边界与错误注入，日志含 pass/fail 计数 | M4-EV-01/03/05/07 | 满足（有保留；保留项已被签批接受） | 42/42 UT PASS、断言 2716、逐 UT pass 计数已归档；保留: 无覆盖率/分支覆盖报告（§4 保留项②，已接受）；充分性的独立复核无书面记录（EV-12 未满足，已接受） |
| 板级项明确标 NOT_RUN 并附人工步骤，不冒充通过；失败用例有缺陷单或修复记录 | M4-EV-05/08/09/10 | 部分满足（以 §4 保留项接受） | NOT_RUN 已登记、不计通过；失败用例已有修复记录（`e60cc06` + 断言）；缺口: `docs/test/cases/<模块>.md` 人工步骤清单与 `docs/test/matrix.md` 未落盘 → §4 保留项①，**签批人已接受** |

## 3. 计数与状态快照（2026-12-27，以仓库文件为准）

- 计数: **WP 38/38** 已实现（W1 11 + W2 21 + W3 6）；**UT 42/42** 已写且 PASS（断言 2716）；**P 44**；**UNK 36**（含未关闭 UNK-AUD-08、UNK-IMU-09 等）；**A 10**；**ADR 17**（16 accepted + 1 decided〔ADR-12〕+ 0 proposed，`decisions.md` v0.8）；**CR 6**（CR-W1-01…03 待裁决；CR-W2-01…03 已复核通过（已关闭），`shared-resources.md` v0.9 §3.3）；FU 待派 0；**M4 13 项: 已满足 9 / 保留已接受 3 / 未满足已接受 1**。
- REQ: 89 条（有切片 UT/验证路径 56〔A* 15 + A 41〕；NOT_RUN 22；OUT 10；FACT 1），S4 落 42 条 UT。
- 受测源: 44 个 `src/` `.c` 对象（common/led/audio/imu/wifi/usb/battery/camera）+ 13 个 `tests/host` 文件；`src/` 本次改动 2 文件（`imu_queue.c`、`aud_types.h`；写入范围超界，已被签批接受）。
- 证据: `docs/evidence/test/2026-12-27-s4/{run.log(89 行),notes.md(10 行)}`；构建证据 `docs/evidence/build/2026-12-27-w{1,2,3}/`（44 对象两轮 exit 0 / 0 告警，`w3/compile-2.log`）；DTS 6 份草稿 323 行未编 DTB（NOT_RUN）。
- git: `fafb415`（M3 清单）→ `e60cc06`（S4，18 文件 +5645 −2）→ `5a16c4c`（M3 签批同步）；本文件 v0.2 与 S4/M4 同步改动（`trace.md` v0.4、`handoff.md` v0.11 §10、`unknowns.md` v0.2、`shared-resources.md` v0.9、`design.md` v0.10、`decisions.md` v0.8）**未提交**（未 commit）；`docs/integration/{plan,matrix}.md` 为本单新建（未提交）。

## 4. M4 签批栏（已填写）

- 签批人: `Franke`（用户本人）
- 日期: 2026-12-27
- 结论（通过 / 附条件通过 / 不通过）: **通过（接受 §4 所列保留项）**
- driver-engineer 复核确认（plan §7.1 M4；含 2 个 src 变更 `src/imu/imu_queue.c`、`src/audio/aud_types.h` 写入范围确认）: **无书面复核记录（M4-EV-12 未满足）——签批人明确接受该项，不作已满足处理、不记为已复核**（用户决定: “直接签批 M4，显式接受保留项（含 EV-12 未满足、`docs/test` 缺失）”）
- 是否接受保留项（逐项勾选: 接受 / 不接受 / 补件）: **1–7 全部接受**
  1. **接受**——`docs/test/cases/<模块>.md`（板级 NOT_RUN 人工步骤清单）与 `docs/test/matrix.md` 缺失未落盘（M4-EV-02/08/09）；明确记入。
  2. **接受**——无覆盖率/分支覆盖报告（M4-EV-07）。
  3. **接受**——证据路径命名为 `docs/evidence/test/2026-12-27-s4/` 而非 plan 所列 `docs/evidence/unit/…`（路径偏差）；仅终轮 log 归档，“三轮一致”无归档（M4-EV-01/04）；明确记入。
  4. **接受**——S4 改动含 2 个 `src/` 文件，超出 M3 §5 所列 S4 写入范围（`tests/host/**`、`docs/test/**`），且无 driver-engineer 复核确认（M4-EV-05/12）；明确记入。
  5. **接受**——S4 无独立 hw-reviewer 复核（M4-EV-09/10/12）；明确记入。
  6. **接受**——M3 保留项延续（EV-11 延续）: 对象产物 hash 未归档、W3 minor 修复后无 delta 复核、DTS dtc/DTB NOT_RUN、CR-W1-01…03 待裁决（M4-EV-11）；明确记入。
  7. **接受**——AUD lock-free 断言无 hw-reviewer 复核；开放 UNK（UNK-AUD-08、UNK-IMU-09 等）与 `rkwifi/bcmdhd/` 未审阅（文档级）（M4-EV-10/11）。

**生效表述（v0.2）**: 上栏已填，**M4 通过（2026-12-27，签批人 `Franke`，结论“通过，接受 §4 所列保留项”）**；M4-EV-13 已满足；M4-EV-12 **保持“未满足”** 但被签批接受；**S5 可派发**（PoC 口径：真机/板级 NOT_RUN，条件见 §5）。S5 真机项维持 NOT_RUN，S6 未开始。

## 5. 缺口 / 待决定项与 S5 派发条件

- M4 已结（2026-12-27 签批）: 原 v0.1 待决定项 1（M4 签批与 EV-12 复核记录）已办结——签批栏已填；EV-12 复核记录不存在且被签批显式接受；原 2（是否接受保留项 1–7）已全部接受（不要求补件）。
- 待决定项（用户 / lead / 后续阶段）:
  1. CR-W1-01…03 裁决（PWM 归属 / i2c1 多 sensor 及 IMU、电量计总线 / SDIO pinmux + USB `vup-gpios`）——影响 S5 DTS 集成项与 SR-03 占用表；维持待裁决则相关项 NOT_RUN。
  2. 开放 UNK（UNK-AUD-08、UNK-IMU-09 等）与 `rkwifi/bcmdhd/` 文档级审阅的后续安排（S5 真机前置）。
  3. S5 目录落位偏差：S5 产出骨架置于 `docs/integration/{plan,matrix,record}.md`（本单新建 `plan.md`、`matrix.md`），偏离 plan §8.1 的 `docs/test/matrix.md` + `docs/evidence/system/…`；是否接受该偏差（沿 M4 证据路径偏差先例）或由 test-engineer 在 `docs/test/` 镜像，待用户/lead 定。
  4. S5 是否派发“主机侧集成/故障注入”执行（C5 要求每模块 ≥1 条主机故障注入记录，可在无硬件下完成；执行方 test-engineer、修复 driver-engineer、复核 hw-reviewer）；若不派发，C5 未满足需人工签署偏离接受。
- 关于“S4 是否需 hw-reviewer 复核”的建议（v0.1 历史）: **签批已接受不补**（保留项⑤）——无 hw-reviewer S4/集成复核记录。
- `tests/host` 覆盖口径: 仅覆盖主机切片（mock HAL/注入时钟与阈值、状态机、边界、错误注入、线程压力），**不覆盖** dtc/DTB、真机驱动/硬件中断时序、镜像构建、OTA、板上回环/枚举、S5 的 22 条 NOT_RUN REQ；不得据此宣称 S5 通过。
- **S5 派发条件核对（2026-12-27，M4 签批后）**:
  - ① §4 签批栏已填且 M4 判定通过 → **满足**（本文件 §4）。
  - ② plan §2.1 S5 入口条件（全模块 M4 通过或有签署 waiver；真机与测试环境就绪；共享初始化顺序定稿）→ **部分满足**: 全模块 M4 通过（42/42 UT 覆盖 7 模块 + SYS）✓；**真机与测试环境不就绪**（PoC 无真机/仪器，Q-34 已删）→ 以签批接受真机/板级 NOT_RUN 作 PoC 口径 waiver；共享初始化顺序模型（A-SHR-01）已定稿（`shared-resources.md` §2），时序数值 UNK-SHR-05 未闭 → 真机初始化仍 NOT_RUN。
  - ③ S5 范围输入（`docs/test/matrix.md`、ST-* 用例、真机环境为 S5 阶段产物）→ 以本单新建的 `docs/integration/plan.md`（S5 产出方案/波次/出口物证候选）+ `docs/integration/matrix.md`（模块×接口/契约/依赖矩阵，全项 NOT_RUN）承接；`docs/test/matrix.md` 仍缺（待决定项 3）。
  - **结论: S5 可派发（PoC 口径）**——真机/板级/硬件实测项全部 NOT_RUN（缺失条件 = 真机/仪器/硬件资料/CR 裁决）；可在无硬件下执行的仅主机侧集成/故障注入（C5），是否派发见待决定项 4；S6 未开始。
- S4/M4 同步（2026-12-27 已完成，本单执行，不另派）: `trace.md` v0.4（行内“/待 S4 用例”→ “/已通过 S4（42/42）/M4”，§10 重写）；`handoff.md` v0.11（§9 尾段 + 新 §10）；`unknowns.md` v0.2（AUD 断言已补、S4 完成、M4 签批）；`shared-resources.md` v0.9（§3.3 CR-W2-01/02/03 已复核通过（已关闭））；`design.md` v0.10、`decisions.md` v0.8（最小同步，ADR 不变）；`m3-checklist.md` 不改（历史）；`docs/integration/plan.md`、`docs/integration/matrix.md` 新建。
