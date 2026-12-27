# WiFi 相机产品固件 · 多 agent 机制落地实施方案

- 版本: v0.1（待人工评审）
- 日期: 2026-12-27
- 状态: 提议方案（proposed），硬件数值一律未验证，不得作为实现依据
- 适用对象: 本仓库（I:\workspace\02-wifi-camera）的量产级 WiFi 相机固件开发
- 依据: 全局规则 `~/.config/opencode/AGENTS.md`、`~/.config/opencode/agents/*.md` 中已定义的 agent 角色与思考档位；本仓库当前为空目录，无既有文档约定，本文档同时约定目录与模板骨架
- 写法约定: 事实（FACT，带来源）/ 假设（A-nn）/ 提议目标（P-nn）/ 未知与阻塞（UNK-nn、Q-nn、B-nn）四类标签贯穿全文与后续工件

---

## 0. 机制总览

两层拆解构成执行矩阵：

- 横向（阶段）: S1 需求 → S2 设计 → S3 代码开发 → S4 单元测试 → S5 系统集成 → S6 版本发布。
- 纵向（模块）: CAM（相机）、AUD（音频）、IMU、LED、WIF（WiFi）、USB、BAT（电池充放电）。
- 每个模块独立走完 S1–S6；同一阶段内模块可并行，遇到共享资源（电源轨、时钟、pinmux、DTS、初始化顺序）时按第 2.5 节串行化并指定单一 writer。
- 每个阶段有固定入口条件、产出物、出口证据、owner、验证方与阶段门（M1–M6，人工签批）。
- 每个阶段交界的唯一载体是仓库工件（第 8 节路径），不是会话上下文。

阶段门命名: M1 需求冻结、M2 设计批准、M3 代码完成、M4 单元测试通过、M5 系统集成通过、M6 发布批准。M 门是人工确认门；全局 skill 中的 G0（输入就绪）并入 S1 入口，G1–G3 对应 M1–M3，bring-up 联调循环在 S3/S5 内作为子循环执行，不单独设门。

---

## 1. 总体架构：agent 分层、角色清单与交接关系

### 1.1 分层

1. 路由层: `embedded-lead`。只做意图识别、拆解、委派、汇总增量、组织人工门。不写代码、不写工件、不自己做文件探索（探索交 `sdk-explorer`）。
2. 设计层: `embedded-architect`。把需求转成可执行设计与 Handoff Plan；按模块分章、按共享资源编串行顺序。
3. 只读研究层（可多实例并行）: `sdk-explorer`、`datasheet-researcher`、`schematic-analyst`。只产事实与缺口，不改代码。
4. 实现层（writer）: `driver-engineer`（#high，主力）、`build-engineer`（#low，单文件/低风险）、`test-engineer`（#low，测试资产）。
5. 只读审查/分析层（升级用）: `hw-reviewer`（#max，高风险设计与代码）、`bringup-engineer`（#max，日志与根因）、`solution-consultant`（#low，方案取舍）。
6. 人工层: 硬件操作者与阶段门签批人。烧录、上下电、探针/示波器、电流表、温箱、射频测试只能由人执行。

### 1.2 角色清单

| 角色 (agent ID) | 思考档位 | 读/写权限与允许写入范围 | 核心职责 | 可委派对象 |
|---|---|---|---|---|
| `embedded-lead` | flash，思考关闭 | 只读；不写任何源码或工件；唯一持有 subagent 委派权限 | 拆解、路由、委派、汇总可执行增量、组织阶段门与人工动作 | 下列 10 个子 agent 全部 |
| `embedded-architect` | #high | 读写：`docs/requirements/`、`docs/design/`、`docs/test/testplan.md`、`docs/design/handoff.md` | 需求评估与拆解（S1）、方案设计（S2）、测试计划（S4/S5 输入）、矩阵编排 | 无（需要额外 agent 时在回报里向 lead 提出） |
| `driver-engineer` | #high | 写：固件源码（按模块目录）、DTS/配置（共享文件仅经第 2.5 节 CR 通道）、构建脚本、发布记录 | 驱动/固件实现（S3）、集成修复（S5）、发布构建（S6） | 无 |
| `build-engineer` | #low | 写：单文件/低风险小改、Kconfig/脚本/配置、文档生成 | 低风险改动（S3 可承接 LED 等单文件模块）、code-review 预筛、构建执行与记录 | 仅 `bringup-engineer`、`hw-reviewer`（其中 review 场景） |
| `test-engineer` | #low | 写：`tests/`、测试脚本、`docs/test/` 矩阵与 `docs/evidence/` 索引 | 单测/系统测试脚本与用例、回归矩阵维护、证据归档（S4/S5） | 无 |
| `bringup-engineer` | #max | 只读（无 edit 权限，shell 仅白名单只读命令） | 串口/adb/内核日志、寄存器与总线 trace 根因分析；只报告不修改 | 无 |
| `hw-reviewer` | #max | 只读 | 高风险设计/代码独立审查与安全审查（boot/clock/power/reset、ISR/并发、DMA/cache、DTS/pinmux、flash/OTA）；只报告不修改 | 无 |
| `sdk-explorer` | flash，思考关闭 | 只读；仅可写 `.opencode/codemap.md` | SDK/代码库定位与结构梳理，可多实例并行 | 无 |
| `datasheet-researcher` | flash，思考关闭 | 只读 | 数据手册、errata、SDK 文档、标准的检索与引用 | 无 |
| `schematic-analyst` | flash，思考关闭 | 只读（视觉输入分析）；仅可跑视觉预处理脚本 | 原理图/波形/截图/板卡照片解读，不臆测图中不存在的内容 | 无 |
| `solution-consultant` | #low | 只读 | 开放技术选型与权衡建议 | 无 |
| `embedded-solo` | #high | 单会话内联 | 不采用：与多 agent 矩阵和写入隔离冲突 | 无 |

补充约束（来自现有配置）：

- 除 lead 外，子 agent 无 subagent 权限（`build-engineer` 仅可派生 `bringup-engineer` 与 `hw-reviewer`）。其他子 agent 需要额外协作者时，在回报的“需要 lead 动作”里写 `requested_subagents: [...]`，由 lead 以新委派单派生。
- 配置事实: `schematic-analyst` 与 `solution-consultant` 的配置未显式声明 `edit: deny`，只读依赖角色约定与委派单的禁止写入范围强制；若需硬约束，建议在配置层为其补 `edit: deny`（并入 Q-35 决策）。其余只读 agent（`bringup-engineer`、`hw-reviewer`、`sdk-explorer`、`datasheet-researcher`）已有显式 `edit: deny`。
- 升级只能换 agent，不能同 agent 切档位；禁止在委派时指定 model。
- 派发后台并行；一次委派只给一个主题、一个文件或一小组紧耦合文件；lead 不整段转发子 agent 报告，只提取可执行增量（第 3.2 节）。

### 1.3 交接关系

```
                   用户 / 人工硬件操作者（阶段门签批、板测执行、日志与测量回传）
                                      │
                                      ▼
                             embedded-lead（路由/拆解/汇总，不写代码）
        ┌───────────────┬─────────────┼───────────────┬────────────────┐
        ▼               ▼             ▼               ▼                ▼
 embedded-architect  只读研究组    driver-engineer   test-engineer   hw-reviewer / bringup-engineer
   (S1 req, S2 design) sdk-explorer  build-engineer    (S4/S5 测试)      (审查/根因，只读)
        │               datasheet-      │                │                    │
        │               researcher      │                │                    │
        │               schematic-      │                │                    │
        │               analyst         │                │                    │
        ▼                               ▼                ▼                    ▼
 requirements/req.md ──► design/design.md + handoff.md ──► 源码变更 + build 记录 ──► 测试证据 ──► release/manifest.md
                         design/shared-resources.md
```

交接载体与顺序（每步只在仓库工件上交接）：

1. `docs/requirements/intake.md` + `req.md` + `facts.md`（architect，研究组供事实）→ M1。
2. `docs/design/design.md`（按模块分章）+ `shared-resources.md` + `decisions.md` + `handoff.md`（architect，高风险经 hw-reviewer）→ M2。
3. `handoff.md` 工作包 → 委派单 → 代码 + 构建记录（driver-engineer / build-engineer）→ M3。
4. `docs/test/cases/<模块>.md` + `docs/evidence/unit/...`（test-engineer，driver-engineer 复核）→ M4。
5. `docs/test/matrix.md` + `docs/evidence/system/...` + 缺陷单（architect 计划、driver-engineer 修、test-engineer 脚本与证据、人工实测）→ M5。
6. `docs/release/<version>/manifest.md` + `notes.md`（driver-engineer 生成，test-engineer 审计，hw-reviewer 审安全/电源项，人工签批）→ M6 → 才允许打 tag/发布。

---

## 2. 阶段 × 模块 矩阵

### 2.1 横向阶段定义

| 阶段 | 目标 | 主 owner | 参与 | 验证方 | 阶段门 |
|---|---|---|---|---|---|
| S1 需求 | 每模块需求可量化、可追踪、事实与未知分离 | embedded-architect (#high) | sdk-explorer / datasheet-researcher / schematic-analyst（flash，只读） | lead 做覆盖性检查；人工 | M1 需求冻结 |
| S2 设计 | 每模块可实施设计 + 共享资源串行顺序 + Handoff | embedded-architect (#high) | hw-reviewer (#max，高风险触发时) | hw-reviewer；人工 | M2 设计批准 |
| S3 代码开发 | 按设计实现，可重复构建 | driver-engineer (#high)；单文件低风险 build-engineer (#low) | — | build-engineer（构建与预筛）；hw-reviewer（高风险触发时） | M3 代码完成 |
| S4 单元测试 | 主机端单测 + 板级检查清单，证据落盘 | test-engineer (#low) | driver-engineer（复核与修复） | driver-engineer 复核；板级项由人工执行 | M4 单测通过 |
| S5 系统集成 | 真机集成、回归、稳定性、功耗、故障恢复 | embedded-architect（集成计划）+ driver-engineer（修复） | test-engineer（脚本/证据）；bringup-engineer（失败分析） | hw-reviewer（集成风险）；人工执行实测并确认 | M5 集成通过 |
| S6 版本发布 | 可复现构建、回滚演练、证据审计、版本清单 | driver-engineer (#high) | test-engineer（证据审计）、hw-reviewer（安全/电源） | test-engineer 审计；人工签批 | M6 发布批准 |

### 2.2 纵向模块定义与高风险触发

| 模块 ID | 范围 | 主要硬件依赖（均需在 facts.md 登记来源） | S2/S3 高风险触发（强制 hw-reviewer） |
|---|---|---|---|
| CAM | sensor 上电/时钟、I2C 配置、MIPI/ISP/编码链路 | sensor 型号与 datasheet、电源轨、时钟源、MIPI 通道、SoC ISP/VENC | clock/power/reset、DTS/pinmux、DMA/cache、时序 |
| AUD | codec/I2S、录放、增益 | codec 型号、I2S 引脚、麦克风/扬声器通路、DMA | DMA/cache、并发（录放与相机并行）、时钟 |
| IMU | I2C/SPI、采样与中断、事件数据 | IMU 型号、总线选择、中断引脚、供电 | ISR/并发、DTS/pinmux |
| LED | GPIO/PWM、状态机语义 | LED 与驱动电路、GPIO/PWM 通道、PWM 控制器归属 | DTS/pinmux（若与其它模块共用控制器） |
| WIF | 配网、连接管理、重连、吞吐/省电 | WiFi 芯片/模组、主机接口、天线与射频、供电轨 | 并发、power/reset、凭据与安全、flash/OTA（若涉及配网参数存储） |
| USB | 枚举、UVC/MSC、供电切换 | USB 控制器角色与能力、连接器、VBUS/充电检测电路 | boot/power 链、DTS/pinmux、供电切换时序 |
| BAT | 充电 IC、电量计、温控、低电保护 | 充电 IC、电量计、热敏电路、电池规格 | power/reset、boot 链（低电关机）、安全阈值 |

### 2.3 逐阶段矩阵（每格: 入口 / 产出 / 出口证据 / owner / 验证方）

#### S1 需求

| 模块 | 入口条件 | 产出物 | 出口证据 | owner | 验证方 |
|---|---|---|---|---|---|
| CAM | sensor 型号与接口、SoC ISP/VENC 能力已提供或登记为 UNK | `req.md#CAM`: 分辨率/帧率/码率/首帧时延等 FR、NFR（标 proposed）、A/Q/B/R | 每条需求有 REQ 编号、来源或 UNK-CAM-*；unknown 均有验证方法；M1 冻结 | embedded-architect | lead 覆盖检查 + 人工 |
| AUD | codec 型号、麦克风/扬声器通路、采样与增益需求已知或登记缺口 | `req.md#AUD`: 录音/播放/采样率/增益范围/时延与同步需求 | 每条需求可测或标 proposed；增益与时延阈值有来源或 UNK-AUD-*；M1 | embedded-architect | lead + 人工 |
| IMU | IMU 型号、总线、中断引脚、事件类型需求 | `req.md#IMU`: 采样率、事件类型与数据格式、时间戳精度、功耗约束 | 事件语义表无空项；采样率/精度标 proposed 或 UNK-IMU-*；M1 | embedded-architect | lead + 人工 |
| LED | LED 数量与驱动方式、产品状态语义初稿 | `req.md#LED`: 系统状态 → LED 行为语义表（状态机输入输出） | 每个系统状态都有明确 LED 行为或显式 N/A；M1 | embedded-architect | lead + 人工 |
| WIF | WiFi 芯片/模组、主机接口、配网方式候选、认证要求 | `req.md#WIF`: 配网/连接/重连指标、吞吐、功耗、凭据存储与安全要求 | 指标标 proposed 且写明测量场景；凭据存储要求确认；M1 | embedded-architect | lead + 人工 |
| USB | USB 角色（device/OTG 待确认）、连接器、UVC/MSC 功能组合、供电/充电路径 | `req.md#USB`: 枚举时间、UVC 格式/分辨率、MSC 可见存储、供电切换语义 | 功能组合与角色有明确结论或以 Q-* 列出待裁决；M1 | embedded-architect | lead + 人工 |
| BAT | 充电 IC、电量计、热敏电路、电池规格、温控与低电策略 | `req.md#BAT`: 充电策略、电量上报精度、温度门限、低电分级动作 | 每个门限标注来源（电池/IC 规格）或 UNK-BAT-*；M1 | embedded-architect | lead + 人工 |

#### S2 设计

| 模块 | 入口条件 | 产出物 | 出口证据 | owner | 验证方 |
|---|---|---|---|---|---|
| CAM | req#CAM 已 M1 冻结；sensor datasheet 与原理图 CAM 区已入 `facts.md` | `design.md#CAM`: 上电/时钟/复位时序状态机、I2C 配置序列来源、MIPI→ISP→编码数据流、缓冲与并发 | 时序每个数值有 datasheet 页/章节或 UNK-CAM-*；hw-reviewer 无未关闭 critical/major；M2 | embedded-architect | hw-reviewer (#max) + 人工 |
| AUD | req#AUD 冻结；codec datasheet、I2S 引脚入 facts | `design.md#AUD`: I2S 拓扑、DMA 缓冲与录放同步、增益控制接口、状态机 | 缓冲与 DMA 所有权/锁策略明确；hw-reviewer 通过；M2 | embedded-architect | hw-reviewer + 人工 |
| IMU | req#IMU 冻结；IMU datasheet、中断脚入 facts | `design.md#IMU`: 总线访问模型、中断上半部/下半部路径、事件队列与时间戳、唤醒源 | ISR 与线程上下文、锁与队列溢出策略明确；hw-reviewer 通过；M2 | embedded-architect | hw-reviewer + 人工 |
| LED | req#LED 状态表冻结；LED 电路入 facts | `design.md#LED`: 状态机映射、PWM 控制归属、接收各模块状态事件的输入接口 | 状态机转换表覆盖 req 全部状态与优先级；LED 硬件只由本模块写；M2 | embedded-architect | hw-reviewer（共用控制器时）+ 人工 |
| WIF | req#WIF 冻结；WiFi 模组/驱动接口入 facts | `design.md#WIF`: 配网→连接→重连状态机与退避、省电模式切换、凭据存储、与 CAM 码流共存 | 状态机含超时/失败出口；凭据不落明文；hw-reviewer 通过；M2 | embedded-architect | hw-reviewer + 人工 |
| USB | req#USB 冻结；USB 能力与供电切换电路入 facts | `design.md#USB`: 复合描述符/配置与端点预算、UVC/MSC 并发约束、插拔与供电切换状态机、与 BAT 的边界 | 端点/带宽预算有依据；供电切换与 BAT 边界唯一 owner；hw-reviewer 通过；M2 | embedded-architect | hw-reviewer + 人工 |
| BAT | req#BAT 冻结；充电 IC/电量计/热敏/电池规格入 facts | `design.md#BAT`: 充电状态机、电量计接口、温控降级与保护阈值表、低电关机顺序、与 USB/CAM/WIF 功耗联动 | 阈值逐项有来源或 UNK-BAT-*；低电关机顺序列出模块停止次序；hw-reviewer 通过；M2 | embedded-architect | hw-reviewer + 人工 |

#### S3 代码开发

| 模块 | 入口条件 | 产出物 | 出口证据 | owner | 验证方 |
|---|---|---|---|---|---|
| CAM | design#CAM M2 批准；handoff 工作包已拆；写入范围已声明 | sensor 驱动、初始化序列、链路配置；DTS/pinmux 变更以 CR 提交 | 干净构建日志；代码常量逐个可追溯到 design/datasheet，无来源即不通过；hw-reviewer 通过（高风险） | driver-engineer | build-engineer（构建/预筛）+ hw-reviewer |
| AUD | design#AUD 批准；handoff 工作包已拆 | codec 驱动、I2S/DMA 配置、录音/播放与增益接口 | 干净构建；DMA 缓冲/锁与设计一致；hw-reviewer 通过 | driver-engineer | build-engineer + hw-reviewer |
| IMU | design#IMU 批准；handoff 工作包已拆 | 总线驱动、中断注册与处理、事件队列与上报接口 | 干净构建；ISR 路径与设计一致；hw-reviewer 通过 | driver-engineer | build-engineer + hw-reviewer |
| LED | design#LED 批准；handoff 工作包已拆 | LED 驱动 + 纯逻辑状态机（可主机端隔离测试） | 干净构建；状态机与输入接口可脱离硬件运行；复核通过 | build-engineer (#low，单文件级) 或 driver-engineer（由委派单二选一） | driver-engineer（复核，owner 为 build-engineer 时）；build-engineer 预筛（owner 为 driver-engineer 时） |
| WIF | design#WIF 批准；handoff 工作包已拆 | 配网、连接管理、重连退避、省电、凭据存储模块 | 干净构建；状态机与设计一致；凭据存储路径经审查；hw-reviewer 通过 | driver-engineer | build-engineer + hw-reviewer |
| USB | design#USB 批准；handoff 工作包已拆 | 复合描述符、UVC/MSC 功能、插拔与供电切换状态机 | 干净构建；描述符与设计一致；端点预算核对；hw-reviewer 通过 | driver-engineer | build-engineer + hw-reviewer |
| BAT | design#BAT 批准；handoff 工作包已拆 | 充电状态机、电量计驱动、温控与低电保护、关机顺序 | 干净构建；保护阈值无硬编码未验证值（引用配置或 UNK）；hw-reviewer 通过 | driver-engineer | build-engineer + hw-reviewer |

#### S4 单元测试

| 模块 | 入口条件 | 产出物 | 出口证据 | owner | 验证方 |
|---|---|---|---|---|---|
| CAM | S3 代码构建通过；design 中测试钩子已定义 | 主机端单测（初始化序列生成、状态机、错误注入）+ 板级检查清单 | 单测日志含 pass/fail 计数；板级项标 NOT_RUN 并附人工步骤；driver-engineer 复核覆盖 | test-engineer | driver-engineer 复核；板级项人工 |
| AUD | S3 代码构建通过；design 中测试钩子已定义 | 增益映射、环形缓冲、录放状态机单测 + 板上回环检查清单 | 单测 pass 日志；板上回环项 NOT_RUN 待人工；复核通过 | test-engineer | driver-engineer + 人工 |
| IMU | S3 代码构建通过；design 中测试钩子已定义 | 事件解析、队列溢出、时间戳、中断模拟单测 + 板上触发清单 | 单测 pass 日志；边界与溢出用例齐全；板上项待人工 | test-engineer | driver-engineer + 人工 |
| LED | S3 代码构建通过；design 中测试钩子已定义 | 状态机全覆盖单测（每个输入→输出→优先级） | 状态表转换覆盖报告 100%；单测 pass 日志 | test-engineer | driver-engineer |
| WIF | S3 代码构建通过；design 中测试钩子已定义 | 配网、重连退避、省电切换、凭据存储单测（mock 驱动） | 单测 pass 日志 + 状态机分支覆盖报告；真实无线行为标记留待 S5 | test-engineer | driver-engineer |
| USB | S3 代码构建通过；design 中测试钩子已定义 | 描述符结构与端点预算校验、UVC/MSC 状态机单测 | 单测 pass 日志；主机枚举与取流项标记留待 S5 | test-engineer | driver-engineer |
| BAT | S3 代码构建通过；design 中测试钩子已定义 | 充电状态机、电量换算、温控、低电动作单测（mock charger/gauge） | 单测 pass 日志 + 阈值边界用例（含越界触发保护）全过；实测项留待 S5 | test-engineer | driver-engineer |

#### S5 系统集成

| 模块 | 入口条件 | 产出物 | 出口证据 | owner | 验证方 |
|---|---|---|---|---|---|
| CAM | 全模块 M4 通过或有签署 waiver；真机与测试环境就绪；共享初始化顺序定稿 | ST-CAM-* 用例（与 WIF 推流并发、长时录像、热/功耗）+ 实测记录 | 人工执行的真机日志/测量数据归档；矩阵状态为 PASS/FAIL/BLOCKED/NOT_RUN 之一；FAIL 开缺陷单 | embedded-architect（计划）+ driver-engineer（修复） | hw-reviewer（风险）+ 人工确认 |
| AUD | 全模块 M4 通过或有签署 waiver；真机与测试环境就绪；共享初始化顺序定稿 | ST-AUD-* 用例（录放并发、与相机同步、增益边界、噪声） | 实测记录归档；与相机同步偏差有实测值；矩阵更新 | embedded-architect + driver-engineer | hw-reviewer + 人工 |
| IMU | 全模块 M4 通过或有签署 waiver；真机与测试环境就绪；共享初始化顺序定稿 | ST-IMU-* 用例（事件触发、与相机时间戳对齐、低功耗唤醒） | 实测记录归档；事件丢失率/时延实测；矩阵更新 | embedded-architect + driver-engineer | hw-reviewer + 人工 |
| LED | 全模块 M4 通过或有签署 waiver；真机与测试环境就绪；共享初始化顺序定稿 | ST-LED-* 用例（遍历全部系统状态与转换） | 每个状态实测行为与 req 状态表逐项对照记录；矩阵更新 | embedded-architect + driver-engineer | 人工确认 + test-engineer 证据审计 |
| WIF | 全模块 M4 通过或有签署 waiver；真机与测试环境就绪；共享初始化顺序定稿 | ST-WIF-* 用例（配网、掉线重连、吞吐、省电、长稳、与相机共存） | 吞吐/重连时间/功耗实测数据 + 长稳 soak 日志；矩阵更新 | embedded-architect + driver-engineer | hw-reviewer + 人工 |
| USB | 全模块 M4 通过或有签署 waiver；真机与测试环境就绪；共享初始化顺序定稿 | ST-USB-* 用例（多主机 OS 枚举矩阵、UVC 取流、MSC 读写、插拔与充电切换） | 各主机枚举与功能结果记录；供电切换实测；矩阵更新 | embedded-architect + driver-engineer | hw-reviewer + 人工 |
| BAT | 全模块 M4 通过或有签署 waiver；真机与测试环境就绪；共享初始化顺序定稿 | ST-BAT-* 用例（充放电循环、边充边录、温控降级、低电保护与关机顺序） | 充放电/温控/低电实测数据；保护动作与关机顺序核对；矩阵更新 | embedded-architect + driver-engineer | hw-reviewer + 人工 |

#### S6 版本发布

| 模块 | 入口条件 | 产出物 | 出口证据 | owner | 验证方 |
|---|---|---|---|---|---|
| CAM | S5 通过；无未关闭 critical/major 或有书面风险接受；版本范围已定 | manifest 中 CAM 条目：sensor 初始化表版本、ISP/编码参数集版本、driver 版本、产物 hash | manifest 条目 + 对应 ST-CAM-* PASS 或已知问题条目；回滚演练后 CAM 链路复测 PASS | driver-engineer | test-engineer 审计 + 人工 M6 |
| AUD | S5 通过；无未关闭 critical/major 或有书面风险接受；版本范围已定 | manifest 中 AUD 条目：codec 配置、增益默认值、driver 版本 | manifest 条目 + 回滚后录音/放音抽测 PASS | driver-engineer | test-engineer + 人工 |
| IMU | S5 通过；无未关闭 critical/major 或有书面风险接受；版本范围已定 | manifest 中 IMU 条目：固件/配置版本 | manifest 条目 + 事件抽测 PASS | driver-engineer | test-engineer + 人工 |
| LED | S5 通过；无未关闭 critical/major 或有书面风险接受；版本范围已定 | manifest 中 LED 条目：状态表版本 | manifest 条目 + 关键状态抽测 PASS | driver-engineer | test-engineer + 人工 |
| WIF | S5 通过；无未关闭 critical/major 或有书面风险接受；版本范围已定 | manifest 中 WIF 条目：WiFi 固件、驱动、配网配置版本 | manifest 条目 + 出厂配网清理检查（无残留凭据/默认口令）PASS | driver-engineer | test-engineer + hw-reviewer + 人工 |
| USB | S5 通过；无未关闭 critical/major 或有书面风险接受；版本范围已定 | manifest 中 USB 条目：描述符、VID/PID 与序列号规则、功能组合 | manifest 条目 + 出厂 USB 功能与 MSC 介质无测试残留检查 PASS | driver-engineer | test-engineer + hw-reviewer + 人工 |
| BAT | S5 通过；无未关闭 critical/major 或有书面风险接受；版本范围已定 | manifest 中 BAT 条目：保护阈值、电量计配置 | manifest 条目 + 出厂电量/运输模式状态检查 PASS | driver-engineer | test-engineer + hw-reviewer + 人工 |

### 2.4 阶段门 DoD（definition of done）

S1 / M1 需求冻结:
- 每个模块有 FR/NFR 编号，目标值标 confirmed 或 proposed，事实与 UNK 分离。
- 每条需求至少有一条验证路径（测试用例或检查项），登记到 `trace.md`。
- 所有未知项有 Q-* 或 UNK-* 编号、默认假设与责任人；人工确认范围、优先级、验收标准。

S2 / M2 设计批准:
- 每模块设计章节覆盖: 架构与数据/控制流、硬件接口、时序与预算、并发与缓冲、错误恢复、构建/烧录/配置、可观测与可测、安全与量产限制。
- `shared-resources.md` 完成：每个共享资源（电源轨、时钟、pinmux、DTS 节点、初始化步骤）有唯一 writer、串行顺序、依据。共享资源顺序以 sensor/模组 datasheet 与原理图为依据，无依据即 UNK。
- 每个未验证数值有 UNK 编号与验证方法；高风险触发项经 hw-reviewer 审查、无未关闭 critical/major。
- `handoff.md` 每个工作包写明写入范围、验证方、出口证据；人工批准 M2。

S3 / M3 代码完成:
- 干净环境可重复构建成功（build.log + 产物 hash 入 `evidence/build/`）。
- 代码中硬件常量均有来源标注（datasheet 页/SDK 路径/design 章节）或引用配置项；无来源即不通过。
- 变更文件与委派单写入范围一致，无越界写入；高风险变更 hw-reviewer 通过。

S4 / M4 单元测试通过:
- 每模块主机端单测覆盖设计中的状态机、边界与错误注入，日志含 pass/fail 计数。
- 板级项明确标 NOT_RUN 并附人工步骤，不冒充通过；失败用例有缺陷单或修复记录。

S5 / M5 系统集成通过:
- `matrix.md` 所有用例状态属于 {PASS, FAIL, BLOCKED, NOT_RUN, N/A}，未测不等于通过。
- 无未关闭 critical/major，或有人签署风险接受；soak/稳定性/性能/功耗/热实测数据归档。
- 故障注入与恢复（掉线、断电重启、低电、过温、存储异常）均有结果记录；人工确认 M5。

S6 / M6 发布批准（见第 7.2 节发布门禁）。

### 2.5 跨模块共享资源与串行顺序

共享资源登记表位于 `docs/design/shared-resources.md`，字段: 资源 ID、资源（电源轨/时钟/pinmux/DTS 节点/初始化步骤）、关联模块、唯一 writer、顺序、依据来源、状态。硬性规则:

1. 单一 writer: 共享资源文件（DTS、pinmux、时钟/电源初始化、板级配置、顶层构建文件）任一时刻只有一个 writer 会话；模块 owner 一律通过 CR 提交变更，不得直接编辑。
2. 初始化顺序: 电源轨/时钟建立 → CAM 上电与时钟 → I2C 配置 → MIPI/ISP 链路 → 编码；各步延时与顺序依据 sensor datasheet 的 power-up sequence（在 `facts.md` 登记来源，未登记为 UNK）。模块驱动不得越序操作其他模块的电源轨或 pinmux。
3. 运行时权威源（唯一决策方）:
   - 外部供电/USB 插入检测: USB 负责检测并上报；充放电决策归 BAT。
   - 低电保护动作: BAT 决策统一广播，CAM/AUD/WIF/LED 订阅执行，不得各自设阈值。
   - 温度: BAT 汇总热敏；降级动作（如降码率、关 WiFi）的联动接口在 S2 与 CAM/WIF 设计章节定稿。
   - LED: 只读各模块状态事件，LED 硬件唯一写者。
   - 功耗/吞吐预算: CAM 与 WIF 共存预算在 S2 定稿，S5 实测验证。
4. 提议的集成波次（M2 定稿）: 波次 1 BAT+LED+USB（电源与基础状态）→ 波次 2 IMU+AUD → 波次 3 CAM → 波次 4 WIF 与 CAM 推流共存 → 波次 5 全系统 soak 与故障注入。波次内模块可并行。
5. CR 批次窗口: lead 收集 CR，架构师审核依据后交共享 writer 串行合入；每批合入后记录新基线 commit hash 到 `docs/workflow/status.md`，在途模块基于新基线重建并复验。

---

## 3. 委托契约模板

### 3.1 委派单（lead 发给子 agent 的必需字段）

```
### 委派单 TASK-<阶段>-<模块>-<序号>
- 目标: <一句话可验收结果>
- 上游输入工件: <路径 + 章节/编号，如 docs/design/design.md#CAM、REQ-CAM-03>
- 范围边界: 只做 <...>；不做 <...>
- 允许写入范围: <显式路径/glob 列表>
- 禁止写入: <显式列表；未列出的一律视为禁止>
- 出口证据: <可验证形式：命令+日志路径 / pass 计数 / 文件清单 / 构建产物 hash>
- 验证责任方: <agent 或 human；必须与 owner 不是同一会话>
- 人工硬件门: <无 / 需要人做什么：烧录/上电/测量/回传日志格式>
- 未决项处理: 引用 UNK-/Q-/B- 编号；不得自行填数值，卡住即标 blocked
- 失败时上报: 分类 transient|recoverable|fatal|empty + 已尝试策略 + 需要什么
- 预算: 重试上限 3 次（每次换策略）；步骤上限按 agent 默认
```

### 3.2 子 agent 回报增量（不整段转发）

子 agent 只返回以下结构；lead 转发给下游时只摘取“产出/证据/未决/需要动作”四行：

```
### 回报 TASK-<阶段>-<模块>-<序号>
- 状态: done | partial | blocked | failed
- 产出: <文件路径> — <一句话说明>
- 证据: <命令/日志路径> — <通过/失败计数或关键结论>
- 未决/新增: <新增或变更的 UNK-/Q-/B- 条目，一行一条>
- 需要 lead 动作: <无 | requested_subagents: [...] | 人工门: ... | 升级: 目标 agent + 理由>
```

### 3.3 示例（CAM S3）

```
### 委派单 TASK-S3-CAM-01
- 目标: 按 docs/design/design.md#CAM 实现 sensor 初始化序列模块并通过构建
- 上游输入工件: docs/design/design.md#CAM、docs/design/handoff.md#WP-CAM-01、docs/requirements/facts.md#CAM
- 范围边界: 只做 sensor 驱动与初始化序列；不做 ISP 调优、不做 DTS 直接编辑
- 允许写入范围: src/camera/**、tests/ 只读
- 禁止写入: dts/**（走 CR-S3-CAM-01）、src/<其它模块>/**、docs/**
- 出口证据: build/build.log 退出码 0；新增常量均带来源注释（design 章节或 datasheet 页）；变更文件清单
- 验证责任方: build-engineer（构建 + code-review 预筛）、hw-reviewer（高风险触发）
- 人工硬件门: 无（真机验证留 S5）
- 未决项处理: 遇到未登记时序/寄存器即新增 UNK-CAM-* 并标 blocked，不得填猜测值
- 失败时上报: 分类 + 已尝试策略 + 阻塞点
- 预算: 重试上限 3
```

---

## 4. 失败处理与兜底

### 4.1 失败分类与动作

| 分类 | 典型表现 | 判定 | 动作 | 重试 |
|---|---|---|---|---|
| transient | 网络、超时、限流、锁竞争、构建机临时故障 | 环境因素，任务本身未被否定 | 换策略重试：退避、拆分命令、转后台、缩小范围 | ≤3 次（含首次） |
| recoverable | 参数/路径错、假设过期、范围过大 | 输入或方法可修正 | 必须先换做法再重试：重定范围、换切入角度、换 agent、重新拆解 | ≤3 次（含首次） |
| fatal | 权限不足、缺依赖、需求矛盾、缺关键硬件事实 | 无法靠重试解决 | 不重试；标记 blocked，写 B-* 与解锁路径，继续其它独立单元 | 0 |
| empty | 无文本且无工作区变更 | 基础设施故障 | 缩小任务重试一次；仍空则停止并报告子 agent 基础设施故障 | 1 次 |

规则:
- 同一操作重试上限 3 次，第 4 次失败停止该操作；每次重试必须换策略，禁止原样重放。
- 失败记录写入 `docs/workflow/failures.md`: 任务 ID、分类、尝试次数与每次策略、最终状态、解锁路径。
- 部分失败不阻塞其他单元: 完成单元照常交付，失败单元保持 blocked 并附解锁待办；汇总按 succeeded / failed / skipped 计数，不把部分结果当完成。
- 不得靠编造硬件数值、跳过门禁或把 NOT_RUN 记成 PASS 来“解除”阻塞。

### 4.2 兜底升级链

1. 分析失败（bringup-engineer #max 未找到根因）→ hw-reviewer #max 独立复核 → 新开 driver-engineer #high 探索性调试（附前两份报告的可执行增量，不整段粘贴）。
2. 实现失败（driver-engineer 重试耗尽）→ embedded-architect 重新设计/拆小 → driver-engineer 按新 handoff 重实现。
3. 审查未通过（hw-reviewer critical/major）→ driver-engineer 增量修复 → 新开 hw-reviewer 复审（最多 2 轮）→ 仍不通过则记录剩余风险，交人工裁决。
4. 低档位 agent 不确定或失败 → 先按分类重试，再升级到对应 #high/#max 的不同 agent（禁止同 agent 切档位）。
5. 需求/硬件事项缺失（fatal）→ 不在 agent 内循环，直接进人工待确认清单（第 9 节），并在 `open-questions.md` 登记。

---

## 5. 证据与硬件纪律

### 5.1 禁止项

- 禁止编造或猜测: 寄存器地址/位定义/取值、GPIO 编号、时钟频率、时序与延时数值、电气阈值、datasheet 结论、SDK 行为、板测/实测结果。
- 禁止声称“板测通过”“已验证”而无人工回传的日志/截图/测量文件路径。
- 禁止在代码中写无来源的硬件魔数；禁止用估计值补齐设计中的时序表。
- 禁止把 NOT_RUN、BLOCKED 记为 PASS；禁止省略未知项。

### 5.2 四类标签与登记

| 标签 | 含义 | 必需字段 | 存放 |
|---|---|---|---|
| FACT-<域>-nn | 已验证事实（读出/测量/文档明确写明） | 结论、来源（文件:行/章节/页码）、验证方式 | `docs/requirements/facts.md` |
| A-nn | 假设 | 假设内容、验证方法、若证伪的影响 | `req.md` / `design.md` |
| P-nn | 提议目标（不是承诺） | 数值/目标、依据、测量场景 | `req.md` |
| UNK-<域>-nn / Q-nn / B-nn | 未知占位 / 待人工确认问题 / 阻塞项 | 描述、影响阶段与模块、验证方法、责任人、关闭条件 | `docs/design/unknowns.md`、`docs/workflow/open-questions.md` |

UNK 占位格式（不可用具体数值替代）:

```
UNK-<域>-<nn> <一句话>
- 现状: 未验证 placeholder
- 影响: 阻塞 <阶段/模块/需求编号>
- 验证方法: <datasheet 页 / 原理图页 / SDK 源码 path:line / 示波器或电流表测量>
- 责任人: <人/角色>
- 关闭条件: <可归档的证据形式>
```

### 5.3 硬件操作由人执行

- 烧录、上下电、按键、探针、示波器/逻辑分析仪、电流/功耗表、温箱、射频与吞吐环境测试只由人工执行。
- agent 只给出可证伪假设（不超过 3–5 条）、最小验证步骤、预期现象与需要回传的原始材料（串口/adb 日志、寄存器 dump、波形截图、测量记录），等待人工回传结果后再判断。
- 一次人工往返只验证一个假设组；回传材料归档到 `docs/evidence/bringup/<date>-<id>/` 并在 `bringup.md` 记录结论与下一步。

### 5.4 单一事实源

- 硬件事实、假设、阻塞项只存放在仓库工件中（`facts.md`、`unknowns.md`、`open-questions.md`、`req.md`），后续每个委派单只引用 ID 与路径，不依赖会话记忆。
- 已验证事实在后续每次委派（含审查）中原样传递对应条目，避免重复查证。
- 会话内发现的新事实，由 writer 落盘后才算生效。

---

## 6. 并行与写入隔离规则

### 6.1 文件所有权（提议约定，S1 入口 G0 根据实际仓库结构确认）

| 路径 | 唯一 owner（可写） | 其它角色 |
|---|---|---|
| `docs/requirements/**`、`docs/design/**`、`docs/test/testplan.md` | embedded-architect | 只读引用 |
| `docs/workflow/**` | embedded-lead（记录与汇总） | 只读 |
| `docs/test/cases/**`、`docs/test/matrix.md`、`tests/**`、`docs/evidence/**` 索引 | test-engineer | 只读引用 |
| `src/camera/**`、`src/audio/**`、`src/imu/**`、`src/wifi/**`、`src/usb/**`、`src/battery/**` | driver-engineer（每模块独立会话，互不重叠） | 只读 |
| `src/led/**` | build-engineer (#low) 或 driver-engineer 之一，按委派单指定 | 只读 |
| `dts/**`、pinmux、时钟/电源初始化、`defconfig`、顶层构建文件 | 共享资源 writer（单一 driver-engineer 会话，经 CR 队列串行） | 只读，提 CR |
| `.opencode/codemap.md` | sdk-explorer | 只读 |
| `docs/release/**` | driver-engineer 生成，人工签批 | test-engineer 审计只读 |

同一 agent 角色可以并发多个会话，但文件所有权按路径隔离；判定重叠以路径为准，不以 agent 名为准。

### 6.2 并行与串行

- 后台并行: lead 对所有无写入重叠的独立子任务一次性后台派发，记录任务 ID 与写入范围；不在派发前假设结果。
- 重叠写者必须串行: 两个任务写入范围有交集时，lead 先拆分范围或排队串行；共享文件一律走 CR 队列。
- 基线固定: 每个并行任务记录起始基线 hash；基线更新（共享资源批次合入）后，在途任务须基于新基线重建并复验后才能算完成。

### 6.3 冲突处理

- 派发前: lead 比对委派单的允许写入范围，发现重叠即拒绝并行。
- 运行中发现越界写入: 立即停止第二个 writer，丢弃其未完成改动（由 lead 安排人工恢复），待第一个完成后重新派发。
- 合入冲突: 由该文件唯一 owner 处理（可加载 `resolving-merge-conflicts`），只 stage 本会话修改的显式文件；禁止 `git add -A`、`git reset --hard`、`git checkout .`、`git clean -fd`。
- 需求冲突（如两个模块对同一电源轨/温度阈值要求矛盾）: 升 embedded-architect 裁决并记入 `decisions.md`；若涉及产品取舍则进人工确认清单，不由 agent 拍板。

---

## 7. 阶段门槛、DoD 与发布门禁

### 7.1 门槛一览

| 门 | 位置 | 通过判定 / 签批人 | 进入下一阶段的条件 |
|---|---|---|---|
| M1 | S1 末 | 人工（产品/硬件/软件负责人） | 第 2.4 节 S1 DoD 全部满足 |
| M2 | S2 末 | 人工 + hw-reviewer 无未关闭 critical/major | 第 2.4 节 S2 DoD 全部满足 |
| M3 | S3 末 | build-engineer 构建通过 + hw-reviewer（触发时） | 第 2.4 节 S3 DoD 全部满足 |
| M4 | S4 末 | driver-engineer 复核 | 第 2.4 节 S4 DoD 全部满足 |
| M5 | S5 末 | 人工确认实测结果 | 第 2.4 节 S5 DoD 全部满足 |
| M6 | S6 末 | 人工签批 | 第 7.2 节发布门禁全部满足 |

任一阶段门未通过时，该模块停留在当前阶段，不得进入下一阶段；同阶段其它模块可继续。

### 7.2 发布门禁（未测 ≠ 通过）

- 未测不等于通过: 回归矩阵只接受 PASS / FAIL / BLOCKED / NOT_RUN / N/A；NOT_RUN 与 BLOCKED 不得写入 PASS，未覆盖项必须列入偏差并由人工签署接受。
- 可重复干净构建: 记录 SDK 版本与 commit、工具链、配置副本、各模块固件/参数集版本、产物 hash，归档到 `docs/evidence/build/<date>-<rev>/`。
- 真机烧录与回滚演练: 由人工完成，记录执行人、日志路径与结果；回滚后各模块抽测 PASS。
- 无未关闭 critical/major 缺陷；或有人书面接受剩余风险。
- 安全默认: 无默认生产口令、调试接口关闭或有明确接受记录、凭据不在镜像与仓库中、出厂状态无配网残留与测试数据残留。
- 测试总结、已知问题、偏差接受记录、版本清单随发布归档；之后才允许 driver-engineer 通过发布流程打 tag 与发布。

---

## 8. 目录与文档落位、模板骨架

### 8.1 目录约定（当前仅创建本文档，其余目录在对应阶段由 owner 建立）

```
docs/
  multi-agent-firmware-plan.md      # 本文档（机制与约定）
  workflow/
    status.md                       # 阶段/模块状态总览、基线 hash、succeeded/failed/skipped 计数
    delegations.md                  # 委派单与回报增量（按 TASK 编号）
    failures.md                     # 失败分类、重试策略与结果
    open-questions.md               # Q-nn / UNK-nn 待用户与硬件侧确认（第 9 节落地处）
  requirements/
    intake.md                       # 输入清单（路径、存在/缺失/缺口 Q-nn）
    req.md                          # FR/NFR、A/P 条目、按模块分章
    facts.md                        # FACT-* 知识登记（来源 + 验证方式）
  design/
    design.md                       # 总设计，按模块分章（CAM/AUD/IMU/LED/WIF/USB/BAT + 共享初始化）
    shared-resources.md             # 共享资源表、唯一 writer、顺序、依据、CR 队列
    unknowns.md                     # UNK-* 与 B-* 登记
    decisions.md                    # ADR：选择、备选、理由、状态
    trace.md                        # REQ → design → handoff → test → evidence 追踪
    handoff.md                      # 按模块拆分的实施工作包（写范围/验证方/出口证据）
  test/
    testplan.md                     # 测试范围、环境、进入/退出条件
    matrix.md                       # 回归矩阵（行=用例，列=板/版本/日期，格=状态）
    cases/<模块>.md                 # ST-* 用例
  evidence/
    build/<date>-<rev>/             # build.log、配置副本、产物 hash
    unit/<date>-<rev>/              # 单测日志
    system/<date>-<rev>/            # 真机日志、测量、截图、soak 记录
    bringup/<date>-<id>/            # 人工回传的串口/adb 日志、寄存器 dump
  release/
    <version>/manifest.md
    <version>/notes.md
```

### 8.2 模板骨架

需求条目（`req.md` 每模块一章）:

```
## <模块>
### FR-<MOD>-nn <标题>
- 描述:
- 目标值: <数值+单位> | 状态: confirmed | proposed | UNK-<域>-nn
- 来源: <用户需求/规格/数据手册页>
- 验证方法: <ST-xxx 或用例类型>
```

设计章节（`design.md` 每模块一章）:

```
## <模块>
1. 架构与数据/控制流
2. 硬件接口（总线、寄存器访问模型、中断、DMA、GPIO、电源、时钟、复位时序；未知写 UNK-*）
3. 时序与预算（公式或测量来源；提议值标 proposed）
4. 并发与缓冲（ISR/线程、锁、队列所有权、丢弃策略）
5. 错误处理与恢复（超时、重试、降级、看门狗）
6. 构建、烧录与配置（SDK 集成点、DTS/配置变更、分区影响）
7. 可观测与可测（统计、日志、测试钩子、故障注入、主机可测边界）
8. 安全与量产限制（默认凭据、调试接口、出厂态）
决策: <链接 decisions.md#ADR-nn>；未验证: <UNK 列表>
```

测试用例（`cases/<模块>.md`）:

```
### ST-<MOD>-nn <标题>
- 需求追踪: REQ-...
- 优先级: P0 | P1 | P2
- 前置条件:
- 步骤:（注明由人执行还是脚本执行）
- 通过判据: <可测量阈值>
- 证据路径: docs/evidence/system/<date>-<rev>/<file>
- 状态: PASS | FAIL | BLOCKED | NOT_RUN | N/A
```

证据记录（`evidence/system/<date>-<rev>/README.md` 或 `status.md` 登记行）:

```
- 用例: ST-<MOD>-nn
- 执行人: <人/agent>（真机项必须为人工）
- 时间 / 基线 commit / 镜像 hash:
- 原始文件: <日志/截图/测量路径>
- 结论: PASS | FAIL | BLOCKED | NOT_RUN
- 关联缺陷: DEF-nn | 无
```

发布清单（`release/<version>/manifest.md`）:

```
# Release <version>
- 日期 / 负责人 / 审批人:
- 基线: SDK 版本与 commit、工具链版本、配置副本路径
- 产物: 路径 + sha256
- 模块版本: CAM / AUD / IMU / LED / WIF / USB / BAT 各 driver/固件/参数集版本
- 测试总结: matrix.md 路径 + PASS/FAIL/BLOCKED/NOT_RUN/N/A 计数
- 已知问题与风险接受: <DEF 列表 + 签署>
- 回滚演练: 执行人 / 日志路径 / 结果
- 安全默认检查: 口令、调试接口、凭据、出厂态检查结果
```

---

## 9. 未知项与待确认清单（需用户/硬件侧提供）

以下问题在获得答复前均按 UNK/Q 处理，不得用猜测值推进。清单同步登记到 `docs/workflow/open-questions.md`。

### 9.1 平台、SDK 与构建

| 编号 | 需要确认 | 影响的模块/阶段 | 无答复时的处理 |
|---|---|---|---|
| Q-01 | SoC/平台型号与硅版本 | 全部 / S1 | 无法建立 facts，S1 不能冻结 |
| Q-02 | SDK 名称、版本、仓库地址或路径、内核版本 | 全部 / S1–S3 | SDK 事实留空，禁止引用未核实 API |
| Q-03 | 工具链与构建服务器（是否 ssh 远端、构建命令） | 全部 / S3 | 构建证据无法产出，M3 阻塞 |
| Q-04 | 烧录方式、分区布局、是否支持 OTA 与回滚 | 全部 / S2、S6 | 设计第 6 项与发布回滚留 UNK |
| Q-05 | 现有代码仓库目录结构、是否已有可复用的驱动/文档 | 全部 / S1 | 写入范围与文件所有权仅为提议 |
| Q-06 | 是否存在 CI 或自动化测试环境 | S4/S5 | 证据收集全人工 |

### 9.2 硬件事实（需原理图、数据手册、BOM 或实物）

| 编号 | 需要确认 | 影响 |
|---|---|---|
| Q-07 | 板卡版本与原理图 PDF（含页号索引） | 全部模块的引脚/电源/通路 |
| Q-08 | 电源轨清单、各轨供电范围与上电顺序要求 | CAM/AUD/IMU/WIF/USB/BAT / 共享初始化 |
| Q-09 | 时钟树：各模块时钟源、频率与门控 | CAM/AUD/IMU/WIF/共享初始化 |
| Q-10 | pinmux 来源（pinctrl/DTS 文件）与各模块引脚占用 | 全部模块 |
| Q-11 | CAM: sensor 型号、数据手册、接口（MIPI 通道数/速率）、复位/上电时序 | CAM |
| Q-12 | CAM: ISP 与编码器的能力上限、驱动接口 | CAM |
| Q-13 | AUD: codec 型号与手册、I2S/TDM 接线、麦克风与扬声器通路、是否有回采通路 | AUD |
| Q-14 | IMU: 型号、总线（I2C/SPI）、中断引脚、是否与其他器件共用总线 | IMU |
| Q-15 | LED: LED 数量与电路、GPIO/PWM 通道、是否与其他模块共用 PWM 控制器 | LED |
| Q-16 | WIF: WiFi 芯片/模组型号、主机接口、驱动与固件来源、射频认证状态 | WIF |
| Q-17 | WIF: 配网方式（AP 热点/二维码/BLE/按键等）与凭据存储介质 | WIF |
| Q-18 | USB: 控制器角色（仅 device 还是 OTG）、连接器类型、功能组合（UVC/MSC，是否含 UAC） | USB |
| Q-19 | USB: VBUS/充电检测与供电切换电路 | USB、BAT |
| Q-20 | BAT: 充电 IC、电量计型号与接口、热敏电路与数量、电池规格（容量、充放电曲线、温度范围） | BAT |
| Q-21 | BAT: 低电保护动作与关机顺序的产品要求 | BAT、CAM、WIF、LED |
| Q-22 | 启动链：bootloader、启动介质、初始化入口位置 | 共享初始化、USB/BAT 低电启动 |

### 9.3 产品定义与指标（需产品/用户提供，否则只能标 proposed）

| 编号 | 需要确认 | 影响 |
|---|---|---|
| Q-23 | 相机分辨率、帧率、码率、首帧时延目标 | CAM 需求与测试判据 |
| Q-24 | 录像时长、存储介质与容量、文件格式 | CAM/USB(MSC) |
| Q-25 | 音频采样率、位深、增益范围、录放同步与回声要求 | AUD |
| Q-26 | IMU 采样率、事件类型清单、时间戳精度 | IMU |
| Q-27 | LED 状态语义完整表（充电/低电/配网/连接/录像/待机/错误等） | LED 需求与测试 |
| Q-28 | WiFi 配网流程、重连时间上限、吞吐目标、省电模式与续航目标 | WIF |
| Q-29 | 启动时间、待机功耗、整机续航、热设计目标 | BAT、共享、系统测试 |
| Q-30 | 温控降级策略（何温度做何降级）与低电分级阈值 | BAT、CAM、WIF |
| Q-31 | 法规/认证（射频、USB-IF、电池运输等）与出厂测试要求 | S6 与安全设计 |
| Q-32 | USB 主机兼容性目标（需覆盖哪些操作系统/播放器） | USB 系统测试 |

### 9.4 协作与人工角色

| 编号 | 需要确认 | 影响 |
|---|---|---|
| Q-33 | 人工硬件操作者与各阶段门签批人是谁 | 所有 M 门与人工实测 |
| Q-34 | 是否有可用真机、样机数量、测量仪器（电流表、示波器、温箱、射频环境） | S4 板级项、S5 与 S6 均依赖 |
| Q-35 | 是否需要在仓库内新增 agent/命令配置或只是沿用全局配置 | 机制落地方式 |
| Q-36 | 文档语言与命名是否需要英文或双语 | 全部工件 |

### 9.5 本文档识别出的待裁决点（需求内的歧义，不自行拍板）

1. USB 的“供电切换”与“电池充放电”边界: 需确认是仅 USB device 角色下的充电/USB 供电切换，还是包含 OTG 主从切换；这决定 USB 与 BAT 的权威源划分。
2. 充电管理归属: 充电 IC 是自主充电（固件只读状态）还是由固件配置/干预充电参数；决定 BAT 驱动复杂度与安全审查范围。
3. 配网方式未定（第 Q-17）时，WIF 的 S2 设计只能给出状态机骨架，无法确定安全模型与省电策略，需在 M1 前裁决。
4. LED 状态语义表未给定前，LED 的 S1 出口无法满足（每个系统状态必须有定义），会阻塞 LED 进入 S2，但不阻塞其它模块。
5. 温控降级需要跨 BAT/CAM/WIF 联动，控制接口放在哪一层（BAT 广播事件还是独立电源管理服务）需在 S2 明确唯一 owner。
6. 若没有真机与测量仪器（Q-34），S4 板级项、S5 全部真机项与 S6 回滚演练将保持 NOT_RUN/BLOCKED，按第 7.2 节不能发布。

---

## 10. 落地前检查（引用与边界声明）

- 本方案引用的 agent 角色、思考档位、权限边界与委派约束来自全局配置 `~/.config/opencode/agents/*.md` 与 `~/.config/opencode/AGENTS.md`；本仓库当前为空目录，未读取到任何既有项目文档或代码。
- 本方案不改动全局配置；如需仓库级 agent/命令配置，列入 Q-35 由用户决定。
- 目录路径、文件所有权与集成波次均为提议（proposed），在 S1 入口确认仓库实际结构后由 `embedded-architect` 在 `decisions.md` 记录修订。
- 本文档不含任何具体硬件数值；所有需数值处均以 UNK/Q 或 proposed 标注。
