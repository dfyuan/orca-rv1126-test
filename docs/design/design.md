# S2 设计（PoC 切片）· WiFi 相机产品固件

- 版本: v0.11（2026-12-27；**M3 签批通过**（`Franke`，2026-12-27，接受所列保留项）→ S4 可派发；W2 出口=通过（delta）/ W3 出口=通过；ADR-15…17 转 `accepted`；§5/§12 已同步；**v0.10: S4 完成（42/42 UT，`e60cc06`）+ M4 2026-12-27 签批通过（`Franke`，接受 §4 保留项；EV-12 无独立复核被接受）→ S5 可派发（PoC 口径，真机/板级 NOT_RUN）；ADR 不变（16 accepted + 1 decided）**；**v0.11: S5 host 子集完成（HFI 8/8，129 checks，`4b36f02`）+ M5 2026-12-27 签批（附条件通过）→ S6 可进入（PoC 口径；真机/板级 NOT_RUN）；设计内容未改（ADR 16 accepted + 1 decided；UNK 36 不变）**）
- 阶段: S2 设计（PoC 口径；**M2 已通过**——签批人 `Franke`，2026-12-27；S3 允许派发，见 `m2-checklist.md` v0.5）
- owner: embedded-architect（#high）；验证方: hw-reviewer（#max，高风险触发模块）+ 人工 M2
- 上游: `docs/requirements-assessment.md` v0.5（REQ/Q 编号、状态标签、P-01…P-06、EV-P1…EV-P6）、`docs/multi-agent-firmware-plan.md` v0.1（§2.2/§2.4/§2.5/§5/§6.1/§7/§8.2）、`docs/requirements/sdk-baseline-manifest.md` v0.1
- 写入范围: 仅 `docs/design/**`（design.md、shared-resources.md、decisions.md、unknowns.md、handoff.md、trace.md、m2-checklist.md）；未改 plan/requirements/manifest；未写代码
- 基线: **K** = `ref/sdk/rv1126/rockchip-linux-kernel` @ `77168c8d5`（`develop-6.1`，浅克隆）；**O** = `ref/sdk/rv1126/OpenHD-RV1126-OS` @ `978fc46d9`（`main`；`kernel/` 为空 gitlink，不引其内核内容，只作 u-boot/buildroot/rkbin 配置参考）
- 引用格式: `K:<路径>:<行>`，行号基于上述 commit 的本地检出；标“（未复核）”者来自 sdk-explorer、本版未逐行复看；查不到写“未找到”，不补猜测

## 0. 结论摘要

1. 7 个模块的最小切片（REQ→切片见各章）全部为**主机可编译、可单测的 C 切片 + mock HAL**，硬件事实以**基线引用 + proposed 占位**表达，不含未来源数值。
2. DTS 族裁定（ADR-01）: 用 **RV1126 非 B 版** `K:arch/arm/boot/dts/`（`rv1126.dtsi` 与 `rv1126-*.dts(i)`）；**排除** `K:arch/arm64/boot/dts/rockchip/rv1126b*`（RV1126B 另一代）。
3. 基线只找到 CAM/共享（电源/时钟/pinmux）、AUD（I2S/PMIC codec）、LED、WIF（SDIO）、USB、BAT（gpio-charger 例）的 DTS 节点与驱动；**IMU 无任何 rv1126 DTS 节点** → 自建节点草稿（proposed）；**bcmdhd 在 `rv1126_defconfig:152` 未启用** → 仅给配置建议，不编造构建结果。
4. 切片边界: 真机行为、吞吐/功耗/热/soak、UVC/MSC/UAC 实际功能、OTA、法规、量产门禁全部 **NOT_RUN / OUT**（§2.2）。
5. 共享约束: 12 项 SR 资源（`shared-resources.md`）、17 条 ADR（`decisions.md`：16 accepted + 1 decided〔ADR-12〕；ADR-15…17 于 M3 2026-12-27 通过后转 accepted）、36 条设计 UNK（`unknowns.md`）、M2 物证 10 条（`m2-checklist.md`）。
6. 留给 hw-reviewer 的 8 条风险点（R-1…R-8）见 §11 与 `unknowns.md` §3。

## 1. 基线、DTS 族与约定

### 1.1 基线锚点（本版抽查核实）

| 项 | 基线路径（K:） | 用途 |
|---|---|---|
| 顶层 SoC dtsi | `K:arch/arm/boot/dts/rv1126.dtsi`（2694 行；`#include "rv1126-pinctrl.dtsi"` 在 :2693） | 全部外设节点/时钟/复位来源 |
| 主参考板 | `K:arch/arm/boot/dts/rv1126-evb-v10.dtsi`；装配链 `rv1126-evb-ddr3-v13.dts:6-7` → `rv1126-evb-v13.dtsi:6` → `rv1126-evb-v12.dtsi:6` → `rv1126-evb-v10.dtsi` | 节点使能/regulator/时钟/sensor 例 |
| 局部样例板 | `K:arch/arm/boot/dts/rv1126-bat-ipc-v10.dts`（charger/pwm-leds/es8311/ap6203）、`K:arch/arm/boot/dts/rv1126-ai-cam-plus.dts`（gpio-leds/csi_dphy0） | 单模块节点写法样例 |
| 内核配置 | `K:arch/arm/configs/rv1126_defconfig`（355 行；ISP/CIF/ISPP :206-208；I2S/PDM :235-238；USB/DWC3/GADGET/configfs :244-260；LEDS :266-269；IIO :303；PWM_ROCKCHIP :306；`# CONFIG_BCMDHD is not set` :152） | 驱动使能现状与拟改点 |
| 启动/镜像参考（O:） | `O:u-boot/configs/rv1126_defconfig`（195 行）、`O:buildroot/configs/rockchip_rv1126_evb_tb_defconfig`（39 行）、`O:rkbin/RKTRUST/RV1126TOS.ini`（6 行）、`O:rkbin/tools/loaderimage` | 仅说明启动/烧录链存在；PoC 不烧录 |

### 1.2 ID 约定

- `P-<MOD>-nn`: 本设计 proposed 目标/占位值（不是承诺；`P-01…P-06` 属 requirements，不复用）。
- `A-<MOD>-nn`: 本设计假设（验证方法写 `unknowns.md` 对应 `UNK-<MOD>-nn` 或 A 条目）。
- `UNK-<MOD>-nn`: 续 requirements 编号（CAM 从 06、AUD/IMU/BAT 从 04、LED/USB 从 03、WIF/SHR 从 05、SYS 从 05 起）；详表 `unknowns.md`。
- `SR-nn`（共享资源）、`ADR-nn`（决策）、`WP-S3-<MOD>-nn`（S3 工作包）、`UT-<MOD>-nn`（单测）、`D-EV-nn`（M2 出口物证）、`R-n`（复核风险点）。

### 1.3 状态与占位规则

- 设计中的每个硬件数值必须三选一: 基线可查（带 `K:` 行号或 manifest 依据）；标 `P-<MOD>-nn`（proposed）；标 `UNK-<MOD>-nn`（无来源占位）。无来源不出现数字（REQ-SYS-12、A-15）。
- 基线示例值（如 evb-v10 的 `data-lanes = <1 2 3 4>`、`pwms = <&pwm3 0 50000 0>`）只能**原样带行号引用为样例**，不得改写为产品取值。

## 2. 公共架构、切片边界与不做清单

### 2.1 切片架构（7 模块共用形态）

- 语言与构建: 纯 C（C11）+ 本机 gcc（Q-03 按默认 P-06: 本机用双基线随附工具链尝试；主机编译 evidence 为 `host-test log`）；**不引入第三方依赖**（ADR-13）。
- 每个模块 = ①事件/状态机纯逻辑 ②参数表/描述符结构 + 校验器 ③`*_ops_t` HAL 函数指针（真实驱动或 mock）④步进日志/计数 ⑤单测钩子。主机测试用 `*_ops_t` 的 mock 实现替换硬件访问。
- 目录（S3 写范围，沿 plan §6.1）: `src/camera/`、`src/audio/`、`src/imu/`、`src/led/`、`src/wifi/`、`src/usb/`、`src/battery/`；公共接口 `src/common/`（ADR-12 decided，用户 2026-12-27: 进 PoC 写白名单，写者 `driver-engineer`、`build-engineer` 只读、变更走 CR 队列）；测试 `tests/host/<mod>/`（test-engineer）。
- 设备树: 设计只给**提议节点/片段草稿** `dts/rv1126-poc-<mod>.dtsi`（同属 ADR-12 写白名单: 写者 `driver-engineer`、`build-engineer` 只读、经 CR 队列）；其他 DTS/pinmux/时钟/电源初始化文件改动由共享 writer 经 CR 串行（REQ-SHR-05、`shared-resources.md` §3）；PoC 内不编 DTB、不上板（NOT_RUN），内核对切片不是必需构建项（ADR-02）。
- 统一公共设施（`src/common/`，P-SYS-01）: `mono_clock_ns()` 注入式单调时基（REQ-SYS-09、A-06）、`evt_log` 结构化步进日志、故障码枚举、统计计数（REQ-SYS-06）、故障注入点注册（REQ-SYS-05）、看门狗策略占位接口（REQ-SYS-10，默认启用策略，超时参数 UNK-SYS-05；**W1 已实现 2026-12-27**: `src/common/watchdog_policy.{h,c}`——`watchdog_policy_default()`〔enabled=true、timeout_known=false、`WATCHDOG_TIMEOUT_UNSET`〕、`watchdog_policy_configure/validate/decide`〔DISABLED/NOT_CONFIGURED/ARM〕、`watchdog_policy_hook` 注册注入点 `watchdog.timeout`、`watchdog_policy_expired`、`watchdog_action_name`；超时只来自 caller cfg，无字面默认）。
- 反作弊纪律: 切片代码常量不得出现无标的硬件数值（grep 规则由 S4/审查执行，`UNK_` / `P_` 宏或表字段来源列必须可见）。

### 2.2 明确不在 PoC 内做（沿 assessment v0.5 §2.3 与 §10.5）

- 不写真实外设寄存器值、时钟频率、脉宽/阈值/延时的产品数值；不写真实 sensor/codec/IMU/电量计选型结论。
- 不做内核模块/驱动源码修改、不编 DTB、不烧录、不上板、不跑 ISP 3A/编码/推流（REQ-CAM-01/03/04/05/08、AUD-01/03、WIF-01/03/05/06、USB-01/02/03/05/07/08、BAT-06、SYS-01…04 全部 NOT_RUN）。
- 不实现拍照（CAM-12）、播放/提示音（AUD-04）、待机唤醒（IMU-05）、运输模式/出厂电量（BAT-07）、OTA（SYS-07）、量产门禁（SYS-08）、产测（SYS-11）、法规 SKU（WIF-10）、量产 VID/PID/序列号（USB-09/10）——全部 OUT。
- 不做性能调优、功耗优化、温升/长稳 soak、主机兼容矩阵、吞吐实测；不做产品交互（按键/屏幕，Q-38 已降级）。
- 不把 proposed 默认（P-05 最小规格、P-06 构建环境）升级为承诺；不引用 sdk-baseline-manifest 未登记的内容。

## 3. CAM 设计切片（sensor 初始化序列/参数表生成器 + 校验器）

**范围与 REQ 映射**: CAM-02（A*，性能目标→profile 元数据占位）、CAM-06（A*，上电/时钟/复位/初始化时序→顺序模型+校验）、CAM-07（A，错误恢复→有限重试/错误码）、CAM-09（A，温度联动→订阅 BAT 温度事件降级 hook）、CAM-10（A，追溯→profile 版本/来源标签可读出）、CAM-11（A，参数集加载→版本校验+失败回退）。NOT_RUN: CAM-01/03/04/05/08；OUT: CAM-12。共享: REQ-SHR-02/03/04/06/07。

1. **架构与数据/控制流**: `cam_profile_t`（meta + steps[]）→ 生成器 `cam_profile_gen`（CSV 文本规格 → C 表）→ 校验器 `cam_profile_validate`（schema/顺序/来源标签）→ 执行器 `cam_seq_run`（按 steps 调 `cam_hal_ops_t`，单调时钟打点）。加载器 `cam_profile_load` 校验版本 + 来源标签，失败回退内置默认 profile（CAM-11）。
2. **硬件接口（基线）**:
   - SoC 节点: `K:arch/arm/boot/dts/rv1126.dtsi:356`（`mipi_csi2`）、`:1895`（`mipi_csi2_hw`）、`:1132`/`:1141`（`csi_dphy0/1`）、`:1774`（`rkcif`）、`:1965`（`rkisp`）、`:2064`（`rkispp`）。
   - sensor 例（供 profile 样例字段用）: `K:arch/arm/boot/dts/rv1126-evb-v10.dtsi:808`（`&i2c1`）、`:812`（ar0230@10）、`:837`（ov4689@36；`:840` `clocks = <&cru CLK_MIPICSI_OUT>`、`:846-848` 三路 supply、`:849` `pwdn-gpios = <&gpio2 RK_PA7 GPIO_ACTIVE_HIGH>`、`:860` `data-lanes = <1 2 3 4>`）、`:866`（os04a10@36）；`:483`（`&csi_dphy0` 使能、`data-lanes` :497）、`:1145`（`&rkisp`）、`:1170`（`&rkispp`）。
   - 驱动: `K:drivers/media/platform/rockchip/cif/`、`.../isp/`、`.../ispp/`（Kconfig 存在）；`K:drivers/media/i2c/{ov4689,os04a10,imx415,imx378,ar0230,gc2053,sc210iot}.c`（存在）；`K:drivers/phy/rockchip/phy-rockchip-mipi-rx.c:1609`（`"rockchip,rv1126-csi-dphy"`）；`K:arch/arm/configs/rv1126_defconfig:206-208`（CIF/ISP/ISPP=y）。
   - **拟改/新增（proposed）**: 无内核改动。profile 参考样例取 ov4689@36 例字段（P-CAM-01，仅样例非选型）；数据源字段须带来源标签。若后续选定 sensor 与基线例不同 → 新 DTS 片段 `dts/rv1126-poc-cam.dtsi` 草稿（CR）；sensor 选型 = UNK-CAM-06。
3. **时序与预算**: 顺序模型（proposed，A-CAM-01）: 供电轨 → 时钟（xvclk/MCLK）→ 复位/pwdn 释放 → I2C 初始化写序列 → 流开。每步延时/脉宽/写间隔 = UNK-CAM-07/08；分辨率/帧率/码率 = UNK-CAM-09。执行器只保证**顺序与来源标签**，不填数值。
4. **并发与缓冲**: 生成/校验离线；执行器单线程步进；真实的 SDITF/IRQ/ISP streaming 不在切片（NOT_RUN）。步进日志有界队列（容量 P-CAM-02，配置化）。
5. **错误处理与恢复**: 错误码: `CAM_ERR_SCHEMA`（缺字段/空值未标 UNK）、`CAM_ERR_ORDER`（违反顺序模型）、`CAM_ERR_SOURCE`（数值无来源标签）、`CAM_ERR_UNKNOWN_OP`、`CAM_ERR_PROFILE_VERSION`、`CAM_ERR_HAL`；重试策略: HAL 步进失败有限重试（次数 P-CAM-03，默认占位由配置给出，不写死）+ 上报；失败回退默认 profile（CAM-11）。
6. **构建、烧录与配置**: `dts/rv1126-poc-cam.dtsi` 仅草稿文本（不编译）；不改 `rv1126*.dtsi` 基线；配置表 `src/camera/profiles/*.csv` 随代码入库（含来源列）。
7. **可观测与可测**: 步进日志（index/op/args/来源/sim-ts）；计数: steps_ok/fail/retry；钩子: 在 step N 注入 HAL 失败、注入超时；`cam_hal_ops_t` mock 可完全脱硬件。
8. **安全与量产限制**: profile 中的来源标签是审计字段；量产期需签名/参数集保护 → 非 PoC（不实现，记录于 unknowns）。无凭据相关内容。

**决策与取舍**: ADR-01（DTS 族）、ADR-03（数值占位）、ADR-05（ov4689 例仅样例）。P-CAM-01（参考 sensor 样例 = evb-v10 ov4689 例，proposed）、P-CAM-02（步进日志容量，proposed）、P-CAM-03（有限重试次数，proposed）。

**失败模式（表）**

| 失败模式 | 触发 | 切片行为 | 真实系统（NOT_RUN） |
|---|---|---|---|
| 顺序违反 | steps 把 reset 释放排在供电前 | 校验失败 `CAM_ERR_ORDER`，拒绝加载 | 上电失败/电流异常（真机） |
| 无来源数值 | 某 step 字段为数值且来源列空 | 校验失败 `CAM_ERR_SOURCE` | 设计审查即不通过 |
| 版本不匹配 | profile.version ≠ 期望 | 回退内置默认 + 报错码 | 同一 |
| HAL 步进失败 | mock 注入 | 有限重试后报错并中止 | sensor 无响应（真机） |

**S3 任务（handoff.md）**: WP-S3-CAM-01…06（数据模型/schema、生成器、校验器、mock 执行器+日志、参考样例 profile、加载器+回退+追溯导出）。**单测**: UT-CAM-01…07（见 trace.md）。**EV**: D-EV-02/03/07。

## 4. AUD 设计切片（增益映射 + 环形缓冲 + 录放状态机）

**范围与 REQ 映射**: AUD-02（A*，音频参数→配置占位）、AUD-05（A*，增益/回声→增益映射表+接口）、AUD-06（A，并发不丢帧→环形缓冲与溢出计数）、AUD-07（A，错误恢复→mock codec 有限重试）、AUD-08（A，录音关闭/静音可观测）。NOT_RUN: AUD-01/03；OUT: AUD-04。

1. **架构与数据/控制流**: `aud_ring`（SPSC，`_Atomic` 索引）← 生产者 `aud_capture_push`（模拟 ISR/DMA 上半部）← mock codec；消费者 `aud_pull` 线程侧；`aud_gain_map`（控制档位 → codec 寄存器步进，查表；按实例绑定 `aud_gain_map_bind` = P-AUD-06，注入缝类 P-LED-08）；`aud_sm` 状态机（IDLE → READY(muted) → RECORDING → STOPPING → READY；ERROR 可达；mute gate 独立标志；增益应用入口 `aud_sm_apply_gain` = P-AUD-07；统一状态/返回类型 `aud_status_t` = P-AUD-08）。**`aud_prio_t`（P-AUD-05）**: 仅保证缺省占位 `AUD_PRIO_UNKNOWN`；业务优先级取值 = UNK-AUD-08，无来源不得赋值（新增取值须设计变更）。
2. **硬件接口（基线）**: `K:arch/arm/boot/dts/rv1126.dtsi:1607`（`i2s0_8ch`）、`:1632`（`i2s1_2ch`）、`:1648`（`i2s2_2ch`）、`:1664`（`pdm`）、`:1695`（`rkacdc_dig`）；`K:arch/arm/boot/dts/rv1126-evb-v10.dtsi:107`（`rk809_sound`）、`:113`（`sound-dai = <&i2s0_8ch>`）、`:116`（`rk809_codec`）、`:793`（`rk809_codec` 节点）、`:906`（`&i2s0_8ch`）、`:799`（`assigned-clocks = <&cru MCLK_I2S0_TX_OUT2IO>`）；外置 codec 例 `K:arch/arm/boot/dts/rv1126-bat-ipc-v10.dts:266`（`es8311@18`）、`:71`（`sound-dai = <&es8311>`）、`:68`（`sound-dai = <&i2s0_8ch>`）；驱动 `K:sound/soc/rockchip/rockchip_i2s_tdm.c`、`rockchip_i2s.c`、`rockchip_pdm.c`、`K:sound/soc/codecs/rk817_codec.c`；defconfig `K:arch/arm/configs/rv1126_defconfig:234-239`。
   - **拟改/新增（proposed）**: codec 选型占位 = `rk809_codec`（PMIC 内置，evb-v10 例）或外置 `es8311`（bat-ipc 例）二选一，均仅作参考（P-AUD-01），选型 = UNK-AUD-04；无 DTS 变更。
3. **时序与预算**: 采样率/位深/声道/增益范围/步进 = UNK-AUD-06/05；缓冲时长不设数，容量以配置项（`P-AUD-02` 档位: small/medium/large → 元素个数由配置文件给出，非代码常量）。不写 DMA 预算数值。
4. **并发与缓冲**: 单生产者单消费者；push 不做锁/不阻塞（ISR 语义），满则丢最旧或拒新由策略枚举（`AUD_OVERFLOW_DROP_OLDEST` / `AUD_OVERFLOW_REJECT`，策略选择 `P-AUD-03`，默认 DROP_OLDEST 并计数）；`_Atomic` head/tail，内存序在注释中声明；host 用两线程 + 大量 push/pop 验证无撕裂。
5. **错误处理与恢复**: codec init（mock）失败 → 有界重试（次数 P-AUD-04）→ ERROR；重试耗尽 → 状态 ERROR + 事件上报；恢复需新事务（无自动无限重试）；溢出计数入可观测。
6. **构建、烧录与配置**: 主机编译；无内核构建；增益表 `src/audio/gain_map.c`（由 profile 文本生成，来源列必填）；不动 DTS。
7. **可观测与可测**: 统计（push/pop/overflow/underflow/retry）；状态迁移日志；测试钩子（注入 codec NACK、注入半满/全满/空读）；`aud_ops_t` mock。
8. **安全与量产限制**: 录音关闭/静音状态可被读出（AUD-08 可观测）；无凭据；真实回声消除/降噪算法不做（AUD-05 仅接口占位 `aud_aec_hook`）。

**决策与取舍**: ADR-06（codec 例并列占位）、ADR-03。**P**: P-AUD-01（codec 样例占位）、P-AUD-02（缓冲容量档位）、P-AUD-03（溢出策略默认）、P-AUD-04（重试次数）、P-AUD-05（`aud_prio_t` 缺省占位 UNKNOWN；业务取值 UNK-AUD-08）、P-AUD-06（`aud_gain_map_bind` 注入缝）、P-AUD-07（`aud_sm_apply_gain` 增益应用入口）、P-AUD-08（`aud_status_t` 统一状态/返回类型）。

**失败模式**

| 失败模式 | 触发 | 切片行为 | 真实系统 |
|---|---|---|---|
| 环形缓冲溢出 | 消费者停滞，生产者继续 | 按策略丢弃 + overflow 计数 + 事件 | 丢帧（AUD-06） |
| codec 初始化失败 | mock NACK | 有界重试 → ERROR | codec 无声（AUD-07） |
| 增益表越界 | 控制档位 > 表长 | 钳制到边界 + 报错计数 | 同上 |
| 静音/关闭竞态 | mute 切换与 pull 并发 | 以原子 gate 判定，状态可读 | 同上 |

**S3 任务**: WP-S3-AUD-01…05（HAL 与类型、增益映射、环形缓冲、状态机+静音/关闭、mock codec+错误注入）。**单测**: UT-AUD-01…05。**EV**: D-EV-02/03。

## 5. IMU 设计切片（事件解析 + 时间戳打标 + 队列溢出）

**范围与 REQ 映射**: IMU-01（A*，采样/取数）、IMU-02（A*，事件解析，最小占位语义表）、IMU-03（A，时间戳打标/时基对齐）、IMU-04（A，输出格式）、IMU-06（A，溢出可观测/ISR 不阻塞）、IMU-07（A，ID 自检/mock）。OUT: IMU-05。

1. **架构与数据/控制流**: `imu_irq_handler(void *ctx, const uint8_t *raw, size_t raw_len)`（上半部: 拷贝报告、在 handler 内取**注入式** `mono_clock_ns()` 打单调时间戳、入队，不解析不阻塞；P-IMU-04/ADR-16，满足 A-06）→ 有界队列 `imu_queue` → 线程侧 `imu_process()` 解析报告 → 事件引擎（占位事件表: `IMU_EVT_DATA_READY` + 1 类示例事件 `IMU_EVT_MOTION`，A-IMU-01；wire 表示常量 `IMU_EVT_WIRE_VERSION/BYTES` 属结构常量，免 P/UNK 登记，见 §12）→ 序列化输出（`imu_evt_t` 文本/二进制）。ID 自检在 `imu_probe(mock)`。
2. **硬件接口（基线）**: **基线无任何 rv1126 IMU DTS 节点/引用**（`K:arch/arm/boot/dts/*rv1126*` 未找到 IMU/iio 相关节点，sdk-explorer 结论，本版抽查未见）→ 自建节点草稿 `dts/rv1126-poc-imu.dtsi`（proposed: 挂在 `&i2cN` 下、`interrupt-parent` + `interrupts`，`vdd` supply；N/地址/中断 GPIO = UNK-IMU-05）；驱动族候选 `K:drivers/iio/imu/{inv_mpu6050,inv_icm42607,inv_icm42670,inv_icm42600,bmi160,st_lsm6dsr}/`（存在；选型占位 P-IMU-01，实际 = UNK-IMU-04）；defconfig `K:arch/arm/configs/rv1126_defconfig:303`（IIO=y；具体 IMU 驱动未在 defconfig 见到 → 配置建议）。
3. **时序与预算**: 采样率/量程/事件阈值/时间戳精度 = UNK-IMU-06；上报周期 = UNK-IMU-07（时序量，取得来源前不得取字面值）；时间戳只用注入的单调时基（A-06/REQ-SYS-09），不写频率或周期数值。**`mono_clock` ISR 安全契约（P-SYS-02；W2 复核 F-2，CR-W2-03；FU-W2-03 done，W2 复核轮次 2〔delta〕闭环）**: `src/common/mono_clock.{h,c}` 的 `mono_clock_ns()` 须可在 ISR 上下文调用（无锁/无阻塞/无故障注入全局竞争），为 `imu_irq_handler` 内取时基（P-IMU-04/ADR-16）的前提。
4. **并发与缓冲**: 队列固定容量（`P-IMU-02`，配置类，取值登记 UNK-IMU-08）；满时 DROP_OLDEST + `overflow_cnt`（REQ-IMU-06）；上半部无锁/无分配/无 IO（host 结构断言 + 钩子模拟“上半部执行期间无阻塞调用”）；下半部单线程。**IMU 队列 seqlock 契约（P-IMU-06；W2 复核 F-1；FU-W2-03 done，W2 复核轮次 2〔delta〕闭环）**: ISR 侧（上半部）与线程侧对共享队列/状态的并发访问以 seqlock + 内存屏障收口（写序列/读校验；内存序已由 W2 复核轮次 2〔delta〕确认）；S4 并发/交替覆写用例为验收前置。
5. **错误处理与恢复**: 自检读 WHOAMI/芯片 ID 不匹配 → `IMU_ERR_ID` 并停用（IMU-07）；哨兵 `IMU_CHIP_ID_UNKNOWN = 0`（P-IMU-05）：选定器件 WHOAMI 实际值/是否可为 0 = UNK-IMU-09，若可为 0 则条件 follow-up 改用 `id_valid` 布尔标志；解析长度错 → 丢弃该条 + 计数；总线错误（mock）→ 状态 ERROR；恢复需重探。
6. **构建/配置**: 主机编译；DTS 草稿仅文本；不改基线文件。
7. **可观测与可测**: 计数（isr_cnt/enqueue/drop/parse_err/id_check）；时间戳单调性；注入钩子（注入半包/坏长度/连续溢出/错误 ID）。
8. **安全与量产限制**: 事件表为占位（不声称产品语义）；低功耗唤醒 OUT。

**决策与取舍**: ADR-07（自建节点+驱动族占位）、ADR-16（ISR 时基）。**P**: P-IMU-01（驱动族候选占位）、P-IMU-02（队列容量）、P-IMU-03（示例事件字段占位）、P-IMU-04（ISR 签名 `imu_irq_handler(ctx, raw, raw_len)`，ts 由 handler 内 `mono_clock_ns()` 取）、P-IMU-05（`IMU_CHIP_ID_UNKNOWN = 0` 哨兵，附条件见 UNK-IMU-09）、P-IMU-06（队列 seqlock 屏障契约，F-1/FU-W2-03 done，delta 闭环）。

**失败模式**

| 失败模式 | 触发 | 切片行为 |
|---|---|---|
| 队列溢出 | 线程侧停滞 | 丢最旧 + 计数 + 事件 |
| 报告截断/坏长度 | 注入 | 丢弃该报告 + 计数 |
| ID 不符 | mock 返回非预期 ID | 停用 + 错误码（IMU-07） |
| 时间戳回退 | 注入非单调时钟 | 记录异常并钳制（按单调保证） |

**S3 任务**: WP-S3-IMU-01…05（报告解析、事件引擎、时间戳+队列、mock 总线/中断+自检、DTS 节点草稿 CR）。**单测**: UT-IMU-01…06。**EV**: D-EV-02/03/04。

## 6. LED 设计切片（纯逻辑状态机）

**范围与 REQ 映射**: LED-01（A*，状态语义映射占位表）、LED-02（A，优先级/抢占/恢复）、LED-03（A，上电默认态）、LED-04（A，非阻塞）、LED-05（A，状态消费边界/唯一写者）、LED-06（A*，共享 PWM/控制器占位）。

1. **架构与数据/控制流**: 输入事件（`led_evt_t`: 来源模块 + 状态码 + 级别 **`led_evt_level_t` = `{LED_LEVEL_ASSERT（状态断言）, LED_LEVEL_CLEAR（状态撤销）}`**〔代码实际名；P-LED-05，2026-12-27 实现裁定接受，文档已统一为代码名〕）→ 优先级裁决器（A-10 基线优先级: 低电 > 充电异常/错误 > 充电中 > 录像 > 配网 > 连接 > 待机 > **POWER_ON（上电默认/就绪，排最低；P-LED-07 裁定）**）→ 输出层 `led_sink_ops_t`（`set(led_id, action)`，action = 常量枚举 OFF/ON/BLINK_PATTERN(id)，pattern 数值 = UNK-LED-04）。抢占栈: 高优先级事件压栈保存原态，清除后恢复（LED-02）；栈满语义见 §6.4。
2. **硬件接口（基线）**: gpio-leds 例 `K:arch/arm/boot/dts/rv1126-ai-cam-plus.dts:18-25`（`gpio-leds`；`gpios = <&gpio2 RK_PD1 GPIO_ACTIVE_LOW>` :22；`linux,default-trigger = "timer"` :23）；pwm-leds 例 `K:arch/arm/boot/dts/rv1126-bat-ipc-v10.dts:76-90`（`pwm-leds`；blue `pwms = <&pwm3 0 50000 0>` :79；red `pwms = <&pwm2 0 50000 0>` :85）；PWM 节点 `K:arch/arm/boot/dts/rv1126.dtsi:967`（pwm0）、`:991`（pwm2）、`:1003`（pwm3，`:1011` 时钟来自 pmucru）；冲突样例: `K:arch/arm/boot/dts/rv1126-evb-v10.dtsi:42-44` 背光用 `pwm3`、`:151-153` `vdd_npu` 用 `pwm0` → **pwm2/pwm3/pwm0 归属需 SR-06 CR 登记**（**注: 以装配链 v13/v12 合并后为准**——`rv1126-evb-v13.dtsi:8-10` 把 `&backlight` 改用 pwm0 且 `&pwm3` disabled :16-18，`rv1126-evb-v12.dtsi:8-9` `/delete-node/ vdd-npu; /delete-node/ vdd-vepu;`；CR 时重查）；驱动 `K:drivers/leds/leds-gpio.c`、`leds-pwm.c`、`K:drivers/pwm/pwm-rockchip.c:2454`（兼容表项）；defconfig `K:arch/arm/configs/rv1126_defconfig:266-269`（LEDS_CLASS/GPIO/TRIGGERS/TIMER）、`:306`（PWM_ROCKCHIP=y；`CONFIG_LEDS_PWM` 未见于该 defconfig → 若选 pwm-leds 需补，proposed 建议）。
   - **拟改/新增（proposed）**: 输出形态默认占位 = gpio-leds 例（P-LED-02）；备选 pwm-leds；通道数/引脚 = UNK-LED-03。DTS 片段 `dts/rv1126-poc-led.dtsi` 仅草稿（CR）。
3. **时序/预算**: 闪烁/呼吸参数 = UNK-LED-04；非阻塞指 API 不等待（无 sleep/无阻塞 IO）。
4. **并发**: 单消费者任务处理事件队列；`led_apply` 只经 sink 写一次；同状态重复事件幂等；抢占栈深度上限 `P-LED-03`。**栈满语义（P-LED-06，2026-12-27 实现裁定接受）**: 高优先级新事件到达时驱逐栈内最低优先级帧（被驱逐以 stats 计数可观测）；低优先级新申领在栈满时丢弃 + `COMMON_ERR_FULL` + `stack_overflow++`。
5. **错误/恢复**: 未知事件码 → 忽略+计数，不回退到错误状态；sink 失败 → 重试不适用（下游失败由 sink 负责）；若最高优先级事件持续则保持不恢复。
6. **构建/配置**: 主机编译；`led_policy` 表（状态×优先级×pattern id）默认 `static const`、pattern 全为 `UNKNOWN`→输出 `OFF`（安全默认，P-LED-01/P-LED-04）；**表注入缝（P-LED-08，FU-LED-01 已实现 2026-12-27）**: 按实例签名 `common_status_t led_policy_bind(led_sm_t *sm, const led_policy_tbl_t *tbl)`（`tbl == NULL` 恢复默认表）；配套 `led_policy_tbl_t` 类型与 `led_policy_tbl_valid`/`_entry`/`_out_for_state`；非法参数（空 `sm`/畸形表/已有 winner 后重绑）返回 `COMMON_ERR_INVALID_ARG`；缺失 state 沿用 `COMMON_ERR_NOT_CONFIGURED`；默认行为逐字节不变（差分 30 行一致）；无动态分配。pattern 语义数值仍归 UNK-LED-04，不得写入字面周期/占空比。
7. **可观测/可测**: 每次裁决输出（输入事件、选中 priority、输出 action、是否抢占/恢复）；UT 覆盖 100% 状态表转换；钩子注入冲突事件序列。**S4 可测性注（G-LED-2）**: 默认表下 pattern 全 UNKNOWN→OFF，输出层仅能断言 `OFF`；状态→pattern 映射的断言需用 P-LED-08 注入缝（已实现: `led_policy_bind(sm, tbl)` 按实例绑定）注入已定义 pattern 表（或 UNK-LED-04 取值）；抢占/恢复/幂等/唯一写者可仅凭 winner、`led_sm_stats_t`、ARBITRATE 日志断言（UT-LED-02/05 与 pattern 无关）。
8. **安全/量产**: 上电默认态（LED-03，proposed = 上电默认全灭或就绪态，由 P-LED-04 占位）；无凭据。

**决策与取舍**: ADR-08（输出与状态机解耦，gpio-leds 形态为默认占位）。**P**: P-LED-01（占位语义表）、P-LED-02（sink 形态默认）、P-LED-03（抢占栈深度）、P-LED-04（上电默认 action）、P-LED-05（`led_evt_level_t` = `LED_LEVEL_ASSERT/LED_LEVEL_CLEAR`）、P-LED-06（栈满语义）、P-LED-07（POWER_ON 排最低）、P-LED-08（policy 表按实例注入缝 `led_policy_bind`；FU-LED-01 已实现）。

**失败模式**

| 失败模式 | 触发 | 切片行为 |
|---|---|---|
| 同优先级冲突 | 两个模块同时报同级 | 按固定枚举顺序确定性裁决 + 计数 |
| 抢占后源撤销 | 源事件消失 | 弹栈恢复原 action（LED-02） |
| 未知事件 | 注入未定义码 | 忽略 + 计数 |
| pattern 未定义 | 表项为 UNKNOWN | 输出安全默认（全灭） |

**S3 实现裁定（G-LED-1…3，2026-12-27；S3 W1 反馈；FU-LED-01 已实现并同步）**

| 缺口 | 裁定 | 落点 |
|---|---|---|
| G-LED-1 `led_evt_t.level` 取值集未定义 | **接受实现**并定名（**文档统一为代码实际名**）: `led_evt_level_t = {LED_LEVEL_ASSERT（状态断言）, LED_LEVEL_CLEAR（状态撤销）}`（P-LED-05）；无新增硬件语义 | §6.1 |
| G-LED-2 策略表全 UNKNOWN→OFF，S4 无法注入已定义 pattern | **另定并已实现（FU-LED-01 done，2026-12-27）**: 默认表保持 `static const` 全 UNKNOWN→OFF（安全默认、差分 30 行一致）；注入缝为**按实例**签名 `common_status_t led_policy_bind(led_sm_t *sm, const led_policy_tbl_t *tbl)`（`tbl == NULL` 恢复默认表；P-LED-08），配套 `led_policy_tbl_t` 与 `led_policy_tbl_valid/_entry/_out_for_state`；非法参数（空 `sm`/畸形表/已有 winner 后重绑）→ `COMMON_ERR_INVALID_ARG`，缺失 state → `COMMON_ERR_NOT_CONFIGURED`；无动态分配；S4 前置仅剩注入 tbl 或 UNK-LED-04 取值；pattern 数值仍不写入 | §6.6/§6.7、`unknowns.md` UNK-LED-04 |
| G-LED-3 栈满行为与 POWER_ON 排名未定义 | **接受实现**: 高优先级新事件驱逐栈内最低优先级帧（被驱逐计数可观测）；低优先级新申领在栈满时丢弃 + `COMMON_ERR_FULL` + `stack_overflow++`（P-LED-06）；POWER_ON（上电默认/就绪）在 A-10 扩展序中排最低（P-LED-07） | §6.1/§6.4 |

- S4 可测性: UT-LED-01/03 的输出动作断言在默认表下只能断言 `OFF`；用已实现的 P-LED-08（`led_policy_bind` 注入已定义 pattern 表）或 UNK-LED-04 取值后可断言状态→pattern 映射；UT-LED-02/04/05 不依赖 pattern（winner / `led_sm_stats_t` / ARBITRATE 日志 / 非阻塞断言）。
- 计数: P 项 +4（P-LED-05…08）；UNK 34 条不变；A 9 条不变。
- W1 同步（2026-12-27）: FU-LED-01 已实现（按实例 `led_policy_bind`）；枚举名文档已统一为代码实际名 `LED_LEVEL_ASSERT/LED_LEVEL_CLEAR`；`WP-S3-SYS-02` 已实现（`src/common/watchdog_policy.{h,c}`: `watchdog_policy_default()`〔enabled=true, timeout_known=false, `WATCHDOG_TIMEOUT_UNSET`→UNK-SYS-05〕、`watchdog_policy_configure/validate/decide`〔DISABLED/NOT_CONFIGURED/ARM〕、`watchdog_policy_hook`（注册 `watchdog.timeout`）、`watchdog_policy_expired`、`watchdog_action_name`；超时只来自 caller cfg，无字面默认）。

**S3 任务**: WP-S3-LED-01…04（事件/语义占位表、优先级仲裁状态机、sink 抽象+非阻塞断言、DTS 草稿 CR）。**单测**: UT-LED-01…05。**EV**: D-EV-02/03。

## 7. WIF 设计切片（连接/重连退避状态机 + 凭据存储接口）

**范围与 REQ 映射**: WIF-02（A，连接管理/重连退避）、WIF-04（A，凭据不明文/恢复出厂清除）、WIF-07（A，配网安全: 会话时限/无默认口令/畸形输入拒绝）、WIF-08（A，版本追溯）、WIF-09（A，温度联动）、WIF-11（A，恢复出厂状态机）。NOT_RUN: WIF-01/03/05/06；OUT: WIF-10。

1. **架构与数据/控制流**: `wif_sm` 状态: `UNPROVISIONED` → `PROVISIONING`（会话时限 gate；畸形输入拒绝）→ `CONNECTING` → `CONNECTED` → `RECONNECTING`（退避表，attempts 上限）→ `FAILED`；`FACTORY_RESET` 可从任意态进入并擦除凭据；`wif_ops_t`（scan/connect/disconnect/get_status，mock 驱动）；`wif_cred_ops_t`（load/save/erase，不透明 blob，禁止明文日志/落盘）。**会话/状态机分离（P-WIF-05，W2 实现约定）**: `wif_prov` 配网会话与 `wif_sm` 状态分离；`FACTORY_RESET` 前调用方须先调 `wif_prov_session_cancel`（已在头注释写明；UT-WIF-04 按此序列断言）。
2. **硬件接口（基线）**: `K:arch/arm/boot/dts/rv1126.dtsi:2415`（`sdio: dwmmc@ffc70000`；`:2419-2420` 时钟；`:2423` `max-frequency = <200000000>`；`:2425` pinctrl `sdio_clk/sdio_cmd/sdio_bus4`；`:2427` disabled）；alias `K:arch/arm/boot/dts/rv1126.dtsi:35`（`mmc2 = &sdio`）；`K:arch/arm/boot/dts/rv1126-evb-v10.dtsi:1248-1261`（`&sdio` 使能: `bus-width = <4>` :1250、cap-sdio-irq :1252、non-removable :1254、`mmc-pwrseq = <&sdio_pwrseq>` :1259）、`:120`（`sdio_pwrseq`）、`:190-197`（`wireless_wlan`，`wifi_chip_type = "ap6255"` :197）；`K:arch/arm/boot/dts/rv1126-bat-ipc-v10.dts:146-151`（`wifi_chip_type = "ap6203"`）。**rv1126.dtsi 未找到 pcie 节点** → 主机接口按 SDIO。驱动 `K:drivers/net/wireless/rockchip_wlan/rkwifi/bcmdhd/`（存在；Makefile 存在）；**defconfig `K:arch/arm/configs/rv1126_defconfig:152` `# CONFIG_BCMDHD is not set`**（未启用 → 建议补充配置，仅文档级）。
   - **拟改/新增（proposed）**: 模组选型占位（P-WIF-01: ap6255 例 vs ap6203 例，仅样例），实际 = UNK-WIF-05；DTS 片段草稿 `dts/rv1126-poc-wif.dtsi` 复用 evb SDIO 例（CR；WP-S3-WIF-06，写者 driver-engineer、验证方 hw-reviewer）。
3. **时序/预算**: 退避参数（初值/倍率/上限/抖动）= UNK-WIF-06；配网会话时限 = UNK-WIF-07；吞吐/功耗/共存预算 = UNK-WIF-08（实测 NOT_RUN；切片仅保留 `budget_hook` 占位）。
4. **并发**: 状态机单线程事件循环；凭据 blob 只在 `CONNECTING` 由 ops 读取；擦除（FACTORY_RESET）先于回 `UNPROVISIONED`；回调不持锁。
5. **错误/恢复**: 连接失败 → 退避重试至上限 → `FAILED`（可手动重触发或恢复出厂）；配网会话超时 → 关闭会话回 `UNPROVISIONED`；凭据校验失败 → 不落盘、报错；畸形输入（长度/字符集）→ 拒绝 + 计数。**HAL/IO 错误码映射（P-WIF-04，ADR-17；FU-W2-02 done 2026-12-27）**: 后端 NACK 映射为 `COMMON_ERR_IO` + 日志 `FAULT_HAL`（`COMMON_ERR_IO` 由 `src/common/common_types.h/.c` 新增、名称 `"IO"`，旧枚举值未重排，位于 `COMMON_ERR_BLOCKED` 之后、`COMMON_ERR_COUNT` 之前，`COMMON_ERR_COUNT` 8→9；W2 初期的 `COMMON_ERR_BLOCKED` 映射已取代）。
6. **构建/配置**: 主机编译；凭据在 host mock 中仅内存；静态检查规则（见 §7.7）；bcmdhd 启用建议写在 `handoff.md` WP-S3-WIF-05（仅文档，不编内核）。
7. **可观测/可测**: 状态迁移日志；计数（conn_attempt/reconnect/backoff_wait/cred_ops/input_reject）；测试钩子: 注入连接失败序列、会话超时、畸形输入、擦除失败；安全断言: 日志缓冲中不得出现明文密钥（mock 提供 `secret_canary` 检测）。
8. **安全/量产**: 无默认口令/无内置配网密钥；凭据不以明文入日志/不入镜像（静态规则 + 检查记录）；镜像检查本身 NOT_RUN；法规 SKU OUT。

**决策与取舍**: ADR-09（SDIO 主机接口 + bcmdhd 仅配置建议）、ADR-17（错误码映射策略）。**P**: P-WIF-01（模组例占位）、P-WIF-02（退避策略形态: 指数+上限，参数待定）、P-WIF-03（凭据 blob 大小上限占位）、P-WIF-04（HAL/IO 错误码: NACK→`COMMON_ERR_IO`+`FAULT_HAL` 日志；FU-W2-02 done）、P-WIF-05（prov 会话与 wif_sm 分离；FACTORY_RESET 前调用方先 `wif_prov_session_cancel`）。

**失败模式**

| 失败模式 | 触发 | 切片行为 |
|---|---|---|
| 连续连接失败 | mock 序列 | 退避到上限 → FAILED + 事件 |
| 配网会话超时 | 注入超时 | 关闭会话 + 回 UNPROVISIONED |
| 畸形凭证/输入 | 注入超长/非法字符 | 拒绝 + 计数，不落盘 |
| 温度过高事件 | BAT 广播 | 触发 `wif_derate_hook` 占位（不实现策略数值） |
| 擦除失败 | mock 返回错 | 保持失效态 + 错误码，不入 CONNECTED |

**S3 任务**: WP-S3-WIF-01…06（状态机+退避、凭据接口+静态规则、配网安全、温度联动+版本、bcmdhd 配置建议文档、WIF DTS 草稿 CR）。**单测**: UT-WIF-01…05。**EV**: D-EV-02/03。

## 8. USB 设计切片（插拔检测 + 供电状态机 + 描述符结构校验）

**范围与 REQ 映射**: USB-04（A，插入/拔出检测上报 BAT）、USB-06（A，插拔鲁棒性状态机）；USB-05（电源切换时序）NOT_RUN 但设计边界定稿（与 BAT 的唯一 owner 划分）；USB-01/02/03/07/08 NOT_RUN；USB-09/10 OUT。共享: REQ-SHR-08、SHR-11。

1. **架构与数据/控制流**: `usb_vbus_sm`（`DETACHED` → `DEBOUNCE` → `ATTACHED_REPORTED` → …；输入 `usb_vbus_evt_t`（来自 `extcon`/GPIO/vbus 抽象）→ 去抖 → **经单向 sink 契约上报 BAT**: 公共头 `src/common/power_evt.h` 定义 `power_evt_t{source, present, type_hint}` + `power_evt_sink_ops_t`（`usb_types.h`/`bat_types.h` 为该公共头的类型别名，无字段扩展；P-USB-04，ADR-15；**FU-W2-01 done 2026-12-27**：USB 上报 `source=POWER_EVT_SRC_USB`，`usb_power_if.c` 校验 source 必为 USB；BAT `bat_chg_sm.c` 的 `bat_power_sink_ops()` 接地到 `bat_post_power_evt`，BAT 仍为语义权威）；**不做供电切换/限流决策**（REQ-SHR-08: USB 检测上报，BAT 决策；A-03/D-01 默认）。描述符校验器 `usb_desc_validate(desc_blob)` 纯结构校验。
2. **硬件接口（基线）**: `K:arch/arm/boot/dts/rv1126.dtsi:1150`（`u2phy0`）、`:1161`（`u2phy_otg`）、`:1173`（`u2phy1`）、`:1187`（`u2phy_host`）、`:2558`（`usbdrd`，`:2559` `rockchip,rv1126-dwc3`/`rockchip,rk3399-dwc3`）、`:2568`（`dwc3@ffd00000`，`:2569` `snps,dwc3`、`:2572` `dr_mode = "otg"`、`:2573` `maximum-speed = "high-speed"`、`:2574` `phys = <&u2phy_otg>`、`:2588` disabled）、`:2592`（`usb_host0_ehci`）、`:2605`（`usb_host0_ohci`）；板级 `K:arch/arm/boot/dts/rv1126-evb-v10.dtsi:1277-1283`（`&u2phy0`，`:1279` `vup-gpios = <&gpio0 RK_PC1 GPIO_ACTIVE_LOW>`，`:1280-1282` otg-port）、`:1285-1291`（`&u2phy1`，`:1289` `phy-supply = <&vcc5v0_host>`）、`:1299`（ehci）、`:1303`（ohci）、`:1307-1314`（`&usbdrd`、`&usbdrd_dwc3`，`:1313` `extcon = <&u2phy0>`）；`K:arch/arm/boot/dts/rv1126-bat-ipc-v10.dts:51`（charger `extcon = <&u2phy0>`）；驱动 `K:drivers/usb/dwc3/dwc3-of-simple.c:175`（`rockchip,rk3399-dwc3`）、`K:drivers/phy/rockchip/phy-rockchip-naneng-usb2.c:1924`（`rockchip,rv1126-usb2phy`）；defconfig `K:arch/arm/configs/rv1126_defconfig:244-260`（XHCI/EHCI/OHCI/STORAGE/DWC3/GADGET/configfs、UVC :260、UAC1/2 :258-259、`USB_GADGET_VBUS_DRAW=500` :253）。
   - **拟改/新增（proposed）**: 功能组合占位 = device 通用组合（P-USB-01；UVC/MSC 描述符仅结构校验不做功能）；DTS 片段草稿复用 evb USB 使能例（CR）。供电切换时序 = UNK-USB-06 / USB-05 NOT_RUN。
3. **时序/预算**: 去抖窗口 `P-USB-02`（配置项，无来源数值不写死）；端点预算上限 = UNK-USB-04（占位表，仅结构）；枚举时延 NOT_RUN。
4. **并发**: 状态机单线程；上报接口异步投递给 BAT（经 `usb_power_sink_ops_t` → BAT 的 `bat_power_sink_ops()` → `bat_post_power_evt`，不阻塞）；描述符校验纯函数无状态。
5. **错误/恢复**: 抖动 → 去抖窗口内多次边沿只产生一次事件；重复上报 → BAT 侧幂等；描述符校验失败 → 错误码（长度/一致性/字段）拒绝；校验器自身不分配内存。
6. **构建/配置**: 主机编译；描述符表另存 `P-USB-03`（占位 bytes，字段来自结构定义而非目标数值）。
7. **可观测/可测**: 事件日志（边沿、去抖丢弃、最终上报）；计数；注入钩子（抖动序列、长插拔、坏描述符）。
8. **安全/量产**: 无量产 VID/PID/序列号（OUT）；不改 dr_mode（保持基线 `"otg"` 描述性引用）。

**决策与取舍**: ADR-10（device 通用组合占位 + dwc3 otg 基线引用 + 供电切换不实现）、ADR-15（USB↔BAT 电源事件契约）。**P**: P-USB-01（组合占位）、P-USB-02（去抖窗口配置项）、P-USB-03（描述符结构模板）、P-USB-04（单向电源上报契约 `power_evt_t`+`power_evt_sink_ops_t`（`src/common/power_evt.h`）；sink 由 BAT `bat_power_sink_ops()` 接地 `bat_post_power_evt`；FU-W2-01 done）。

**失败模式**

| 失败模式 | 触发 | 切片行为 |
|---|---|---|
| 边沿抖动 | 注入快速 on/off | 去抖后单次上报 + 丢弃计数 |
| 上报丢失 | BAT mock 拒绝 | 入队重试/保持待报（幂等） |
| 描述符结构错 | 注入坏长度/地址重复 | 校验失败返回错误码 |
| 供电角色混淆 | 外部要求 USB 做限流 | 设计拒绝: 交 BAT（SR-08） |

**S3 任务**: WP-S3-USB-01…04（插拔状态机、描述符模板+校验器、上报 BAT 端口 + 供电边界文档、DTS 草稿 CR）。**单测**: UT-USB-01…04。**EV**: D-EV-02/03。

## 9. BAT 设计切片（充电/电量换算/温控/低电动作状态机）

**范围与 REQ 映射**: BAT-01（A*，充电管理→按“IC 自主、固件跟踪”占位）、BAT-02（A，电量换算/上报精度 NOT_RUN）、BAT-03（A*，温度门限占位）、BAT-04（A，低电两级）、BAT-05（A，低电关机顺序）、BAT-08（A，硬件保护边界）、BAT-09（A，权威源）、BAT-10（A，电量计异常降级）。NOT_RUN: BAT-06；OUT: BAT-07。

1. **架构与数据/控制流**: `chg_sm`（`NO_CHARGER`/`CHARGING`/`CHARGE_DONE`/`CHARGE_FAULT` 由 charger 状态位驱动，仅跟踪不控流）；`gauge_conv`（mock 原始值 → 0..100 占位线性表，表为空即 UNK）；`thermal_sm`（`NORMAL`/`WARN`/`CRITICAL`，阈值表空，占位枚举）；`lowbat_sm`（两级: `WARN`（广播）→ `SHUTDOWN`（强制））；`shutdown_seq`（顺序: 业务落盘 → 断 WiFi → 停外设 → 断电，REQ-BAT-05/SHR-11）；事件总线 `bat_evt_pub` 唯一发布者。**W2 实现约定（P-BAT-05…08）**: 状态枚举含新增 `UNKNOWN`/`NO_DATA`；温度量纲假设 = 读数与阈值表同单位、“越大越热”（A-BAT-02/P-BAT-05）；去抖仅覆盖阈值类转换，`UNKNOWN` 转换不去抖（P-BAT-06）；无超时/时钟配置时关机序列 = 单次尝试后放弃并继续（P-BAT-07）；`SHUTDOWN` 永久锁存（P-BAT-08）；`BAT_PERCENT_MAX 100u` 为 0..100 比例尺常量（结构常量，免 P/UNK 登记，见 §12）。
2. **硬件接口（基线）**: `K:arch/arm/boot/dts/rv1126-bat-ipc-v10.dts:41-52`（`charger` = `gpio-charger` :42；`gpios = <&gpio0 RK_PB2 GPIO_ACTIVE_LOW>` :45；`charge-status-gpios = <&gpio0 RK_PB1 GPIO_ACTIVE_LOW>` :47；`charge-current-limit-gpios = <&gpio0 RK_PC3 GPIO_ACTIVE_HIGH>, <&gpio0 RK_PC2 GPIO_ACTIVE_HIGH>` :48-49；`charge-current-limit-mapping = <2000000 0x03>, <500000 0x00>` :50（基线样例值，仅引用不改写）；`extcon = <&u2phy0>` :51）、`:54-56`（`gpio-poweroff`，`gpio0 RK_PA0`）；EVB PMIC `K:arch/arm/boot/dts/rv1126-evb-v10.dtsi:590`（rk809）、regulator 树 `:623-791`（如 `vcc3v3_sys` :660、`vcc_dovdd` :732、`vcc5v0_host` :782）、`:142`（vcc5v0_sys）、`:151-153`（vdd_npu pwm-regulator，pwm0）；`K:arch/arm/boot/dts/rv1126.dtsi:1105`（`cru`）、`:1097`（`pmucru`）。驱动 `K:drivers/power/supply/gpio-charger.c:389`、`cw2015_battery.c:577`、`cw2017_battery.c`、`cw221x_battery.c`、`bq25700_charger.c`、`rk817_charger.c`、`rk817_battery.c`；defconfig `K:arch/arm/configs/rv1126_defconfig:183`（POWER_SUPPLY=y；具体电量计/charger 驱动未在该 defconfig 见到 → 配置建议）。**电量计（cw2015/cw2017/bq 系列）无 rv1126 DTS 节点** → 自建 I2C 节点草稿 `dts/rv1126-poc-bat.dtsi`（地址/中断 = UNK-BAT-05）。
   - **拟改/新增（proposed）**: 电量计驱动选型占位 P-BAT-01；充电例沿用 gpio-charger 形态样例（P-BAT-02）。
3. **时序/预算**: 温度门限/低电阈值/去抖次数/关机各级延时 = UNK-BAT-06/07；电池规格 = UNK-BAT-07；**均不设默认数值**；阈值表为空对象，运行时报“未配置”而非猜测。
4. **并发**: 事件总线单写多读（订阅者以回调注册，BAT 发布线程唯一）；低电动作经状态机串行；`shutdown_seq` 有超时上限（`P-BAT-03`）避免挂死；充电器状态采样周期 `P-BAT-04`。
5. **错误/恢复**: 电量计无响应/校验错 → `gauge_ok=false`、报 `BAT_ERR_GAUGE`、保留上次值并标注“不可信”，低电保护退化为“无法判定”（不猜测百分比，BAT-10）；充电器状态非法组合 → `CHARGE_FAULT` 事件；温度读数缺失 → `thermal=NORMAL` 不成立，改为“未知，同上报”；关机序列被阻塞 → 超时后继续后续步骤并记录（不无限等待）。
6. **构建/配置**: 主机编译；阈值表文件（YAML? 不引入依赖 → 纯 C 数组 + 生成脚本可选）初始为空/UNK 占位；不改基线 DTS。
7. **可观测/可测**: 事件日志（charge/thermal/lowbat 迁移）；计数；注入钩子（gauge 错误、温度越界、充电器抖动、关机步骤阻塞）。
8. **安全/量产**: 硬件保护边界（BAT-08）: 过压/过流/温度由充电 IC/保护电路负责，固件不复制硬件保护；关机顺序（低电）符合 REQ-BAT-05；无凭据。

**决策与取舍**: ADR-11（gpio-charger 例为跟踪接口+电量计占位）。**P**: P-BAT-01（电量计驱动占位）、P-BAT-02（充电形态样例外）、P-BAT-03（关机序列超时配置项）、P-BAT-04（采样周期配置项）、P-BAT-05（温度量纲假设: 同单位、越大越热，A-BAT-02）、P-BAT-06（状态含 UNKNOWN/NO_DATA；去抖仅阈值类）、P-BAT-07（无超时/时钟配置: 单次尝试后继续）、P-BAT-08（SHUTDOWN 永久锁存）。

**失败模式**

| 失败模式 | 触发 | 切片行为 |
|---|---|---|
| 电量计 NACK/坏数据 | mock 注入 | `gauge_ok=false` + 事件 + 不猜值（BAT-10） |
| 温度越界 | 注入超阈 | 迁移 + 广播（阈值来自表，空表不上报判定） |
| 低电两级 | 注入 SoC 下降 | WARN 广播 → SHUTDOWN → 顺序断言 |
| 关机步骤阻塞 | 注入超时 | 超时后继续 + 记录（P-BAT-03） |
| 充电器状态非法 | 注入位组合 | CHARGE_FAULT + 事件 |

**S3 任务**: WP-S3-BAT-01…05（充电状态机、电量换算、温控/低电+关机顺序、mock+故障注入、DTS 草稿 CR）。**单测**: UT-BAT-01…06。**EV**: D-EV-02/03。

## 10. 共享初始化与运行时权威（摘要，详见 shared-resources.md）

- **顺序模型（REQ-SHR-06，proposed A-SHR-01）**: ① 电源轨建立（PMIC/regulator，SR-01）→ ② 时钟建立（cru/pmucru + 门控，SR-02）→ ③ 复位释放（SR-04）→ ④ 总线（I2C/SDIO/SPI，SR-03 pinmux）→ ⑤ 功能链路（CAM: sensor→MIPI/DPHY→ISP/ISPP→编码；AUD: codec→I2S；WIF: SDIO→固件；USB: PHY→dwc3；BAT: charger→gauge）。各步数值 = UNK-CAM-07 / UNK-SHR-05。
- **唯一 writer 与 CR**: 共享 DTS/pinmux/时钟电源初始化/defconfig 只能由共享 writer 经 CR 修改（REQ-SHR-05）；`src/common/**` 与 `dts/rv1126-poc-*.dtsi` 为 ADR-12 decided 写白名单: 写者 `driver-engineer`、`build-engineer` 只读、变更走 CR 队列；模块设计不得直接改基线（ADR-14）。
- **运行时权威源（REQ-SHR-08…13）**: 见 shared-resources.md §4（表: 事件→决策方→订阅者）。
- **init 顺序模型落点**: CAM §3（顺序校验器）可复用于共享顺序校验（共享步骤表 `sys_init_order[]` 由 WP-S3-SYS-01 提供，均为 UNKNOWN 参数占位）。

## 11. 未知项、待验证点与 hw-reviewer 风险点

**未知项**: 本设计新增 36 条 UNK（`unknowns.md` §1，数值/选型占位；含时序量 UNK-IMU-07 单列、W2 新增 UNK-AUD-08/UNK-IMU-09）与 10 条假设（`unknowns.md` §2，A-*，含 A-BAT-02）；设计复核前不得用具体数字填充。

**给 hw-reviewer（#max）的风险点（3–5+ 条，逐条可证伪）**

- **R-1 DTS 族错配**: 基线同时存在 arm 与 arm64 两套 rv1126* DTS；若审查/实现误引 `arch/arm64/boot/dts/rockchip/rv1126b*`（RV1126B），节点与中断/时钟不通用。核对方法: 所有依据引用（`K:` 路径:行号）须落在 `K:arch/arm/boot/dts/` 下非 B 版文件；不得引用 `arch/arm64/boot/dts/rockchip/rv1126b*`（该词仅允许出现在 ADR-01 与 §0 的排除说明中）。
- **R-2 PWM/引脚归属冲突**: `pwm2/pwm3` 在 bat-ipc 例作 LED、在 evb-v10 例 `pwm3` 作背光（`rv1126-evb-v10.dtsi:44`）、`pwm0` 作 `vdd_npu`（`:153`）；同一 pinctrl 组可能被多模块复用（如 `i2c1` 挂 3 个 sensor 例）。任何模块引用共享 pwm/pinctrl/引脚前须在 SR-06/SR-03 登记归属。**装配链注（nit-2）**: evb-v10 原始文本中 `pwm3` 背光/`pwm0` `vdd_npu` 属未套装配链的视图；`rv1126-evb-v13.dtsi:8-10` 把 `&backlight` 改用 pwm0 且 `&pwm3` disabled（:16-18），`rv1126-evb-v12.dtsi:8-9` `/delete-node/ vdd-npu; /delete-node/ vdd-vepu;`——**以装配链合并后为准，CR 时重查**（归属结论不变: 仍由 SR-06 CR 登记）。
- **R-3 阈值/时序空表**: 温度门限、低电阈值、去抖/退避/重试次数全为 UNK；若 S3 出现任何字面数值（除基线引用）即违反 A-15/REQ-SYS-12。
- **R-4 供电切换权威越界**: USB（USB-05 NOT_RUN）与 BAT 的供电/充电边界必须只有一处决策（REQ-SHR-08/09）；若 USB 切片出现充电电流控制或 BAT 切片依赖 USB 做判定，视为越界。
- **R-5 IMU 节点凭空引用**: 基线无 IMU DTS 节点；草稿节点若在 S3 被当成“已验证存在”或引用不存在的 `&i2cN` 标签（实际标签名待板级确认），属编造。所有 IMU DTS 引用必须标 proposed + UNK-IMU-05。
- **R-6 LED 语义/输出耦合**: A-10 优先级表与占位语义若在 S3 硬编码为"产品定稿"，或 LED 直接读其它模块状态而非事件（破坏 REQ-SHR-13），风险。
- **R-7 凭据明文**: WIF 切片若出现明文/可读凭据常量、日志输出密钥（secret_canary 未触发即疑似漏检），或凭据落 host 文件。
- **R-8 构建证据虚报**: 若 `host-test log` 缺失/退出码非 0，或把 NOT_RUN/BLOCKED 记 PASS（P-06/C3 违规）。

**评审出口（已达成，v0.5）**: 上列 R-1…R-8 逐条有结论（轮次 2 全量复核: 7 PASS + R-3 有保留，Critical 0 / Major 0；记录 `docs/design/hw-review.md`）；**M2 于 2026-12-27 签批通过**（签批人 `Franke`，结论“通过（接受所列保留项）”；保留项: bcmdhd 未审阅、R-3 阈值/时序空表不得写入无来源字面值）；**S3 允许派发**（`m2-checklist.md` v0.5）。

## 12. S3 W2 缺口裁定（G-W2-1…8，2026-12-27；实现方反馈，全部文档级裁定）

| 缺口 | 裁定（接受实现 / 另定） | 落点与去向 |
|---|---|---|
| G-W2-1 USB↔BAT 电源事件契约不一致（设计写 `bat_power_evt_t`/`bat_post_power_evt`；实现为 USB `usb_power_report_t`+`usb_power_sink_ops_t`、BAT `bat_post_power_evt`） | **另定（契约对齐）；FU-W2-01 已实现（done，2026-12-27）**: 语义权威 = BAT 决策侧入口 `bat_post_power_evt`（REQ-SHR-08）；公共头 `src/common/power_evt.h` 定义唯一 `power_evt_t{source,present,type_hint}` + `power_evt_sink_ops_t`；`usb_types.h`/`bat_types.h` 改为该公共头的**类型别名**（字段一一对应、无扩展）；`usb_vbus_sm.c` 上报 `source=POWER_EVT_SRC_USB`，`usb_power_if.c` 校验 source 必为 USB；`bat_chg_sm.c` 新增 `bat_power_sink_ops()` 接地到 `bat_post_power_evt`；冒烟 USB report→sink→`bat_post_power_evt` PASS（0 failures） | ADR-15（proposed）、§8.1/§8.4、P-USB-04、handoff §7 FU-W2-01（done）、shared-resources CR-W2-01（已复核通过（已关闭）—W2 复核轮次 1） |
| G-W2-2 IMU ISR 签名（实际 `imu_irq_handler(ctx, raw, raw_len)`，ts 在 handler 内由 `mono_clock_ns()` 生成） | **接受实现**: 签名定为 `imu_irq_handler(void *ctx, const uint8_t *raw, size_t raw_len)`；时间戳在 handler 内由注入式 `mono_clock_ns()` 取（A-06 允许：时基可注入，模拟测试用注入时钟控制 ts）；平台是否提供硬件 IRQ 时间戳 = UNK-IMU-09，若可用另开条件 follow-up 增 `ts` 变体（现在不改） | ADR-16（proposed）、§5.1、P-IMU-04、UNK-IMU-09 |
| G-W2-3 `IMU_CHIP_ID_UNKNOWN = 0` 哨兵（真实 WHOAMI=0 时无法探测） | **接受（附条件）**: 0 作 UNKNOWN 哨兵（P-IMU-05）；选定器件 WHOAMI 实际值/是否可为 0 = UNK-IMU-09；若确认可为 0 → 条件 follow-up 改 `id_valid` 布尔标志（现在不改） | §5.5、P-IMU-05、UNK-IMU-09 |
| G-W2-4 WIF 无 HAL/IO 错误码（NACK 初映射 `COMMON_ERR_BLOCKED` + 日志 `FAULT_HAL`） | **已按 FU-W2-02 实现（done，2026-12-27）**: 记为 P-WIF-04；`src/common/common_types.h/.c` 追加 `COMMON_ERR_IO`（名称 `"IO"`；旧枚举值未重排，位于 `COMMON_ERR_BLOCKED` 之后、`COMMON_ERR_COUNT` 之前，`COMMON_ERR_COUNT` 8→9）；`wif_ops_mock.c`/`wif_cred_mock.c` 的 `status_from_fault` NACK 默认分支改 `COMMON_ERR_IO`，保留 `FAULT_HAL` 日志；全仓库无 `common_status_t` 条件 switch（仅名称表补项）；W2 初期的 `COMMON_ERR_BLOCKED` 映射已被取代 | ADR-17（proposed）、§7.5、P-WIF-04、handoff §7 FU-W2-02（done）、CR-W2-02（已复核通过（已关闭）—W2 复核轮次 1） |
| G-W2-5 WIF `wif_prov` 会话与 `wif_sm` 状态分离；FACTORY_RESET 前须先 `wif_prov_session_cancel` | **接受为文档约定**（P-WIF-05）：调用方先 cancel 再 factory_reset，已在头注释写明；UT-WIF-04 按该序列断言 | §7.1、P-WIF-05 |
| G-W2-6 BAT 降级语义（温度量纲/去抖/无超时/锁存/新状态） | **接受并登记**: ① 温度读数与阈值表同单位、“越大越热”为假设（A-BAT-02/P-BAT-05，验证 = UNK-BAT-06/07）；② 状态枚举新增 `UNKNOWN`/`NO_DATA`，去抖仅覆盖阈值类转换、UNKNOWN 转换不去抖（P-BAT-06）；③ 无超时/时钟配置时关机序列 = 单次尝试后放弃并继续（P-BAT-07）；④ `SHUTDOWN` 永久锁存（P-BAT-08） | §9.1/§9.4/§9.5、A-BAT-02、P-BAT-05…08 |
| G-W2-7 AUD（`aud_prio_t` 未定义；`aud_gain_map_bind`/`aud_sm_apply_gain`/`aud_status_t` 未登记） | ① `aud_prio_t` 仅保证缺省占位 `AUD_PRIO_UNKNOWN`（P-AUD-05）；业务优先级取值 = UNK-AUD-08，无来源不赋值，新增取值须设计变更；② 登记 P-AUD-06（`aud_gain_map_bind` 注入缝，类 P-LED-08）、P-AUD-07（`aud_sm_apply_gain`）、P-AUD-08（`aud_status_t`） | §4.1、P-AUD-05…08、UNK-AUD-08 |
| G-W2-8 结构常量是否登记（`aud_ring` 的 `(idx<<1)|busy` 打包、`BAT_PERCENT_MAX 100u`、`IMU_EVT_WIRE_VERSION/BYTES`） | **确认免 P/UNK 登记**（非硬件参数/非可配置时序，属内部表示、比例尺或 wire 表示常量；仍受“无来源硬件数值不得出现”约束）；文中各章已注 | 本节；§4.4/§5.1/§9.1 注 |

- 计数（W2 裁定后；2026-12-27 W3 收口刷新，计数不变）: P 项 29 → **42**（W2 裁定 +13）→ **44**（复核追加 +2: P-IMU-06 队列 seqlock 契约、P-SYS-02 `mono_clock` ISR 安全契约）；UNK 34 → **36**（+UNK-AUD-08、UNK-IMU-09）；A 9 → **10**（+A-BAT-02）；ADR 14 → **17**（+ADR-15…17；M3 2026-12-27 通过后转 `accepted` → 16 accepted + 1 decided）；follow-up: FU-W2-01/02/03 **全部 done 且复核通过**（FU-W2-03 经 delta 复核，commit `3520301`）→ 待派 FU = 0；CR **+3**（CR-W2-01/02 轮次 1、CR-W2-03 轮次 2 均已复核通过〔已关闭〕；CR-W1-01…03 待裁决）；WP 38/38 已实现（W1 11 + W2 21 + W3 6）；S4 完成 42/42 UT、M4 通过（2026-12-27，`m4-checklist.md` v0.2）。
- W2 复核轮次 1（hw-reviewer，2026-12-27；记录 `docs/design/hw-review-w2.md`〔build-engineer 写〕）: 结论 **条件通过（历史；已由轮次 2 delta 闭环 → 通过）**（Critical 0 / Major 2 / Minor 1 / Nit 1；触发项 7/8 通过，仅 IMU-03 FAIL）——F-1 IMU 队列 seqlock 屏障（P-IMU-06）、F-2 `mono_clock` ISR 安全（P-SYS-02；CR-W2-03）、F-3 断言（IMU/SYS 侧闭环；AUD 侧 `src/audio/aud_types.h` 留 follow-up）、F-4 nit。**轮次 2（delta，fresh reviewer，commit `3520301`）: Critical 0 / Major 0 / Minor 0 / Nit 1；F-1/F-2/F-3〔IMU、SYS〕/F-4 全部闭环，出口=“可结清” → W2 出口 = 通过**（未闭: AUD 断言 follow-up、S4 并发/交替覆写用例，不阻塞）。
- W3 复核轮次 1（hw-reviewer，2026-12-27；记录 `docs/design/hw-review-w3.md`）: Critical 0 / Major 0 / Minor 3 / Nit 1；CAM-01…05 5/5 PASS（CAM-03 触发项 PASS）；DTS-01 PASS（保留: dtc/DTB NOT_RUN、CR-W1-01…03 待裁决）→ **W3 出口 = 通过**（“可过”）；3 minor + nit 已修（`4b008d2`：`cam_log.h` 单事件表、known 哨兵校验 + 共享来源 helper、`w3/gen-compile.log`；修复后两轮编译 exit 0 / 0 告警 / 44 对象，无修复后 delta 复核记录，已列为 M3 保留项并被接受）；**M3 于 2026-12-27 签批通过（`Franke`，接受所列保留项）→ S4 可派发**（`m3-checklist.md` v0.2）；**S4 完成（2026-12-27，42/42 UT，`e60cc06`）→ M4 于 2026-12-27 签批通过（`Franke`，接受 §4 保留项）→ S5 可派发（PoC 口径：真机/板级 NOT_RUN）**（`m4-checklist.md` v0.2；S4 无 hw-reviewer 复核记录，M4-EV-12 未满足但被签批接受）。
- 纪律: 上述 P 项均非硬件数值；温度量纲为假设，阈值/周期/超时等仍禁字面值（R-3 保留项延续）。
