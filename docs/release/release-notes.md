# 发布说明（PoC-0.1）· WiFi 相机产品固件 PoC 切片

- 版本标识: **PoC-0.1**（2026-12-27）；工件类型: **S6 发布门禁 PoC 工件（草稿；v0.2 M6 签批同步）**；owner: embedded-architect（#high）；签批: **M6 于 2026-12-27 签批（`Franke`，通过（仅代表 PoC 流程验证发布门禁通过，不代表可量产发布））**（`docs/design/m6-checklist.md` v0.2）
- 上游: `docs/multi-agent-firmware-plan.md` §2.1（S6 行）、§7.2（发布门禁）、§8.2（发布清单模板）；`docs/requirements-assessment.md` §10.3/§10.4（C6、PoC 口径）；`docs/design/m5-checklist.md` v0.2（M5 附条件通过）；`docs/release/manifest.md`；`docs/release/not-run-register.md`
- 基线: 代码/证据基线 = commit `4b36f02`（`test(s5)`，当前 HEAD）；本轮 S6/M5 同步文档未提交（待 lead 安排提交，提交后以新 commit 为准）；SDK 基线引用 `docs/requirements/sdk-baseline-manifest.md`（`ref/sdk/rv1126/*` 不入库）
- 写入范围: 仅新增 `docs/release/**` 与 `docs/design/m6-checklist.md` + 同步 `docs/design/**`、`docs/integration/**`；未改 `src/**`、`tests/**`、`docs/evidence/**`、`hw-review*.md`；已提交 git（见 `docs/release/manifest.md` 提交链）

> ## 强制声明（必读）
>
> 1. **本版本是“多 agent 流程验证 PoC”（FACT-USER-05）的发布工件草稿，不是量产固件，不是可烧录镜像，不得对外发布、不得作为产品指标/性能/安全/合规声明。**
> 2. **未上板、未交叉编译、未编 DTB、未烧录、无真机/soak/稳定性/功耗/热/吞吐/枚举/充放电实测**；所有硬件、板级、真机、镜像、OTA、法规项均为 **NOT_RUN** 或 **OUT**，逐项见 `docs/release/not-run-register.md`。
> 3. **未测项不得记为 PASS**：本发布仅覆盖 host 侧 C 切片（gcc 编译 + host UT + host 故障注入）；host 结果不构成真机/板级结论。
> 4. **M5 为附条件通过**（签批人 `Franke`，2026-12-27；EV-04 真机/soak/功耗实测 waiver、EV-10 不补 hw-reviewer 集成复核等已接受/未满足项保持原状态）；**M6 于 2026-12-27 签批（签批人 `Franke`，通过（仅代表 PoC 流程验证发布门禁通过，不代表可量产发布））**。**M6 通过仅代表 PoC 流程验证发布门禁通过，不代表可量产发布**；真机缺项必须保持 NOT_RUN。

## 1. 版本范围（PoC-0.1）

涵盖 **7 个模块最小可执行切片 + 共享/SYS 公共层 + host 单测 + host 故障注入**（不含任何目标板镜像）：

| 模块 | 切片内容 | 源码（`src/`） | host UT | host HFI（C5） | 状态 |
|---|---|---|---|---|---|
| CAM | profile 生成/校验（CSV→C）、加载回退、顺序校验、执行器 + mock HAL、温度 hook、追溯导出 | 14 文件 / 1969 行 | 7 UT PASS（332 断言） | INT-HFI-03 PASS（18 checks） | host 通过；真机 NOT_RUN |
| AUD | 增益映射（查表/钳制）、SPSC 环形缓冲、录音状态机、mock codec | 8 文件 / 1481 行 | 5 UT PASS（455 断言） | INT-HFI-04 PASS（16 checks） | host 通过；真机 NOT_RUN |
| IMU | 报告解析、事件引擎、有界队列 + seqlock、ISR 上半部、ID 自检、mock 总线 | 7 文件 / 1074 行 | 6 UT PASS（235 断言） | INT-HFI-05 PASS（15 checks） | host 通过；真机 NOT_RUN |
| LED | 纯逻辑状态机（优先级/抢占/恢复/栈满）、sink 抽象 + mock、policy 注入缝 | 5 文件 / 754 行 | 5 UT PASS（250 断言） | INT-HFI-02 PASS（8 checks） | host 通过；真机 NOT_RUN |
| WIF | 连接/重连退避状态机、凭据不透明 blob/擦除、配网会话、derate hook | 11 文件 / 1462 行 | 5 UT PASS（677 断言） | INT-HFI-06 PASS（20 checks） | host 通过；真机 NOT_RUN |
| USB | 插拔去抖状态机、描述符结构校验、供电边界接口（USB→BAT 单向） | 5 文件 / 899 行 | 4 UT PASS（212 断言） | INT-HFI-07 PASS（23 checks） | host 通过；真机 NOT_RUN |
| BAT | 充电状态机、电量换算（空表 UNCONFIGURED）、温控/低电状态机、关机顺序、mock charger/gauge | 7 文件 / 1629 行 | 6 UT PASS（393 断言） | INT-HFI-08 PASS（15 checks） | host 通过；真机 NOT_RUN |
| 共享/SYS | `common_types`/`evt_log`/`mono_clock`（ISR 安全）/`fault_inject`/`power_evt`/`watchdog_policy`/`sys_init_order[]` 占位 | 13 文件 / 781 行 | 4 UT PASS（162 断言） | INT-HFI-01 PASS（14 checks） | host 通过；真机 NOT_RUN |

- 合计: `src/**` 70 文件 / 10049 行；`dts/rv1126-poc-*.dtsi` 6 份 / 323 行（仅文本草稿，未编 dtc/DTB）；`tests/host` 14 文件（含 `fault_inj_main.c` 700 行；`tests/host/build/` 为生成物、不入库）。
- 版本基线: 代码末次变更 commit `e60cc06`（S4 修复 2 个 src 文件）+ `4b36f02`（S5 `tests/host` 新增故障注入驱动，未改 `src/**`）；无固件镜像/DTB 产物、无模块独立语义版本（模块版本 = commit `4b36f02`）。

## 2. 验证摘要（均为 host 侧；非真机）

| 项 | 结果 | 证据 |
|---|---|---|
| host 单元测试（UT） | **42/42 PASS，2716 断言**，exit 0；S5 复跑一致（未改 S4 断言） | `docs/evidence/test/2026-12-27-s4/run.log`（89 行）；`docs/evidence/test/2026-12-27-s5/run.log`（58 行） |
| host 故障注入（HFI，C5） | **8/8 模块 PASS，129 checks**，exit 0 | `docs/evidence/test/2026-12-27-s5/fault_inj_all.log`（61 行）+ 8 份 `fault_inj_<mod>.log` |
| host 编译 | 44 个 `.c` 对象两轮（`-Werror` / 追加 `-Wconversion`）exit 0、0 告警；`tests/host` 全量链接 `build/host_tests` | `docs/evidence/build/2026-12-27-w{1,2,3}/`；`run.log` 编译汇总 |
| CAM profile 生成→编译 | generator exit 0 / `CAM_OK`，生成 C 两轮编译 exit 0 | `docs/evidence/build/2026-12-27-w3/gen-compile.log` |
| S5 集成矩阵 | 53 项 = 非 HFI **45 NOT_RUN** + HFI **8 主机侧已执行**；状态集内 PASS 0 / FAIL 0 / BLOCKED 0 / N/A 0 | `docs/integration/matrix.md` v0.2；`docs/integration/record.md` |
| 缺陷（DEF） | host 范围 **DEF 0**（首跑 2 处为驱动用例假设错误，已修 `tests/host/fault_inj_main.c`，不改 `src/**`） | `docs/integration/record.md` §7 |

## 3. 已知限制与未测项（摘要；完整清单见 `not-run-register.md`）

1. **真机/板级/实测全部缺失**: 真机集成、烧录、bring-up、板上回环/触发、UVC/MSC 枚举、配网/吞吐/共存、soak/稳定性/性能/功耗/热/吞吐、充放电/低电关机实测 = NOT_RUN（无真机/仪器，Q-34 已删）。
2. **硬件选型与数值未定**: sensor/codec/IMU/电量计/充电 IC/模组未选定；36 条设计 UNK 开放（含 UNK-AUD-08、UNK-IMU-09、UNK-SHR-05/06/07/08 等）；代码中的硬件数值仅为 `P-*` 占位/`UNK` 空表/带行号的基线样例引用，**不得当作产品值**。
3. **DTS 仅草稿**: 6 份 `dts/rv1126-poc-*.dtsi`（323 行）未 dtc/DTB 编译、未合入基线；CR-W1-01（PWM 归属）、CR-W1-02（i2c1 多 sensor + IMU/电量计总线）、CR-W1-03（SDIO pinmux + USB `vup-gpios`）**待裁决**（阻塞 INT-LED-03、INT-CAM-05、INT-IMU-04、INT-BAT-04、INT-WIF-05、INT-USB-04、INT-DTS-01/02）。
4. **无镜像/无 OTA/无回滚演练**: 未交叉编译内核/uboot/rootfs，未生成固件镜像；OTA（REQ-SYS-07）与量产门禁项 OUT；真机烧录与回滚演练 NOT_RUN（发布门禁 §7.2 未满足项，已由 M6 签批 waiver 接受〔2026-12-27，PoC 限定〕；保持 NOT_RUN，不改写为已满足）。
5. **安全默认仅 host 静态范围**: 无默认口令/无明文凭据（WIF 凭据模块与 UT-WIF-03 / 复核记录覆盖）；调试接口、出厂态残留、镜像检查 NOT_RUN（无镜像/无真机）。
6. **文档/复核缺口（已被 M3/M4/M5 签批接受）**: `docs/test/cases/<模块>.md` 与 `docs/test/matrix.md` 缺失；S4 无 driver-engineer 独立复核（M4-EV-12 未满足已接受）；S5 无 hw-reviewer 集成复核（M5-EV-10 未满足已接受）；W3 minor 修复后无 delta 复核；对象产物 hash 未归档（以源码 sha256 替代）；45 项非 HFI 集成项未横向重跑（M5 接受）；`rkwifi/bcmdhd/` 未审阅（文档级）。
7. **范围外（OUT）**: 10 条 REQ（拍照、播放/提示音、待机唤醒、法规 SKU、VID/PID/序列号、量产调试门禁、运输模式/出厂电量、OTA、量产安全门禁、产测模式）与法规/认证/产测不在 PoC（见 `not-run-register.md`）。
8. **已提交**: 本轮 M5 签批同步与 S6 工件已提交 git（见 `docs/release/manifest.md` 提交链）。

## 4. 升级 / 回滚 / 出厂态

- **升级/回滚**: NOT_RUN（无镜像/无设备；plan §7.2 要求的人工烧录与回滚演练、回滚后抽测均未执行）。
- **出厂态/安全默认检查**: host 静态范围通过（无默认生产口令、无明文凭据）；调试接口/出厂态/镜像检查 NOT_RUN。
- **发布许可**: **不发布**。本工件仅用于 PoC 流程验证与 M6 门评审；**M6 于 2026-12-27 签批（通过，PoC 限定）**，仍不代表可量产发布、不得对外发布。

## 5. 关联工件

- 清单: `docs/release/manifest.md`（交付物/commit 链/sha256/基线）
- 未测登记: `docs/release/not-run-register.md`（NOT_RUN/OUT/待裁决/保留项逐项）
- 门清单: `docs/design/m6-checklist.md`（S6 出口 / M6，v0.2，**M6 于 2026-12-27 签批：通过（PoC 限定）**）
- 上游: `docs/design/m5-checklist.md` v0.2（M5 附条件通过）；`docs/integration/{plan,matrix,record}.md`；`docs/design/{trace,handoff,shared-resources,decisions,unknowns}.md`
