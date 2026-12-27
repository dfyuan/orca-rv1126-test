# W3 复核记录（CAM-01…05 + WP-S3-DTS-01）· 轮次 1（2026-12-27）
- 范围/路径: Full（13 个 CAM 文件 + 6 dtsi/323 行；触发 CAM-03 时序/顺序 + DTS-01 最高）；只读，未改任何文件。
- 实读: src/camera/{cam_profile.h,cam_error.h,cam_error.c,cam_profile_gen.c,cam_seq.h,cam_seq.c,cam_hal_mock.c,cam_seq_run.c,cam_load.h,cam_load.c,cam_temp_hook.h,cam_temp_hook.c} + profiles/ov4689_reference.csv；dts/rv1126-poc-{led,cam,imu,wif,usb,bat}.dtsi；design.md v0.7 §1-3/§10-12、decisions.md v0.5、unknowns.md v0.7、shared-resources.md v0.6、trace.md、requirements-assessment.md v0.5、handoff.md v0.8；docs/evidence/build/2026-12-27-w3/{compile.log,notes.md}；基线抽查 K:arch/arm/boot/dts/rv1126.dtsi:1150-1194,1237,2558-2609 与 rv1126-evb-v10.dtsi:1277-1314。
- 证据: compile.log 记 gcc 13.3（-Werror；含 -Wconversion）44 objects exit 0 / 0 warnings（只读未重跑）；dtc/DTB NOT_RUN；S4 UT NOT_RUN。

## 按 WP / 触发项结论
| 项 | 结论 | 依据 / 保留 |
|---|---|---|
| CAM-01 | PASS | schema/来源校验覆盖空值须 UNK/P 标记、known 数值须 K:/OTHER 来源（cam_error.c:96-154,156-193）；边缘见 m-2。 |
| CAM-02 | PASS | 生成器纯 C11 无分配、输出确定、行分组/列数/转义/缓冲上限受检（cam_profile_gen.c）；CSV 数值/时序/参数全 UNK 且带来源列，version=1 仅 schema 版本，sensor=UNKNOWN 非选型，不会被当产品值；保留 m-2/m-3。 |
| CAM-03（触发） | PASS | 默认规则 A-CAM-01 rank 严格递增、仅 repeatable 可连续重复（cam_seq.c:10-16,98-138）；原地有限重试，首个最终失败即 CAM_ERR_HAL 中止且不调后续步、不合成抓拍/停止（cam_seq_run.c:82-141）；无 delay/pulse/timeout/retry 字面值；超时仅 timeout.known 且 mono_clock 已安装时测量（cam_seq_run.c:89-104）；未配置重试=单次尝试+cfg_missing（:77-80,118-119）。保留：delay 仅数据不执行、超时为调用后测量（同步 HAL 不能抢占阻塞，真机 NOT_RUN），与头注释一致。 |
| CAM-04 | PASS | mock 历史/注入有界，耗尽与取整安全（cam_hal_mock.c:14-53,107-116）；执行器统计/日志参数一致（事件号冲突见 m-1）。 |
| CAM-05 | PASS | load 校验 schema/来源/版本/顺序，失败回退全 UNK 内置 profile 并带 cause（cam_load.c:94-127）；trace 导出 profile/version/sensor/driver/来源/步骤/参数（:129-153）。temp_hook 无阈值、只消费等级，BAT 为单一权威（SR-10），与 WIF 同模式。保留：BAT 会发布 UNKNOWN（bat_thermal.c:65,72），CAM 按 UNKNOWN_EVENT 拒绝并保留旧等级（fail-safe 但日志语义偏误）；镜像枚举无编译期对齐校验（同 WIF 已接受模式）。 |
| DTS-01 | PASS（有保留） | 6 文件 323 行；去注释后仅节点/status/compatible/label 引用，硬件字面值 0 命中；K: 引用全在 arch/arm/boot/dts（arm64/rv1126b 0 命中）；UNK/P/A/ADR/SR/CR 编号均存在；CR-W1-01↔led、-02↔cam/imu/bat、-03↔wif/usb 对应正确；usb 重标 u2phy_otg 与 K:evb-v10:1280 同形（已核基线）。保留：dtc NOT_RUN；CR-W1-01…03 待裁决，SR-03 占用表仍 UNK-SHR-07；草稿未合入/不编 DTB。 |
| 跨切面 | PASS | src/common 用法正确（evt_log/mono_clock/fault_code_t/COMMON_UNKNOWN_TAG）；cam_status_t 符合 design §3.5；无越界/未初始化/资源泄漏（生成器栈约 8KB、缓冲边界受检；mock 环/注入边界受检）。 |

## Findings（无 critical/major）
1. [minor] **EVT_MOD_CAM 事件号重叠** — location: src/camera/cam_seq.h:178-183、src/camera/cam_temp_hook.h:34-35（发射点 cam_seq_run.c:23、cam_temp_hook.c:15）
   issue/evidence: 同一 EVT_MOD_CAM 下 id=1/2 同时是 STEP_OK/STEP_RETRY 与 CAM_TEMP_LOG_LEVEL/REJECTED，arg 编码与 fault 不同；evt_log_format 只打印 mod/evt 数值（evt_log.c:98-101）；其余模块均单一唯一 id 表（wif_types.h:82-94、bat_types.h:81-92）。
   impact: CAM-10/REQ-SYS-06 日志解码歧义，不影响运行行为。fix: 合并为单一 cam log id 枚举（seq 1..6、temp 改 7/8）或明确区分字段。
2. [minor] **known 值未排除 UNSET 哨兵/结构一致性未校验** — location: src/camera/cam_profile.h:27-29、src/camera/cam_error.c:105-121、src/camera/cam_profile_gen.c:146-164（影响 cam_seq_run.c:99-103）
   issue/evidence: validate_ns_value/validate_u32_value 接受 known=true 且 ns/value==UNSET，未要求 known 时 unknown_ref==NULL 或 !known 时值为 UNSET；parse_num_token 接受 18446744073709551615 为 known timeout；version（cam_profile_gen.c:408-411）与 retry（cam_seq.c:140-147）均显式拒绝哨兵。
   impact: 畸形/错标来源 profile 可声明 timeout known 但 (t1-t0)>UINT64_MAX 永不成立；边缘输入。fix: 校验与生成统一拒绝 known==哨兵并校验结构一致性。
3. [minor] **WP-S3-CAM-02 出口证据“生成产物 + log”未归档** — location: docs/evidence/build/2026-12-27-w3/compile.log:27-39,121-140；依据 handoff.md:27
   issue/evidence: 证据只含 7 个 .c 编译与 CSV sha256，无 ov4689_reference.csv 生成 C 或生成器运行/编译日志（notes.md:8 自测未入库）。
   impact: 生成→可编译 profile 路径无归档证据（S4 单测将覆盖），非代码缺陷。fix: S4 前补生成+编译日志或由 lead 豁免。
4. [nit] **来源规则两份实现** — location: src/camera/cam_error.c:90-112 ↔ src/camera/cam_profile_gen.c:99-112
   issue: source_is_sourced/metadata_source_ok 复制一份且已有分歧（版本 UNSET 仅生成器拒绝）；建议抽共享 helper 防漂移。

## W3 出口结论
- 计数: critical 0 / major 0 / minor 3 / nit 1；CAM-01…05 = 5/5 通过（保留见上）；DTS-01 通过（保留: dtc/DTB NOT_RUN、CR-W1-01…03 待裁决）。
- 出口建议: **可过（非阻断 minor 留 S4/delta 处理）**；R-2/R-3 通过（无无来源硬件字面值；CR-W1-02 占位语义保持）；不重开已接受项（A-CAM-01、P-CAM-01…03、WIF 同模式温度 hook）。轮次=1（W3）。
