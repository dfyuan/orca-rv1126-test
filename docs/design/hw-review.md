# hw-review · S2 设计复核记录（范围收紧轮，轮次=1）

- 复核方: hw-reviewer（#max，只读）；日期: 2026-12-27；被审: `docs/design/*.md` v0.1；基线 K = `ref/sdk/rv1126/rockchip-linux-kernel`（本地检出）
- 范围（仅 4 项收紧检查，非 R-1…R-8 全量）: (a) 8 条基线行号抽查；(b) 未定阈值/时序是否写成字面数值；(c) IMU 节点是否凭空、是否标 proposed；(d) M2 物证 D-EV-01…D-EV-10 缺口是否如实标注。

## 1. 抽查结果（8 条引用）

| # | 引用 | 结论 | 实际行内容 |
|---|---|---|---|
| 1 | rv1126.dtsi:2415 | 真实 | `sdio: dwmmc@ffc70000 {`（:2419-2420 时钟、:2423 `max-frequency = <200000000>`、:2425 pinctrl、:2427 disabled，与 design.md:178 一致） |
| 2 | rv1126.dtsi:2693 | 真实 | `#include "rv1126-pinctrl.dtsi"` |
| 3 | rv1126.dtsi:356 | 真实 | `mipi_csi2: mipi-csi2 {` |
| 4 | rv1126.dtsi:1150 | 真实 | `u2phy0: usb2-phy@ff4c0000 {` |
| 5 | rv1126.dtsi:2558 | 真实 | `usbdrd: usb0 {`（:2559 含 `rockchip,rv1126-dwc3`/`rockchip,rk3399-dwc3`、:2572 `dr_mode = "otg"`、:2588 disabled，一致） |
| 6 | rv1126-evb-v10.dtsi:190 | 真实 | `wireless_wlan: wireless-wlan {`（:197 `wifi_chip_type = "ap6255";` 一致） |
| 7 | rv1126-bat-ipc-v10.dts:41 | 真实 | `charger {`（:42 gpio-charger、:45/:47/:48-49 gpios、:50 mapping、:51 extcon，与 design.md:233 逐项一致） |
| 8 | rv1126_defconfig:152 | 真实 | `# CONFIG_BCMDHD is not set` |

- 命中 **8/8**；全部落在 `K:arch/arm/boot/dts/`（或 `arch/arm/configs/`）非 B 族（R-1 抽查 PASS）。
- 附带核对（8 条之外）: evb-v10:860 `data-lanes = <1 2 3 4>`、bat-ipc:79/:85 `pwms = <&pwmN 0 50000 0>`、bat-ipc:50 mapping、defconfig:207-208/:253/:303/:306 均与原文及引用行号一致，属基线样例原样引用，未改写为产品值。

## 2. 其余 3 项检查

- (b) 字面阈值/时序: 未发现温控/低电/退避/重试/去抖/超时以字面数值出现；均以 `P-*`（proposed）或 `UNK-*`（空表）表达；数字仅见于带行号的基线引用、`100%` 覆盖率目标、`0..100` 电量刻度。**PASS**
- (c) IMU 节点: 基线 `arch/arm/boot/dts/rv1126*.dts*` grep 无 IMU/iio 节点（仅命中 `maximum-speed`）；design.md:125 / ADR-07 / UNK-IMU-04/05 均写 proposed 自建草稿 + `&i2cN` 待确认，无"已确认"表述。**PASS**
- (d) M2 物证: D-EV-09、D-EV-10 显式"未满足"；D-EV-04/05/07 缺口写明；抽验计数吻合（trace 89 REQ、UNK 33、A 9、WP 37、NOT_RUN 22、OUT 10、SR 12、ADR 14）。**PASS**（1 处 minor 见 M-1）

## 3. Findings

Critical: 0 ｜ Major: 0 ｜ Minor: 2 ｜ Nit: 0

- **M-1（Minor）** 位置: `m2-checklist.md:18`（D-EV-07）
  依据: 写"**1 项待 lead 确认**（`src/common/**`、DTS 草稿路径）"，实际为两项独立决策（`unknowns.md:73` ①②: `src/common/**` 写范围；`dts/rv1126-poc-*.dtsi` 落位）。
  建议: 改为"2 项待 lead 确认"并分列，避免签批时漏确认第二项。

- **M-2（Minor）** 位置: `unknowns.md:24`、`:46`（UNK-IMU-07）
  依据: "上报周期/队列容量"整体归为"纯配置类（非硬件数值）"，但"上报周期"属时序量，且 `design.md:126` 将采样率/时间戳精度并列在 UNK-IMU-06/07。
  建议: 拆项，或将"上报周期"单列并注明取得来源前不得取字面值，防止 S3 以"纯配置"为由写入无名周期。

## 4. M2 结论建议

- 建议: **附条件可提交人工签批（本次范围内无 critical/major）**。
- 条件: ① 人工签批（D-EV-10）；② lead 确认 D-EV-07 两项路径；③ 本记录仅覆盖 4 项收紧检查，**R-1…R-8 全量逐条结论未执行**（D-EV-09 仅部分满足）——若按 `m2-checklist.md` 原文口径关闭 D-EV-09，需补一轮完整复核，或由签批人在签批栏显式接受本记录范围。

轮次 = 1

---

# hw-review · S2 设计复核记录（全量轮，轮次=2）

- 复核方: hw-reviewer（#max，只读）；日期: 2026-12-27；被审: `docs/design/*.md`（design/shared-resources/decisions/unknowns/handoff/trace v0.1、handoff v0.2、m2-checklist v0.3）；基线: K = `ref/sdk/rv1126/rockchip-linux-kernel` @ `77168c8d5`（本地检出，缺 nouveau aux 3 文件）、O = `ref/sdk/rv1126/OpenHD-RV1126-OS` @ `978fc46d9`；参照: `docs/requirements-assessment.md` v0.5、`docs/multi-agent-firmware-plan.md`、`docs/requirements/sdk-baseline-manifest.md`
- 范围（用户 2026-12-27 选定路径①）: **R-1…R-8 全量逐条**；(a) 轮次 1 的 M-1、M-2 是否真修；(b) ADR-12 decided 在 decisions / shared-resources / m2-checklist / handoff / design / unknowns 六处一致性；(c) D-EV-01…D-EV-10 状态与实际核对；(d) 关键 `K:`/`O:` 引用逐行实证（不沿用轮次 1 结论）。
- 方法: 8 份文件全文通读；实读基线 rv1126.dtsi、rv1126-evb-v10.dtsi、rv1126-evb-v13.dtsi、rv1126-evb-v12.dtsi、rv1126-evb-ddr3-v13.dts、rv1126-bat-ipc-v10.dts、rv1126-ai-cam-plus.dts、rv1126_defconfig、drivers/iio/imu 目录、6 个驱动指认行（mipi-rx:1609、dwc3-of-simple:175、naneng-usb2:1924、pwm-rockchip:2454、gpio-charger:389、cw2015:577 全中）与 O: 三文件（195/39/6 行，loaderimage 存在）。

## 1. R-1…R-8 逐条结论

| R | 结论 | 依据（本轮实证） |
|---|---|---|
| R-1 DTS 族 | **PASS**（附 minor-1 勘误） | `rv1126b`/`arm64` 仅出现在 ADR-01、design §0/:14、§11/:269、unknowns:65、m2 D-EV-01 的**排除说明**；全部 `K:` 依据在 `arch/arm/boot/dts/`（非 B）、`arch/arm/configs/`、驱动路径。逐行命中: rv1126.dtsi 35/356/967/991/1003/1097/1105/1132/1141/1150/1161/1173/1187/1607/1632/1648/1664/1695/1774/1895/1965/2064/2415/2558/2568/2572/2578/2592/2605/2693；evb-v10 42-44/107-118/120/142/151-153/190-197/483/497/572/590/623-791/793/799/808/812/837-864/866/906/1007/1145/1170/1248-1261/1277-1314；bat-ipc 41-56/71/76-90/79/85/146-151/266；ai-cam-plus 15/18-25/22/23；defconfig 152/183/206-208/234-239/244-260/253/266-269/303/306；装配链 ddr3-v13:6-7→v13:6→v12:6。 |
| R-2 PWM/引脚 | **PASS**（附 nit-2） | evb-v10:42-44 backlight=`pwm3`、:151-153 `vdd_npu`=`pwm0`、bat-ipc:76-90 blue=`pwm3`:79 / red=`pwm2`:85、evb-v10:808 `&i2c1` 下 ar0230@10:812 / ov4689@36:837 / os04a10@36:866 全部实证；设计不把任何 PWM/引脚写为产品归属，统一 SR-03/SR-06 CR（UNK-LED-05、UNK-SHR-07、R-2/:270-271）。 |
| R-3 阈值/时序空表 | **有保留**（minor-2） | 数值扫描：温控/低电/退避/重试/去抖/超时/周期均无无来源字面值；数字仅限带行号基线引用（`pwms <... 50000 0>`、`max-frequency 200000000`、mapping `2000000/500000`、`VBUS_DRAW=500`）、`100%` 覆盖目标、`0..100` 电量刻度、计数与行号；表为空或 P-*/UNK-*。保留：unknowns.md:47 把 UNK-WIF-06/UNK-SYS-05 排除在字面值禁令外，与 design.md:271 冲突（minor-2）。 |
| R-4 供电权威 | **PASS** | shared-resources.md:19（SR-08）、:57 与 design.md:205、:232、ADR-10/:80、handoff:53 一致：USB 只检测上报（USB-04），充电/供电切换唯一决策归 BAT（REQ-SHR-08/09）；USB-05 NOT_RUN 且不实现切换；USB 侧无限流/切换接口，BAT 侧不依赖 USB 判定；关机顺序唯 BAT（SR-09/:20、:58）。 |
| R-5 IMU 节点 | **PASS** | `K:arch/arm/boot/dts/rv1126*.dts*` grep（imu/iio/mpu/icm/bmi/lsm6/pcie）仅误中 `maximum-speed`，确认基线无 IMU（亦无 pcie）节点；design.md:125、ADR-07/:59、UNK-IMU-04/05、handoff IMU-05 均标自建草稿 + `&i2cN`/地址/中断 = UNK-IMU-05（proposed），无"已确认"；6 个驱动族子目录实证存在。 |
| R-6 LED 语义/耦合 | **PASS** | design §6/:150-169：输入 `led_evt_t` 事件、输出 `led_sink_ops_t` 只经 sink 写一次；优先级标 A-10 基线（requirements-assessment.md:211）；语义表 P-LED-01、pattern=UNK-LED-04、未定义输出 `UNKNOWN`→全灭；SR-11/:22 与 §4/:60 确认只消费事件、不读他模块内部状态、硬件唯一写者；无产品定稿表述。 |
| R-7 凭据明文 | **PASS** | 设计全文无口令/密钥/凭据字面量；design.md:177（不透明 blob、禁明文日志/落盘）、:183-185（host mock 仅内存、`secret_canary`、静态规则、无默认口令/无内置密钥、镜像检查 NOT_RUN）、handoff:47（静态 grep + canary）齐备。 |
| R-8 构建证据 | **PASS** | 无虚报：m2-checklist:3/:20-21 D-EV-09/D-EV-10 显式未满足；D-EV-01…06/08 仅"已成稿"待复核；host-test log 仅为 S3 出口要求，未声称已存在；抽验计数与实物一致（trace 89 行: NOT_RUN 22、OUT 10、A* 15、A 41、FACT 1；UNK 34；A 9；SR 12；ADR 14；WP 37；UT 42）。 |

## 2. 轮次 1 两项 Minor 与 ADR-12 核对

- **M-1 已闭环（真修）**：m2-checklist.md:18/:31 将 ① `src/common/**` 写范围、② `dts/rv1126-poc-*.dtsi` 落位分列并标"已满足（ADR-12 decided）"，§5/:58 同步；handoff v0.2:19/:60/:66、shared-resources §3.1/:44-51、design:50-51/:259、unknowns:74、decisions:93-96 均落实白名单/写者/只读/CR。
- **M-2 已闭环（真修，针对原条目）**：unknowns.md:24 UNK-IMU-07 改为"上报周期（时序量；取得来源前不得取字面值）"，:25 新增 UNK-IMU-08（队列容量，配置类），计数 33→34 同步（unknowns:8/:47、design:17/:265、m2-checklist:16/:29）；design.md:126-127（§5 第 3/4 项）同步。同类残留另报 minor-2（新发现，非原条目）。
- **ADR-12 六处一致**：decisions:93-96 ↔ shared-resources:41/:44-51 ↔ m2-checklist:18/:31/:51/:58 ↔ handoff:19/:60/:66 ↔ design:50-51/:259 ↔ unknowns:74；与 plan §2.5 CR 机制、§6.1 所有权表口径兼容（未改 plan，以决议为准已写明）。

## 3. D-EV-01…D-EV-10 状态核对（m2-checklist v0.3）

- 一致：D-EV-01（§0/§1、ADR-01）、D-EV-02（7/7 模块 1–8 方面齐）、D-EV-03（89/89，状态计数抽验吻合）、D-EV-04（SR 12 项字段齐，UNK 明示）、D-EV-05（UNK 34、A 9 均带验证方法/责任人/关闭条件；抽检无无来源字面值）、D-EV-06（ADR 14，13 proposed + ADR-12 decided）、D-EV-08（NOT_RUN 22 / OUT 10 显式）与实物一致；D-EV-07 "已满足"与其 DoD（37 包写范围/验证方/出口证据齐）一致（WIF 交付物映射缺口见 minor-3，不推翻该状态）；D-EV-09 现文"未满足（待轮次 2）"与本轮落盘前一致，**本记录追加后应转"满足"**；D-EV-10 未填如实。未见把 NOT_RUN/BLOCKED/未执行记为 PASS。

## 4. Findings

Critical: 0 ｜ Major: 0 ｜ Minor: 3 ｜ Nit: 3

- **Minor-1（引用勘误，R-1）** 位置: `design.md:98`、`design.md:178`
  依据: design.md:98 写 `rv1126-bat-ipc-v10.dts:134`（`sound-dai = <&i2s0_8ch>`），实际在 **:68**（:134 是 `vdd_npu_vepu` 的 `compatible = "pwm-regulator"`）；design.md:178 写 "busy-width 4 :1250"，实际 evb-v10:1250 为 `bus-width = <4>;`（属性名拼错）。
  影响: S3 按行号/属性名检索落空；不影响 R-1 族结论与任何设计约束。
  建议: 分别改为 `:68`、`bus-width = <4>`。

- **Minor-2（R-3 口径冲突）** 位置: `unknowns.md:47`（关联 `:30` UNK-WIF-06、`:44` UNK-SYS-05）
  依据: unknowns.md:47 把 UNK-WIF-06（退避初值/倍率/上限/抖动）与 UNK-SYS-05（看门狗超时/关机步骤超时）归"纯配置类（非硬件数值）"，排除在"关闭前禁止取具体数值（共 30 条）"之外；而同文件 :67 与 design.md:271 的 R-3 明言"退避/超时"出现无来源字面数值即违规。同一批表得到相反约束。
  影响: S3 可援引"纯配置类"为退避/看门狗超时写入无名默认值时不被文字禁止（看门狗超时属安全相关时序）。
  建议: 将 UNK-WIF-06、UNK-SYS-05 移出"纯配置类"；或统一为"可配置但代码仅允许 UNKNOWN/注入，不得内嵌字面默认"。

- **Minor-3（设计→handoff 交付物缺口）** 位置: `design.md:179` vs `handoff.md:46-50`、`:60`
  依据: design §7.2 要求草稿 `dts/rv1126-poc-wif.dtsi`（CR）；handoff WP-S3-WIF-01…05 无该交付物（CAM/IMU/LED/USB/BAT 均有专用 DTS 包；仅 WP-S3-DTS-01 笼统含 `dts/rv1126-poc-*.dtsi`）；design §7 S3 任务（:199）同样未列该草稿。
  影响: WIF DTS 草稿无明确 WP/验证方/出口证据映射；handoff 与 design 对同一交付物不一致。
  建议: 增设 WP-S3-WIF-06（`dts/rv1126-poc-wif.dtsi`，hw-reviewer，文件 + CR 记录），或在 WP-S3-WIF-05 / DTS-01 交付物中显式承接。

- **Nit-1（状态词）** 位置: `decisions.md:5` vs `:93`
  依据: 约定仅定义 `proposed`/`accepted`，ADR-12 用 `decided`（六份文档一致用 decided，语义清楚）。
  建议: 约定行补 `decided`（用户已决），或统一为 accepted。

- **Nit-2（R-2 装配链覆盖未注）** 位置: `design.md:151`、`:270`（对照 `K:rv1126-evb-v13.dtsi:8-10`、`K:rv1126-evb-v12.dtsi:8-9`）
  依据: 引 evb-v10 原始值无误，但声明的主参考装配链实际把 `&backlight` 改 `pwm0` 并 `/delete-node/ vdd-npu`；"pwm0 被 vdd_npu 占"仅限未套 v13/v12 的 v10 文本。
  建议: R-2/SR-03 注一句"以装配链合并后为准，CR 时重查"（不改变 CR 登记结论）。

- **Nit-3（物证措辞）** 位置: `m2-checklist.md:17`（D-EV-06）
  依据: 标称"含备选、理由、影响"，实际仅 ADR-01…04 有独立"理由"行，余 10 条理由散见备选/背景（实质具备，形式不一）。
  建议: 措辞改"备选（含取舍理由）/影响"或补齐理由行。

## 5. M2 结论建议

- 轮次 1 两项 Minor（M-1、M-2）**已闭环**；R-1…R-8 全量 8 条均有结论（7 PASS + R-3 有保留），**Critical 0 / Major 0**，无未关闭阻塞项。
- 建议: **可提交人工签批（M2 可签）**；本记录落盘后 D-EV-09 转"满足"（若 lead/architect 要求先改 minor-2，则改后转）；D-EV-10 为唯一剩余门项（人工签批）。
- 非阻塞提醒: 建议签批前或随签批修 minor-1/2/3（均为文档级）并并入 nit-1/2/3；在 minor-2 修正前，S3 不得把 UNK-WIF-06/UNK-SYS-05 按"纯配置类"写入无名时序默认值。

轮次 = 2
