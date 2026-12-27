# NOT_RUN / OUT 登记册（PoC-0.1）· docs/release/not-run-register

- 版本: v0.1（2026-12-27）；owner: embedded-architect（#high）；签批: **M6 于 2026-12-27 签批（PoC 限定）**（`docs/design/m6-checklist.md` M6-EV-02）
- 上游: `docs/integration/matrix.md` v0.2（53 项）、`docs/integration/record.md`（81 行）、`docs/integration/plan.md` v0.2（§5、§10）、`docs/design/trace.md` v0.5（§10、§11）、`docs/design/m5-checklist.md` v0.2、`docs/design/m3-checklist.md` v0.2、`docs/design/m4-checklist.md` v0.2、`docs/design/unknowns.md` v0.2、`docs/design/shared-resources.md` v1.0
- 口径: 状态集仅 {PASS, FAIL, BLOCKED, NOT_RUN, N/A}；**本册所列全部为 NOT_RUN / OUT / 待裁决 / 已接受保留项，无一项为 PASS，不得转写为通过**；host 侧结果（42/42 UT、8/8 HFI）仅覆盖 host 切片，不构成本册任何真机项的解除。编号: 矩阵项沿用 `INT-*`；其余为 `NR-nn`。
- 计数: 矩阵 53 项 = 非 HFI **45 项 NOT_RUN**（§1）+ HFI 8 项主机侧已执行（**不在本册 NOT_RUN，但真机故障注入仍 NOT_RUN，见 NR-07**）；另 `NR-01…NR-30`；OUT 10 条 REQ；NOT_RUN 22 条 REQ。

## 1. 集成矩阵非 HFI 45 项（全部 NOT_RUN）

说明: 45 项均在 `matrix.md` §1–§9 状态为 NOT_RUN；表内“解锁条件”为该行专属前置（通用前置见 §2 NR-06/NR-07/NR-03）；M5 签批（2026-12-27）已接受“45 项不在 S5 横向重跑”（如需 host 横向重跑由 lead 另派，NR-24）。

| 编号 | 类别 | 原因 | 解锁条件 | 责任人 | 影响 |
|---|---|---|---|---|---|
| INT-SYS-01 | 集成（SYS/跨模块） | 真实时钟源缺 UNK-SHR-08；S5 未横向重跑 | 关闭 UNK-SHR-08 + 真机/另派 host 横向重跑 | schematic-analyst/共享 writer + lead | REQ-SYS-09、A-SYS-01、ADR-16 |
| INT-SYS-02 | 集成（SYS/跨模块） | 存储介质 UNK-SYS-06；S5 未横向重跑 | 关闭 UNK-SYS-06 + 另派/真机 | 用户/lead | REQ-SYS-06、REQ-SYS-12 证据 |
| INT-SYS-03 | 集成（SYS/跨模块） | S5 未横向重跑（host 仅 C5 HFI） | 另派 host 横向重跑或真机 | lead/test-engineer | REQ-SYS-05 |
| INT-SYS-04 | 集成（SYS/跨模块） | 超时数值 UNK-SYS-05；S5 未横向重跑 | 关闭 UNK-SYS-05 + 另派/真机 | 用户/architect | REQ-SYS-10 |
| INT-SYS-05 | 集成（SYS/共享初始化） | 缺时序数值/真机；UNK-SHR-05 | 关闭 UNK-SHR-05（原理图/PMIC/TRM 来源） | schematic-analyst/共享 writer | A-SHR-01、SR-01…05 |
| INT-X-01 | 集成（USB→BAT） | S5 未横向重跑 | 另派 host 横向重跑或真机 | lead/test-engineer | REQ-SHR-08、ADR-15、P-USB-04 |
| INT-X-02 | 集成（USB→BAT） | 真机枚举/检测电路缺 UNK-USB-06 | 关闭 UNK-USB-06 + 真机枚举 | schematic-analyst/人工 | REQ-USB-04/06、SR-08 |
| INT-X-03 | 集成（BAT→全模块） | 真机关机动作与阈值缺 UNK-BAT-06 + 真机 | 关闭 UNK-BAT-06 + 真机低电实测 | 用户/datasheet-researcher + 人工 | REQ-SHR-09/11、REQ-BAT-04/05 |
| INT-X-04 | 集成（BAT→CAM） | 阈值 UNK-BAT-06；真机联动未测 | 关闭 UNK-BAT-06 + 真机 | 用户/人工 | REQ-SHR-10、REQ-CAM-09 |
| INT-X-05 | 集成（BAT→WIF） | 阈值 UNK-BAT-06；真机联动未测 | 关闭 UNK-BAT-06 + 真机 | 用户/人工 | REQ-SHR-10、REQ-WIF-09 |
| INT-X-06 | 集成（BAT→LED） | 阈值 UNK-BAT-06；真机联动未测 | 关闭 UNK-BAT-06 + 真机 | 用户/人工 | REQ-SHR-10/13、SR-10/11 |
| INT-X-07 | 集成（全模块→LED） | 真机 LED 输出缺硬件 | 真机 + LED 硬件/通道确认（CR-W1-01） | 人工/共享 writer | REQ-SHR-13、REQ-LED-05 |
| INT-X-08 | 集成（CAM↔WIF） | 真机实测 + 预算来源缺（UNK-WIF-08、SR-12 仅接口占位） | 真机实测 + 预算来源 | 人工/architect | REQ-CAM-08、REQ-WIF-06 |
| INT-LED-01 | 集成（LED） | 真机需硬件；S5 未横向重跑 | 真机 + 另派/硬件 | 人工/lead | REQ-LED-01/03/04、P-LED-08 |
| INT-LED-02 | 集成（LED） | S5 未横向重跑 | 另派 host 横向重跑或真机 | lead/test-engineer | REQ-LED-02、P-LED-06/07 |
| INT-LED-03 | 集成（LED↔DTS/SR） | CR-W1-01 未裁决 + UNK-LED-03/05 | CR-W1-01 裁决 + 关闭 UNK-LED-03/05 | architect + 共享 writer | REQ-LED-06、SR-03 |
| INT-CAM-01 | 集成（CAM↔SYS） | 真机时序缺 UNK-CAM-07 / UNK-SHR-05 | 关闭 UNK-CAM-07/UNK-SHR-05 + 真机 | datasheet-researcher/共享 writer | REQ-CAM-06、REQ-SHR-06、A-CAM-01 |
| INT-CAM-02 | 集成（CAM 内部链） | 数值表 UNK-CAM-08；S5 未横向重跑 | 关闭 UNK-CAM-08 + 另派/真机 | datasheet-researcher/用户 | REQ-CAM-02/10/11 |
| INT-CAM-03 | 集成（CAM→mock HAL） | 真机 driver 侧未测（ST-CAM） | 真机 ST-CAM | 人工 | REQ-CAM-07 |
| INT-CAM-04 | 集成（CAM 真机链） | 缺真机 + 选型/datasheet（UNK-CAM-06/07/08/10） | 真机 + 选型/datasheet | 人工/datasheet-researcher | REQ-CAM-01/03/04/05/08 |
| INT-CAM-05 | 集成（CAM↔DTS/SR） | CR-W1-02 未裁决 + dtc/DTB NOT_RUN | CR-W1-02 裁决 + dtc/DTB（NR-01） | architect + 共享 writer | SR-03/04/05、UNK-CAM-06 |
| INT-AUD-01 | 集成（AUD 增益） | 映射表 UNK-AUD-05/06；优先级 UNK-AUD-08 | 关闭 UNK-AUD-05/06/08 | datasheet-researcher/用户 | REQ-AUD-02/05、P-AUD-06/07/08 |
| INT-AUD-02 | 集成（AUD 缓冲） | 真机 DMA/并发未测 | 真机 DMA/并发实测 | 人工 | REQ-AUD-06 |
| INT-AUD-03 | 集成（AUD 状态机） | 真机 codec 未选型（UNK-AUD-04） | 选定 codec + 真机 | 用户/人工 | REQ-AUD-07/08 |
| INT-AUD-04 | 集成（AUD 真机链） | 缺真机/仪器 + 选型（UNK-AUD-07） | 真机/仪器 + 选型 | 人工/datasheet-researcher | REQ-AUD-01/03、A-AUD-01 |
| INT-IMU-01 | 集成（IMU 数据链） | 采样/阈值 UNK-IMU-06；S5 未横向重跑 | 关闭 UNK-IMU-06 + 另派/真机 | datasheet-researcher/用户 | REQ-IMU-01/02/04 |
| INT-IMU-02 | 集成（IMU ISR/并发） | 真机中断/时序未测 | 真机中断/时序实测 | 人工 | REQ-IMU-06、P-IMU-06、CR-W2-03 |
| INT-IMU-03 | 集成（IMU 时间戳/探测） | UNK-IMU-09 未闭（WHOAMI/硬件时间戳） | 关闭 UNK-IMU-09（NR-16） | datasheet-researcher/sdk-explorer | REQ-IMU-03/07、ADR-16 |
| INT-IMU-04 | 集成（IMU↔DTS/真机） | 缺真机 + 选型/总线/引脚；CR-W1-02 未裁决 | CR-W1-02 裁决 + 选型/引脚 + 真机 | architect/共享 writer/人工 | REQ-IMU-03/07、UNK-IMU-04/05、SR-03 |
| INT-WIF-01 | 集成（WIF 连接） | 退避参数来源缺（UNK-WIF-06） | 关闭 UNK-WIF-06（退避表来源） | 用户/architect | REQ-WIF-02、UNK-WIF-06 |
| INT-WIF-02 | 集成（WIF 凭据） | 真机存储/镜像检查未测 | 真机 + 镜像检查（NR-08） | 人工 | REQ-WIF-04/11、P-WIF-05 |
| INT-WIF-03 | 集成（WIF 配网） | 配网方式 UNK-WIF-07；真机未测 | 关闭 UNK-WIF-07 + 真机 | 用户/人工 | REQ-WIF-07、ADR-17、P-WIF-04 |
| INT-WIF-04 | 集成（WIF 追溯/联动） | 真机未测 | 真机 | 人工 | REQ-WIF-08/09 |
| INT-WIF-05 | 集成（WIF↔DTS/SR） | CR-W1-03 未裁决 + UNK-WIF-05 + dtc/DTB NOT_RUN | CR-W1-03 裁决 + 选型 + dtc/DTB | architect/共享 writer | REQ-SHR-04、SR-03/05 |
| INT-WIF-06 | 集成（WIF 真机链） | 缺真机/射频环境；UNK-WIF-08；SR-12 | 真机/射频环境 + 关闭 UNK-WIF-08 | 人工/用户 | REQ-WIF-01/03/05/06、SR-12 |
| INT-USB-01 | 集成（USB 描述符） | 功能组合/预算 UNK-USB-04/05 | 关闭 UNK-USB-04/05 + 主机枚举 | 用户/test-engineer | REQ-USB-01、A-USB-01 |
| INT-USB-02 | 集成（USB↔BAT 边界） | 真机时序 NOT_RUN（UNK-USB-06） | 关闭 UNK-USB-06 + 真机时序实测 | schematic-analyst/人工 | REQ-USB-05、REQ-SHR-08、ADR-15 |
| INT-USB-03 | 集成（USB 真机链） | 缺真机/主机矩阵 | 真机 + 多主机 OS 矩阵 | 人工/用户 | REQ-USB-01/02/03/05/07/08 |
| INT-USB-04 | 集成（USB↔DTS/SR） | CR-W1-03 未裁决 + dtc/DTB NOT_RUN | CR-W1-03 裁决 + dtc/DTB | architect/共享 writer | REQ-SHR-04、UNK-USB-06、SR-03/04 |
| INT-BAT-01 | 集成（BAT 充电/换算） | 映射/换算表 UNK-BAT-04/05 | 关闭 UNK-BAT-04/05 | datasheet-researcher/用户 | REQ-BAT-01/02/10、A-BAT-01 |
| INT-BAT-02 | 集成（BAT 温控/低电） | 阈值 UNK-BAT-06/07 | 关闭 UNK-BAT-06/07 | 用户/datasheet-researcher | REQ-BAT-03/04/05/08/09、A-BAT-02 |
| INT-BAT-03 | 集成（BAT 真机链） | 缺真机 + 电池规格/热敏资料 | 真机 + 电池规格/热敏资料 | 人工/datasheet-researcher | REQ-BAT-06、UNK-BAT-06/07 |
| INT-BAT-04 | 集成（BAT↔DTS/SR） | CR-W1-02 未裁决 + dtc/DTB NOT_RUN | CR-W1-02 裁决 + dtc/DTB | architect/共享 writer | SR-03、UNK-BAT-04/05 |
| INT-DTS-01 | 集成（共享 DTS） | 6 份 dtsi 未编；CR-W1-01/02/03 未裁决 | dtc/DTB（NR-01）+ CR-W1 裁决 | 共享 writer + architect | SR-03/04/05/06、REQ-SHR-05、ADR-12/14 |
| INT-DTS-02 | 集成（共享资源表） | 占用表输入缺（原理图/选型）；UNK-SHR-05/06/07/08 | 关闭 UNK-SHR-05/06/07/08（原理图/PMIC/TRM/占用表） | schematic-analyst/共享 writer | SR-01/02/03、REQ-SHR-04 |

## 2. 平台 / 真机 / 镜像 / 法规 / 需求 / 待裁决 / 保留项（NR-01…NR-30）

| 编号 | 类别 | 原因 | 解锁条件 | 责任人 | 影响 |
|---|---|---|---|---|---|
| NR-01 | 平台构建（DTS） | 6 份 `dts/rv1126-poc-*.dtsi`（323 行）仅文本草稿，未调用 dtc、无平台 DTS 上下文 | 提供内核树/交叉与 dtc 上下文 + CR-W1 裁决后编译 | 共享 writer（经 CR）/ build-engineer | INT-DTS-01/02；M3-EV-02/09；SR-03 |
| NR-02 | 平台构建 / 镜像 | PoC 仅主机 `-c` 编译（ADR-02/13）；未交叉编译内核/uboot/rootfs、未链接固件、无镜像；官方整包 SDK 未取得（manifest 未核实点） | 取得 SDK 整包/工具链 + 板级配置；交叉构建并归档产物 hash（NR-21） | build-engineer / driver-engineer | §7.2 可重复构建；发布产物缺 |
| NR-03 | 真机 / bring-up | 无真机/样机（Q-34 已删）、无烧录/串口/adb 环境 | 提供真机 + 烧录/串口/adb 环境（人工） | 人工 / 用户 | 全部 ST-\*、P-06 烧录 |
| NR-04 | 发布门禁（烧录/回滚） | 无镜像、无真机；未执行人工烧录与回滚演练（无回滚后抽测） | 镜像（NR-02）+ 真机 + 人工执行并归档执行人/日志/结果 | 人工 / 用户 | §7.2 第 3 条；M6-EV-08 未满足 |
| NR-05 | 镜像 / OTA（OUT） | PoC 范围外（D-10 无 OTA）；无 OTA 设计与实现 | 量产阶段重启评估 | 产品 / 用户 | REQ-SYS-07（OUT）；S6 镜像 |
| NR-06 | 真机 / 实测 | 无真机/仪器（电流表/示波器/温箱/射频）；选型/datasheet 缺；CR-W1 未裁决 → 全部 ST-*（真机集成、板级、soak/稳定性/性能/功耗/热/吞吐/枚举/充放电/关机）NOT_RUN | 真机 + 仪器 + 选型/datasheet + UNK 闭合 + CR 裁决 | 人工 / 用户 + datasheet-researcher | M5-EV-04（未满足，waiver 已接受）；22 条 NOT_RUN REQ |
| NR-07 | 真机 / 故障恢复 | 仅 host 合成注入 8/8 已执行；真机故障注入（掉电重启、低电关机、过温、存储异常）NOT_RUN | 真机 + 仪器 + 阈值/时序来源 | 人工 / 用户 | M5-EV-05 保留（已接受） |
| NR-08 | 安全 / 镜像检查 | 无镜像/无真机；只能做 host 静态检查（无默认口令/无明文凭据） | 有镜像后人工检查凭据不落盘/出厂态无残留/调试接口 + 静态扫描归档 | 人工 / hw-reviewer | REQ-WIF-04/11；M6-EV-11 保留 |
| NR-09 | 法规 / 量产 OUT | PoC 范围外（Q-31 删除等）；无产测分支、无认证资料 | 量产阶段重启评估 | 产品 / 合规 / 用户 | REQ-WIF-10、USB-09/10、BAT-07、SYS-08/11 |
| NR-10 | 需求（NOT_RUN 22 条） | PoC 不验证真机行为（`trace.md` §10） | 真机/仪器/选型/CR；逐条见 matrix 对应行 | 人工 / 用户 | REQ-CAM-01/03/04/05/08、AUD-01/03、WIF-01/03/05/06、USB-01/02/03/05/07/08、BAT-06、SYS-01/02/03/04 |
| NR-11 | 需求（OUT 10 条） | PoC 范围外（Q-41/Q-25/Q-29/Q-31/Q-31/D-10/D-11/D-12 等） | 量产阶段重启评估 | 用户 / 产品 | REQ-CAM-12、AUD-04、IMU-05、WIF-10、USB-09/10、BAT-07、SYS-07/08/11 |
| NR-12 | CR 待裁决 | CR-W1-01: PWM 通道归属（pwm0/pwm2/pwm3；LED 形态 gpio vs pwm）仅登记未裁决 | architect 审依据 → 共享 writer 经 CR 串行裁决合入并记基线 hash | architect + 共享 writer | INT-LED-03、INT-DTS-01/02；REQ-LED-06；UNK-LED-03/05、SR-03 |
| NR-13 | CR 待裁决 | CR-W1-02: i2c1 多 sensor + IMU/电量计总线归属仅登记未裁决 | 同上 | architect + 共享 writer | INT-CAM-05、INT-IMU-04、INT-BAT-04、INT-DTS-01/02；REQ-SHR-04 |
| NR-14 | CR 待裁决 | CR-W1-03: SDIO pinmux 组 + USB `vup-gpios` 引脚占用仅登记未裁决 | 同上 | architect + 共享 writer | INT-WIF-05、INT-USB-04、INT-DTS-01/02 |
| NR-15 | 开放 UNK | UNK-AUD-08: `aud_prio_t` 业务优先级取值未确认（Q-25 降级占位；仅 `AUD_PRIO_UNKNOWN` 缺省） | 产品确认优先级取值表并登记来源 | 用户 / 产品 | INT-AUD-01；REQ-AUD-02/05；P-AUD-05 |
| NR-16 | 开放 UNK | UNK-IMU-09: WHOAMI 是否可为 0（哨兵 P-IMU-05）、SoC/驱动是否提供 IRQ 硬件时间戳（P-IMU-04）未核实（选型未定） | 选定 datasheet/驱动源码核实；若提供硬件时间戳则开条件 follow-up | datasheet-researcher / sdk-explorer | INT-IMU-03；REQ-IMU-03/07 |
| NR-17 | 开放 UNK（其余 34 条，共 36 条） | 无来源/未选型/未量测（`unknowns.md` v0.2：UNK-CAM-06/07/08/09/10、UNK-AUD-04/05/06/07、UNK-IMU-04/05/06/07/08、UNK-LED-03/04/05、UNK-WIF-05/06/07/08、UNK-USB-04/05/06、UNK-BAT-04/05/06/07、UNK-SHR-05/06/07/08 等开放项） | 逐条按 `unknowns.md` 验证方法与关闭条件关闭（datasheet 页/原理图/TRM/实测） | datasheet-researcher / schematic-analyst / 用户 | 对应各模块集成项与真机项；不得以占位值当产品值 |
| NR-18 | 文档 / 审查缺口 | `rkwifi/bcmdhd/` 未审阅（文档级）；仅 `docs/design/notes/wif-bcmdhd-config.md` 配置建议（`rv1126_defconfig:152` 未启用） | 派 sdk-explorer/hw-reviewer 审阅并归档（配合真机 WIF） | sdk-explorer / hw-reviewer | WIF 真机链（INT-WIF-06）；WP-S3-WIF-05（文档级） |
| NR-19 | 文档偏差 | `docs/test/cases/<模块>.md` 与 `docs/test/matrix.md` 未落盘（M4 保留项①已接受；S5 以 `docs/integration/*` 承接，M5 接受） | 后续补齐或维持已接受偏差；本发布以本册登记 | test-engineer / lead | M4-EV-08；C4 人工步骤清单缺 |
| NR-20 | 复核缺口 | W3 minor 修复（`4b008d2`）后无 fresh reviewer delta 复核（非阻断 minor） | 如需补派 hw-reviewer 对 delta 复核 | lead / hw-reviewer | M3-EV-07 保留（已接受） |
| NR-21 | 证据缺口 | 对象产物 hash 未归档（M3-EV-02 / M4-EV-06）：主机 `-c` 对象写 mktemp 后丢弃；以源码 sha256 + 可复现命令替代 | 交叉/链接构建时归档对象 hash | build-engineer | M3-EV-02、M4-EV-06、M6-EV-09 保留（已接受） |
| NR-22 | 复核缺口 | S5 无 hw-reviewer 集成风险复核（M5-EV-10 未满足；M5 签批接受不补，沿 S4 先例） | 如需补派 hw-reviewer 做集成风险复核（SR-08 权威源、跨模块并发/共享资源） | lead / hw-reviewer | M5-EV-10 未满足（已接受）；保持未满足 |
| NR-23 | 复核缺口 | S4 无 driver-engineer 独立复核，且 `e60cc06` 改 2 个 `src/` 文件超 M3 §5 写入范围（`src/imu/imu_queue.c`、`src/audio/aud_types.h`）；M4-EV-12 未满足已接受 | 如需补派 driver-engineer 复核 | lead / driver-engineer | M4-EV-12 未满足（已接受） |
| NR-24 | 测试缺口 | 45 项非 HFI 集成项未在 S5 横向重跑（仅引用 S4 42/42 UT 基准；M5 签批接受不做） | 如需 host 横向重跑由 lead 另派 test-engineer | lead / test-engineer | M5-EV-01/11 保留（已接受）；§1 45 项 NOT_RUN |
| NR-25 | 测试缺口（M5 waiver） | M5-EV-04 真机/soak/稳定性/性能/功耗/热/吞吐实测缺失（PoC NOT_RUN） | 真机 + 仪器 + UNK 闭合 + CR 裁决后补测 | 人工 / 用户 | 保持“未满足（已接受/waiver）”；不可量产发布 |
| NR-26 | 文档偏差 | 路径偏差：`docs/integration/*` 与 `docs/evidence/test/*` 偏离 plan §8.1（`docs/test/matrix.md`、`docs/evidence/system/`）；M5 签批接受 | 已定稿（`plan.md` v0.2 §10）；无需补件 | architect / lead | M5-EV-11；C4/C6 路径引用 |
| NR-27 | 证据缺口 | 仅终轮 log 归档（S4 “三轮一致”无逐轮归档，M4 保留项已接受） | 后续如需归档全轮次 | test-engineer | M4-EV-01/04 保留（已接受） |
| NR-28 | 测试缺口 | 无 gcov/覆盖率/分支覆盖报告（M4 保留项已接受；仅用例遍历 + 断言计数） | 如需覆盖率报告另派 test-engineer | test-engineer | M4-EV-07；S4 LED/WIF 覆盖目标 |
| NR-29 | 复核缺口 | AUD lock-free 断言（`src/audio/aud_types.h`）无独立复核（M4 保留项已接受） | 如需补派复核 | lead / hw-reviewer | M4-EV-10 保留（已接受） |
| NR-30 | 归档 | 本轮 M5 v0.2 同步与 S6 发布工件未提交 git（本轮范围不提交） | lead 安排显式文件提交；提交后以新 commit 为准 | lead | 发布工件与门清单归档（`manifest.md` commit 链） |

## 3. 已接受保留项承接（M3 / M4 / M5 → S6）

| 来源 | 保留项 / 未满足项 | 现状 / 处置 | 对本发布的影响 |
|---|---|---|---|
| M3 | EV-02 无对象产物 hash（以源码 sha256 + 可复现命令替代） | 延续（NR-21） | 无固件产物 hash；源码 sha256 见 `manifest.md` §4 |
| M3 | EV-07 W3 minor 修复后无 delta 复核 | 未补（NR-20） | 非阻断；W3 复核轮次 1 出口=通过 |
| M3 | EV-09 DTS-01 dtc/DTB NOT_RUN + CR-W1-01…03 待裁决 | 未闭（NR-01、NR-12…14） | DTS 仅草稿、SR 无硬件数值 |
| M3 | AUD 断言 follow-up + S4 并发/交替覆写用例 | **已于 S4 闭合**（`e60cc06`：`src/audio/aud_types.h` `_Static_assert`；UT-AUD-05 / UT-IMU-03/04 PASS） | 无残余 |
| M3 | ADR-15…17 转 `accepted` | 已闭（`decisions.md` v0.9） | — |
| M4 | `docs/test/cases/<模块>.md` 与 `docs/test/matrix.md` 缺失 | 未补（NR-19） | 人工步骤清单缺 |
| M4 | 无覆盖率/分支覆盖报告 | 未补（NR-28） | — |
| M4 | 证据路径偏差（`docs/evidence/test/*`）+ 仅终轮 log | 偏差已接受（NR-26/27） | 证据引用 `docs/evidence/test/*` |
| M4 | 2 个 `src/` 变更超范围且无 driver-engineer 复核（EV-12 未满足已接受） | 未补（NR-23） | 保持“未满足（已接受）” |
| M4 | S4 无独立 hw-reviewer 复核 | 延续（NR-22 亦无集成复核） | 无独立复核记录 |
| M4 | AUD lock-free 断言无独立复核；开放 UNK；`rkwifi/bcmdhd/` 未审阅 | 未补（NR-15…18、NR-29） | 开放项延续 |
| M5 | EV-04 真机/板级/soak/稳定性/性能/功耗/热/吞吐实测 NOT_RUN（waiver） | 保持“未满足（已接受/waiver）”（NR-25） | **不可作为量产发布** |
| M5 | EV-10 无 hw-reviewer 集成风险复核（未满足已接受） | 不补（NR-22） | 保持“未满足（已接受）” |
| M5 | 45 项非 HFI 未横向重跑 | 接受不做（NR-24） | `matrix.md` 45 项 NOT_RUN |
| M5 | 路径/文档偏差接受 | 定稿（NR-26；`plan.md` v0.2 §10） | 采用 `docs/integration/*`、`docs/evidence/test/*` |
| M5 | CR-W1-01…03 阻塞 NOT_RUN | 接受（NR-12…14） | 阻塞项保持 NOT_RUN |
| M5 | host 注入缝口径（仅 SYS/AUD/WIF 共享 `fault_inject`；未新增 `src/**` 注入点） | 接受；`record.md` §4 明示 | host PASS 不构成真机结论 |
| M5 | 本清单 v0.2 待提交；`matrix.md` HFI 口径差 | 矩阵 v0.2 已同步（8 主机侧已执行 / 45 NOT_RUN）；提交待办（NR-30） | — |

## 4. 声明

- 本册是 **PoC-0.1** 的完整 NOT_RUN/OUT/待裁决/保留项登记；**所有真机、板级、镜像、OTA、法规、实测项均未执行，不得因 M5（附条件）或 M6 于 2026-12-27 签批（PoC 限定）通过而改写为 PASS**。
- **M6 通过仅代表 PoC 流程验证发布门禁通过，不代表可量产发布**；量产发布前须关闭本册中与真机/镜像/CR-W1/UNK/法规相关的全部条目，或取得针对每项的书面风险接受。
