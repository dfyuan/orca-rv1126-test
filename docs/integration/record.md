# S5 集成执行记录（PoC 口径）· docs/integration/record

- 版本: v0.1（2026-12-27，**S5 主机侧子集已执行**）；写者: test-engineer（#low）；owner: embedded-architect
- 上游: `docs/integration/plan.md` v0.1、`docs/integration/matrix.md` v0.1、`docs/evidence/test/2026-12-27-s4/run.log`
- 口径: 本记录仅覆盖 **host 侧可执行子集**（8 模块故障注入 + 42 UT 复跑）；真机/板级/硬件/soak/功耗/热/吞吐/枚举/OTA 全部 **NOT_RUN**，本记录不声称任何上板结果。矩阵 53 项状态列不改 PASS；本记录只标“主机侧已执行 / NOT_RUN”。

## 1. 本轮实际执行（环境/命令/结果）

- 环境: WSL Ubuntu 24.04.5 LTS（kernel 6.18.58.1-microsoft-standard-WSL2），gcc 13.3.0，C11 + pthread，`-Wall -Wextra -Wpedantic -Werror`。
- 命令 1（回归复跑）: `cd tests/host && make clean && make run` → `TOTAL: 42 UTs, passed=42 failed=0 assertions=2716`，exit 0；证据 `docs/evidence/test/2026-12-27-s5/run.log`（58 行）。未修改任何 S4 UT 断言。
- 命令 2（全量故障注入）: `cd tests/host && make fault_inj` → `TOTAL: 8 modules, passed=8 failed=0 checks=129`，exit 0；证据 `docs/evidence/test/2026-12-27-s5/fault_inj_all.log`（61 行）。
- 命令 3（逐模块）: `./build/fault_inj <SYS|LED|CAM|AUD|IMU|WIF|USB|BAT>` → 各 exit 0；证据 `docs/evidence/test/2026-12-27-s5/fault_inj_<mod>.log`（16–19 行/份）。
- 新增/修改（仅写范围内）:
  - 新增 `tests/host/fault_inj_main.c`（700 行）：独立故障注入驱动（非 42 UT 二进制成员）。
  - 修改 `tests/host/Makefile`（43 行；+11/-1）：新增 `fault_inj` 目标，`run`/42 UT 不变。
  - 新增 `docs/evidence/test/2026-12-27-s5/{notes.md,run.log,fault_inj_all.log,fault_inj_{sys,led,cam,aud,imu,wif,usb,bat}.log}`。
  - 未改 `src/**`、`dts/**`、`docs/design/**`、`docs/requirements*`、`docs/integration/{plan,matrix}.md`。

## 2. 波次执行状态（plan §3 W1–W6）

| 波次 | 模块 | 本轮主机侧执行 | 仍 NOT_RUN / 未开始 |
|---|---|---|---|
| W1 | LED + SYS | HFI-SYS、HFI-LED 各 1 条故障注入（host PASS） | LED/SYS 横向集成项（INT-SYS-01…05、INT-LED-01…03）：仅 S4 UT 基准，未在 S5 重新执行；LED 硬件/PWM/GPIO 缺硬件 + CR-W1-01 |
| W2 | BAT + USB | HFI-USB、HFI-BAT 各 1 条故障注入（host PASS） | INT-X-01…03、INT-USB-01…04、INT-BAT-01…04：S4 基准未重跑；充电/枚举/供电切换缺真机与 UNK-USB-04/05/06、UNK-BAT-04/05/06 |
| W3 | IMU + AUD | HFI-IMU、HFI-AUD 各 1 条故障注入（host PASS） | INT-IMU-01…04、INT-AUD-01…04：S4 基准未重跑；板上触发/回环/录放缺真机与 UNK-IMU-04/05、UNK-AUD-04/06/07 |
| W4 | CAM + 共享顺序 | HFI-CAM 1 条故障注入（HAL 注入/重试/预算耗尽，host PASS） | INT-CAM-01…05、INT-SYS-05、INT-DTS-01/02：sensor 上电/首帧/长时录像缺真机；总线/CR-W1-02、dtc/DTB |
| W5 | WIF | HFI-WIF 1 条故障注入（connect NACK + erase 失败，host PASS） | INT-WIF-01…06、INT-X-08：S4 基准未重跑；配网/吞吐/共存缺真机 + CR-W1-03、UNK-WIF-05/06/07/08、SR-12 |
| W6 | 全系统 | 8/8 模块 HFI host PASS（C5 主机部分） | 跨模块横向集成重跑、soak/稳定性/功耗/热/真机故障注入缺真机与仪器 |

## 3. 53 项矩阵逐项标记（沿用 `matrix.md` 编号；本轮状态不变，均不为 PASS）

| 分组（matrix 节） | 逐项标记（条目=本轮结论） |
|---|---|
| SYS/共享（§1，13） | INT-SYS-01 NOT_RUN；INT-SYS-02 NOT_RUN；INT-SYS-03 NOT_RUN；INT-SYS-04 NOT_RUN；INT-SYS-05 NOT_RUN；INT-X-01 NOT_RUN；INT-X-02 NOT_RUN；INT-X-03 NOT_RUN；INT-X-04 NOT_RUN；INT-X-05 NOT_RUN；INT-X-06 NOT_RUN；INT-X-07 NOT_RUN；INT-X-08 NOT_RUN |
| LED（§2，3） | INT-LED-01 NOT_RUN；INT-LED-02 NOT_RUN；INT-LED-03 NOT_RUN |
| CAM（§3，5） | INT-CAM-01 NOT_RUN；INT-CAM-02 NOT_RUN；INT-CAM-03 NOT_RUN；INT-CAM-04 NOT_RUN；INT-CAM-05 NOT_RUN |
| AUD（§4，4） | INT-AUD-01 NOT_RUN；INT-AUD-02 NOT_RUN；INT-AUD-03 NOT_RUN；INT-AUD-04 NOT_RUN |
| IMU（§5，4） | INT-IMU-01 NOT_RUN；INT-IMU-02 NOT_RUN；INT-IMU-03 NOT_RUN；INT-IMU-04 NOT_RUN |
| WIF（§6，6） | INT-WIF-01 NOT_RUN；INT-WIF-02 NOT_RUN；INT-WIF-03 NOT_RUN；INT-WIF-04 NOT_RUN；INT-WIF-05 NOT_RUN；INT-WIF-06 NOT_RUN |
| USB（§7，4） | INT-USB-01 NOT_RUN；INT-USB-02 NOT_RUN；INT-USB-03 NOT_RUN；INT-USB-04 NOT_RUN |
| BAT（§8，4） | INT-BAT-01 NOT_RUN；INT-BAT-02 NOT_RUN；INT-BAT-03 NOT_RUN；INT-BAT-04 NOT_RUN |
| DTS/共享（§9，2） | INT-DTS-01 NOT_RUN；INT-DTS-02 NOT_RUN |
| HFI（§10，8） | INT-HFI-01 主机侧已执行；INT-HFI-02 主机侧已执行；INT-HFI-03 主机侧已执行；INT-HFI-04 主机侧已执行；INT-HFI-05 主机侧已执行；INT-HFI-06 主机侧已执行；INT-HFI-07 主机侧已执行；INT-HFI-08 主机侧已执行 |

计数：主机侧已执行 8（均 HFI）；NOT_RUN 45；PASS 0 / FAIL 0 / BLOCKED 0（矩阵状态列未改）。

## 4. Host-side HFI 结果汇总（C5；每模块 1 行）

| HFI | 模块 | 注入缝/注入点 | 观察（降级/错误码/计数） | 还原 | 结论 | 证据 |
|---|---|---|---|---|---|---|
| INT-HFI-01 | SYS | `fault_inject` 点 `watchdog.timeout`（`watchdog_policy_hook`） | `expired=true`、`code=FAULT_TIMEOUT`、`fired=1`；one-shot 后 false | disarm → `expired=false` | PASS（14 checks） | `fault_inj_sys.log` |
| INT-HFI-02 | LED | `led_sink_guard` 虚拟时钟阻塞 sink（LED 无 `fault_inject_point_t`） | `COMMON_ERR_BLOCKED`、`violations=1`、`SINK_BLOCKED/FAULT_BLOCKED` | sink 步进 0 → 下一次 post OK | PASS（8 checks） | `fault_inj_led.log` |
| INT-HFI-03 | CAM | `cam_hal_mock_inject` step 2 `CAM_HAL_FAIL` | times=2 → 重试恢复 `steps_ok=5/retries=2/hal_calls=7`；times=3 → `CAM_ERR_HAL`、`current_index=2`、后续步骤未执行 | clear → 重跑 `CAM_OK` | PASS（18 checks） | `fault_inj_cam.log` |
| INT-HFI-04 | AUD | `fault_inject` 点 `aud.open`（`aud_sm_cfg.inject_reg`） | times=1 → `READY`（`hal_failures=1/hal_retries=1`）；ALWAYS → `AUD_ERR_HAL`、`ERROR`、muted、`last_fault=FAULT_HAL` | disarm → 新 `aud_sm_open` OK | PASS（16 checks） | `fault_inj_aud.log` |
| INT-HFI-05 | IMU | `imu_hal_mock_set_chip_id` 错 ID、`set_read_status` 总线错、坏长度报告 | `IMU_ERR_ID`/`DISABLED`/gate closed/`ID_MISMATCH`；`IMU_ERR_BUS`/`ERROR`；`IMU_ERR_LEN`/`err_len=1` | 正确 ID+`IMU_OK` → 新 probe `READY` | PASS（15 checks） | `fault_inj_imu.log` |
| INT-HFI-06 | WIF | 内嵌 `fault_inject` 点 `wif.ops.connect`、`wif.cred.erase` | connect NACK → `RECONNECTING`/`connect_fail=1`；erase NACK → `COMMON_ERR_IO`、`FAILED`、`cred_invalid`、blob 保留 | 到期 tick + 成功后 `CONNECTED`；二次 erase → `UNPROVISIONED` | PASS（20 checks） | `fault_inj_wif.log` |
| INT-HFI-07 | USB | power sink 返回 `COMMON_ERR_IO`；VBUS 抖动/取消样本流 | `DETACHED`+`report_pending=true`+`reports_failed=1`；bounce=1/cancel=1 | sink 恢复 OK → 重试送达、`pending=false` | PASS（23 checks） | `fault_inj_usb.log` |
| INT-HFI-08 | BAT | `bat_charger_mock_set_status` 非法组合；`set_nack` | `BAT_ERR_ILLEGAL_STATUS`/`FAULT`/`UNKNOWN`/`illegal_status=1`；`BAT_ERR_CHARGER`/状态保持/`read_faults=1`/`FAULT_HAL` | 清 NACK → 下次 poll `CHARGING`/`EXTERNAL` | PASS（15 checks） | `fault_inj_bat.log` |

说明：仅 SYS/AUD/WIF 存在 `fault_inject_point_t`；LED/CAM/IMU/USB/BAT 使用各模块既有 mock 注入缝（不新增 `src/**` 注入点）。

## 5. 剩余 NOT_RUN 与解锁条件

- 真机/板级/仪器（ST-\* 全部、soak/功耗/热/吞吐/枚举/充放电/关机实测）：缺真机与仪器，人工执行（plan §5）。
- 硬件选型/datasheet（UNK-CAM-06/07/08、UNK-AUD-04/05/06/07、UNK-IMU-04/05/06、UNK-BAT-04/05/06/07）：datasheet-researcher/用户。
- 共享数值与占用表（UNK-SHR-05/06/07/08）+ CR-W1-01/02/03 裁决（PWM/i2c1/SDIO pinmux）：schematic-analyst/architect；dtc/DTB 未编（INT-DTS-01/02）。
- 45 项非 HFI 集成项：本轮未在 S5 重新执行（仅 S4 42/42 UT 基准引用）；如需 host 横向重跑须 lead 另派。

## 6. 与 M5-EV 候选物证对应（plan §7）

- M5-EV-02（执行记录）：本文件建立（host 子集）；真机/人工记录仍缺。
- M5-EV-03（每模块 ≥1 条主机 HFI，8 模块）：**本轮满足 host 侧**（8/8 PASS，`docs/evidence/test/2026-12-27-s5/`）。
- M5-EV-05（故障注入与恢复）：host 部分已执行（掉线/错误码/恢复）；掉电重启/低电/过温/存储异常真机部分仍 NOT_RUN。
- M5-EV-06（缺陷单/修复记录）：本轮 host HFI 0 缺陷；无 src 修复（真机缺陷未知）。
- M5-EV-01 形式维持（矩阵仍全 NOT_RUN）；M5-EV-04/07/08/09/10/11/12 状态不变（见 plan §7；M5-EV-11 中“host C5 未执行/未派发”一项可更新为本轮已执行，仍需 M5 签批记录偏差）。
- 注意：本执行不改变 CR/DTS/SR 前置；真机项解锁条件仍如 plan §5。

## 7. 缺陷（DEF）与遗留

- 本轮 host 故障注入与 42 UT 复跑 **DEF 0**；驱动首跑 2 处失败均为用例断言假设错误（LED 时钟计数、CAM mock history 未重置），已修正驱动并复跑 8/8 PASS，不改 `src/**`。
- 待 lead 处理：M5 签批时接受 `docs/integration/*` 与 `docs/evidence/test/*` 路径偏差；确认是否在 S5 追加 45 项非 HFI 的 host 横向重跑；真机/仪器条件是否提供。
