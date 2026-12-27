# hw-review · S3 W2 实现复核记录（轮次=1 for W2）

- 复核方: hw-reviewer（#max，只读）；日期: 2026-12-27；被审: W2 已提交代码（AUD/IMU/WIF/USB/BAT）+ FU-W2-01/02；依据: design.md v0.6 §4/§5/§7/§8/§9/§12（G-W2-1…8）、unknowns.md、shared-resources.md §3.3/§4（SR-08/09、CR-W2-01/02）、decisions.md ADR-15/16/17、trace.md、docs/requirements-assessment.md v0.5
- 路径: full（高触发: ISR/并发/电源/凭据/启动链）；方法: 实读全部 W2 源文件与头文件 + 相关设计段落；`tests/host` 不存在（S4），未执行任何构建或测试；结论只基于代码与文档
- 实读清单: src/audio/{aud_ring,aud_sm,aud_gain_map,aud_hal_mock}.c + aud_{types,ops,sm}.h + gain_map_tbl.c；src/imu/{imu_irq,imu_queue,imu_events,imu_report,imu_probe,imu_hal_mock}.c + imu_types.h；src/wifi/{wif_sm,wif_cred,wif_prov,wif_link,wif_ops_mock,wif_cred_mock}.c + wif_{types,ops,cred,prov,link}.h；src/usb/{usb_vbus_sm,usb_power_if,usb_desc,usb_desc_tbl}.c + usb_types.h；src/battery/{bat_chg_sm,bat_thermal,bat_lowbat,bat_gauge,bat_hal_mock,bat_gauge_mock}.c + bat_types.h；src/common/{power_evt.h,common_types.h,common_types.c,mono_clock.h,mono_clock.c}（+evt_log.c:35 抽查）
- 未覆盖/缺事实: 真机 IRQ 抢占与优先级、DMA/cache 一致性、DTS 引脚/时钟（W3/DTS-01）、镜像检查（NOT_RUN）；S4 单测与两线程压测未执行

## 1. 触发项结论

| 触发项 | 结论 | 依据 |
|---|---|---|
| AUD-03 ring | PASS（共用 minor F-3） | `aud_ring.c:101-179`: 单生产者 `head` release 发布 / 单消费者 `tail=(idx<<1)|busy` CAS；满时 DROP_OLDEST 与 pop 认领 CAS 作用于同一原子、仅一方获胜，失败方重读重判（:129-139, :158-171）；busy 置位时生产者丢新并计 overflow，不自旋（:120-125）；无 ABA（64 位自由递增索引不回绕）、无 torn（64 位原子）、无 Double-write（busy 槽不可被覆写且 `h%cap != t%cap`）；内存序正确（head release/acquire、tail release/acquire-acq_rel 交接）。注: DROP_OLDEST 遇 busy 丢新非丢旧，已在 `aud_types.h:236-238` 写入契约，有界且 ISR 安全，接受 |
| IMU-03 | **FAIL（2 major）** | `imu_irq.c:57-95` ISR 仅 读时钟→gate(acquire, `:68`)→拷贝(`imu_queue.c:62` 限长到 slot_bytes)→token/head 提交→计数，无锁/无分配/无 IO/不解析；`gate` 为 `_Atomic bool`（`imu_probe.c:11-16` release 写）；越界安全（`imu_queue.c:87,120-121`）。但覆写判定屏障缺失（F-1），且 ISR 调用的 `mono_clock_ns()` 非 ISR 安全（F-2） |
| WIF-01 | PASS | 退避/上限/去抖全来自 `wif_backoff_cfg_t`，未配置时落 `FAILED`+`COMMON_ERR_NOT_CONFIGURED` 不编造等待（`wif_sm.c:104-129`）；`attempts/failures` 有界；擦除先于回 `UNPROVISIONED`（:299-321）；无字面退避/超时值 |
| WIF-02 | PASS | `wif_cred.c` 无格式化/日志路径；blob 仅经 ops 传递，`load_buf` 以 volatile 擦除（:69-79）；mock 仅存调用方 RAM；`wif_prov.c` 与 `wif_sm.c` 日志只含状态/reason code；`wif_ops_mock.c:61` 只记长度；全仓无默认口令/内置密钥（R-7 维持 PASS） |
| USB-01 | PASS | `usb_vbus_sm.c` 窗口全来自 cfg，未配置边沿仅计数并返 `COMMON_ERR_NOT_CONFIGURED` 不改态（:195-199）；回稳定态取消、窗口满先确认再判新样本（:164-188）；上报失败单槽待重报、最新确认态覆盖（:38-64, :161-168）；非单调时间戳拒绝（:151-155, :218-222） |
| USB-03 | PASS | `usb_power_if.c:59-78` 仅单向 report，`source` 必须 `POWER_EVT_SRC_USB`（:63）、type_hint 范围校验；单写者绑定，异源二次绑定 `COMMON_ERR_BLOCKED`（:42-47）；`_Static_assert` 锁定唯一操作（:23-28）；无切换/限流接口；USB 不依赖 BAT 内部态 |
| BAT-01 | PASS | `bat_chg_sm.c:244-276` 唯一裁决入口 `bat_post_power_evt`，`bat_power_sink_ops()` 接地（:280-295）；充电器观测与 USB 上报一致才给 EXTERNAL/ON_BATTERY，冲突→UNKNOWN+计数；非法位组合→CHARGE_FAULT；`debounce_samples` 仅来自 cfg |
| BAT-03 | PASS | 阈值全来自调用方，空表→UNKNOWN+NOT_CONFIGURED 不判定（`bat_thermal.c:62-67`、`bat_lowbat.c:248-254`）；非法阈值拒绝（warn>=critical / shutdown>=warn / >100）；SHUTDOWN 永久锁存（:240-246, :200-204）；关机 4 步按枚举顺序 FLUSH→WIFI→PERIPH→POWER（`bat_types.h:412-418`、`bat_lowbat.c:51-62,121-159`）；超时/未配置/无时钟三档均记录后继续，单次 poll 推进一步，必达 POWER_OFF 无挂死 |
| FU-W2-01 | PASS（CR-W2-01 可关闭） | `power_evt.h` 唯一 `power_evt_t{source,present,type_hint}`+sink；USB/BAT 均类型别名、无字段扩展；USB 填 `POWER_EVT_SRC_USB`（`usb_vbus_sm.c:40-44`）、BAT 接地 `bat_post_power_evt`（`bat_chg_sm.c:280-295`）；字段一一对应 |
| FU-W2-02 | PASS（CR-W2-02 可关闭） | `common_types.h:9-20` `COMMON_ERR_IO` 追加在 `COMMON_ERR_BLOCKED` 之后，旧值 0..7 未重排、`COUNT` 8→9；`common_types.c:25-35` 名称表补 `[COMMON_ERR_IO]="IO"`；全仓无 `common_status_t` 条件 switch（仅名称表）；`wif_ops_mock.c:33`/`wif_cred_mock.c:27` 默认分支→`COMMON_ERR_IO`，`FAULT_HAL` 日志保留 |

## 2. Findings（Critical 0 / Major 2 / Minor 1 / Nit 1）

- **F-1 [major] IMU-03 队列 torn 判定在弱序内存模型下有洞（需补 seqlock 屏障）**
  - 位置: `src/imu/imu_queue.c:66-72`（写者）、`:110-129`（读者）
  - 依据: 写者 `token=0` 为 relaxed store（:66）且其后无屏障，紧接写 payload 与 `ts_ns/seq/raw_len/copy_len`（:67-71），最后 release 写 `head+1`（:72）；`token=0` 与后续写之间无顺序约束，弱序（ARMv7-A 目标）下新 payload 可先于 `token=0` 可见。读者两次 token acquire（:110, :124）夹 plain 读与 memcpy；消费者被套圈覆写时，可能在 token 仍读到旧值 `tail+1` 时读到新/撕裂数据而判有效；元数据非原子并发读写亦属 C11 数据竞争（32 位 ARM 上 `ts_ns` 可 64 位撕裂）。违背 `imu_queue.c:13` 自述 “No entry leaves the queue half-written”。
  - 影响: 仅“拷贝与覆写重叠”且弱序时触发；x86 TSO 单线程 mock 不可复现。无越界（`:87,:120-121` 限长），后果是撕裂/新旧混合记录当有效记录上报（时间戳/seq 错）→ 属触发项核心保证失效，定 major 而非 critical
  - 建议: 写者 `token=0` 后加 `atomic_thread_fence(memory_order_release)`（或改奇偶序号 seqlock）；读者第二次 token 读前加 `atomic_thread_fence(memory_order_acquire)`；元数据改 relaxed 原子或在注释声明 seqlock 约定；S4 补并发/交替覆写用例
- **F-2 [major] IMU-03 ISR 调用非 ISR 安全的 `mono_clock_ns()`（与线程侧共享非原子钳制状态）**
  - 位置: `src/imu/imu_irq.c:62-63,74,80,84`；实现 `src/common/mono_clock.c:5-10,33-45`
  - 依据: `mono_clock_ns()` 每次调用读-改-写静态 `s_last/s_has_last/s_regress`（非原子，自注 “Single-threaded by contract；no atomics”）；线程侧多处并发调用同一函数（`evt_log.c:35`、`bat_chg_sm.c:50`、`bat_lowbat.c:147,151`、`bat_gauge.c:153`、`led_sink.c:23,30`）。真机 IRQ 抢占线程中该函数时，32 位 ARM 的 64 位 `s_last` 两次写可撕裂，之后 `raw < s_last` 恒真 → 全系统时间戳钳到垃圾值、回归计数错。ADR-16 只裁定“handler 内取注入时钟”，未裁定该共享状态可被 ISR 并发写；`imu_irq.c:25-26` 仅声明“不重配时钟源”
  - 影响: host 单线程不可复现；真机为全局时间戳/单调性破坏（AUD/WIF/BAT 事件 ts 同源）。无内存/安全后果，定 major
  - 建议: 经 CR 改 `mono_clock.c` 为 ISR 安全（`_Atomic`+仅存最大值/CAS），或提供不写钳制状态的只读取值接口给 handler；修前在 `imu_irq.c` 头注列为未决条件并挂 follow-up，不得按“ISR 安全”记 PASS
- **F-3 [minor] 64 位原子无锁性未做编译期断言（ISR 可调用前提）**
  - 位置: `src/audio/aud_types.h:223-224`、`aud_ring.c:108-131`、`src/imu/imu_types.h:103,115-118`、`imu_queue.c:51-73`
  - 依据: push 在 ISR 语义下依赖 `_Atomic uint64_t`/`uint_fast64_t` 无锁（ARMv7-A ldrexd/strexd 成立，但换架构/编译选项落 libatomic 锁即破坏 ISR 安全），代码无断言
  - 建议: 加 `_Static_assert(ATOMIC_LLONG_LOCK_FREE == 2, ...)` 或初始化时 `atomic_is_lock_free()` 校验
- **F-4 [nit] `dropped_oldest` 计数早于覆写生效，可与实际交付重复计数**
  - 位置: `src/imu/imu_queue.c:57-58` vs `:110-137`
  - 依据: 套圈判定读 `tail` 后立即 +1；消费者若在覆写可见前完成 pop，同一条目既计 dropped 又计 popped（统计 ±1，仅观测面）
  - 建议: S4 按“近似计数”断言，或把计数移到 token 提交前后；不影响正确性

## 3. 结论

- Critical 0 / Major 2 / Minor 1 / Nit 1；触发项 7/8 通过（仅 IMU-03 不通过）；FU-W2-01/02 与 CR-W2-01/02 复核通过，可关。
- R-3 保留项: 全 W2 无无来源字面阈值/时序/退避/超时/采样率；`IMU_EVT_WIRE_VERSION/BYTES`、`BAT_PERCENT_MAX 100u`、`(idx<<1)|busy` 属 G-W2-8 免登记结构常量；`usb_desc.c:184` 的 `num_configurations==1u` 为 P-USB-01 模板结构常量，未见编造 wire 常量。
- 整理后无问题项: `aud_ring` DROP_OLDEST 遇 busy 丢新（契约内，接受）；wipe 用 volatile；canary/静态 grep 无明文；USB→BAT 单向无越界；BAT 关机序列不挂死。
- W2 出口建议: **条件通过** — 先关闭 F-1、F-2（`imu_queue.c` 两道屏障；`mono_clock` ISR 安全走 CR-W2-03 或只读接口），修后由 fresh reviewer 只复核 delta；若 lead/architect 书面裁定将两项转为真机阶段条件，方可放行。
- 建议 follow-up: FU-W2-03（IMU-03 并发收口: F-1 屏障 + F-2 mono_clock ISR 安全〔CR-W2-03, src/common〕+ S4 并发用例；验证方 hw-reviewer + test-engineer）。

轮次 = 1 for W2

---

# hw-review · S3 W2 复核记录（delta 轮，轮次=2 for W2（delta））

- 复核方: hw-reviewer（#max，只读，fresh reviewer）；日期: 2026-12-27；被审: FU-W2-03 delta（commit `3520301`；5 文件 +120/−50；仅复核 delta，不重开已接受项）
- 范围: F-1 `src/imu/imu_queue.c`、`src/imu/imu_types.h`、`src/imu/imu_irq.c`（仅注释）；F-2 `src/common/mono_clock.{c,h}`；F-3 断言；F-4 近似计数注释；顺带核对无新无来源字面值/接口破坏。基线 = 轮次 1 记录（`docs/design/hw-review-w2.md`）F-1…F-4。

## 1. 逐项结论

- **F-1 闭环**。写者顺序成立: `imu_queue.c:86` token=0(relaxed) → `:88` release fence → `:89` payload memcpy + `:90-97` 元数据 relaxed 原子写 → `:98` token=head+1(release) → `:99` head(release)。读者顺序成立: `:120` head(acquire) → `:136` token(acquire) → `:142-148` 元数据 relaxed 读 + payload 拷贝 → `:151` acquire fence → `:152` token(relaxed) 复检（与轮次 1 口径文字相反，代码实际顺序为 拷贝→fence→复检，方向正确）。释放栅栏在 token=0 之后、数据写之前（亦覆盖后续原子元数据写），获取栅栏在拷贝之后、复检之前，两者配对正确。
- **F-1 元数据/判定**: `imu_types.h:112-116` token 与四个元数据均 `_Atomic`；init `imu_queue.c:44-48`、写 `:90-97`、读 `:142-145` 全原子（C11 无数据竞争，32 位 ARM 64 位无撕裂）；`:99/:120` head release/acquire 与 `:98/:136` token release/acquire 双发布。torn/stale 判定: token=seq+1 自由递增、每次覆写值唯一；`:127-130` 跳过被圈覆盖项、`:136-140` 首检不符计 stale、`:152-151` 复检不符计 torn，被圈槽不会以旧 token 被采纳；`copy_len` `:146-147` 钳制防越界；payload 为普通内存，`:24-26` 与 `imu_types.h:108-110` 已按 seqlock 约定注明（竞争拷贝丢弃、不解析，形式 C11 race 属该约定）。
- **F-2 闭环**。`mono_clock.c:17-20` 共享状态全 `_Atomic`；`:52-65` CAS max：仅 raw≥last 或 last==UNSET 时推进，CAS 失败由 last 重载继续，`last` 只增无 ABA，终止性成立（lock-free）；被并发调用者超车的样本计 regress 并返回已发布最大值（`:55-56` 已注明）。`s_last==UNSET` 作无样本标记（`:15-16`），与 `mono_clock.h:19-20` "源不得返回哨兵" 契约等价于改前 `s_has_last`；回归计数 `:57,:68-71` 可观测；set/clear `:22-37` 先写 source=NULL(release)、最后 release 发布 fn，符合 setup-only 契约（`mono_clock.h:12-16`）。接口签名未变（`mono_clock.h:22-34`），无锁/无阻塞/常数重试，ISR 并发调用成立；64 位锁自由由 `:12-13` 断言。
- **F-3**: `imu_types.h:14-16`（LLONG/LONG/INT==2，覆盖 `_Atomic uint_fast64_t/uint64_t/uint32_t`）与 `mono_clock.c:12-13`（LLONG==2）为编译期目标宏断言，对 32 位 ARM 64 位原子无锁性有效；host x86_64 编译（`docs/evidence/build/2026-12-27-w2/compile-final.log`，37 对象 0 告警）已覆盖源码，目标 ARM 宏值留 build 侧交叉编译确认（非代码缺陷）。AUD 侧 `src/audio/aud_types.h:223-224` 仍无断言：已记 follow-up，不计本轮阻塞（建议同口径补 `ATOMIC_LLONG/LONG/INT==2`）。
- **F-4 闭环**: `imu_queue.c:28-31`、`:73-76`、`imu_types.h:127` 已写清 dropped_oldest 近似口径（可与 popped 重叠、不计入同一项的 stale/torn）。
- **顺带**: `imu_irq.c:23-31` 仅注释变更；delta 未引入无来源字面值（仅 0/1/UINT32_MAX/标准宏）；对外签名未破坏；无新数据竞争。

## 2. Findings

Critical: 0 ｜ Major: 0 ｜ Minor: 0 ｜ Nit: 1

- **Nit-1（断言覆盖完整性，非阻塞）** 位置: `mono_clock.c:12`、`imu_types.h:14-16`、`:61`
  依据: `mono_clock.c:8-9` 称"全部共享状态锁自由由断言保障"，但 `s_source`/`s_source_ctx` 为指针原子（未断言 `ATOMIC_POINTER_LOCK_FREE`）；`imu_gate_t::enabled` 为 `_Atomic bool`（未断言 `ATOMIC_BOOL_LOCK_FREE`）。目标 ARMv7-A 两者宏均为 2，无实际风险。
  建议: 可选补 `ATOMIC_POINTER_LOCK_FREE == 2`/`ATOMIC_BOOL_LOCK_FREE == 2`（`mono_clock.c` 可同时补 `ATOMIC_LONG_LOCK_FREE == 2`），防换目标遗漏。

## 3. W2 出口结论

- 轮次 1 已修项清单: **F-1** 队列 seqlock 屏障 + 元数据原子化（闭环）｜**F-2** `mono_clock` ISR 安全（闭环）｜**F-3** 断言（IMU/SYS 闭环；AUD 侧留 follow-up）｜**F-4** 近似计数注释（闭环）。
- 结论: **F-1、F-2 均闭环**；delta 无 critical/major/minor。W2 出口建议 **可结清**（未闭项仅 AUD 断言 follow-up 与 S4 并发/交替覆写用例；后者按 P-IMU-06/P-SYS-02 为后续验收前置，不阻塞 W2 出口）。

轮次 = 2 for W2（delta）
