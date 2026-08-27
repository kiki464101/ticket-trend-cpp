# 客服工单趋势分析（ticket-trend-cpp）

> C++17 实现的客服工单数据分析工具：自动从工单数据中发现**趋势与异常**，输出结构化报告（终端 / CSV / Markdown）与可视化图表，帮助客服主管把精力放在真正需要关注的事情上。
>
> **分析逻辑 100% 由 C++ 实现**，Python 仅作图表渲染（`scripts/plot.py`）。

![Dashboard](docs/dashboard.png)

---

## 1. 项目简介

针对"客服主管每天翻人工单列表、效率低"的痛点，本工具把 50 条工单数据自动加工为：

- **趋势**：日工单量走势、日环比、类别占比变化
- **时效**：各类别/优先级处理时长（均值/中位数）
- **体验**：满意度分布、低分工单占比
- **异常**：日级 z-score 异常检测 + 个案异常（处理超长 / 满意度极低），并附描述原文摘录供归因

### 架构图

```mermaid
flowchart LR
    DATA[data/task5_tickets.json] --> ENGINE[AnalysisEngine]
    ENGINE -->|publish MetricResult| BUS[ResultBus]
    BUS --> CONSOLE[ConsoleReporter]
    BUS --> CSV[CsvWriter<br/>daily/category/resolve/satisfaction.csv]
    BUS --> MD[MarkdownReporter<br/>report.md]
    CSV --> PLOT[scripts/plot.py → dashboard.png]
    subgraph 策略层: 每个指标一个类
        M1[DailyTrendMetric]
        M2[CategoryShareMetric]
        M3[ResolveTimeMetric]
        M4[SatisfactionMetric]
        M5[AnomalyMetric]
        M6[ChannelPriorityMetric]
    end
    M1 & M2 & M3 & M4 & M5 & M6 --> ENGINE
```

---

## 2. 关键发现（数据自动计算）

### 2.1 趋势
- **整体上升**：前 3 日均 3.3 单 → 后 3 日均 5.3 单，6/10 达峰值 6 单
- 日环比波动明显：6/3 单日 +33%，6/5 与 6/11 -20%/-17%

### 2.2 类别结构
| 类别 | 数量 | 占比 | 均处理时长 | 平均满意度 |
|---|---|---|---|---|
| 支付问题 | 16 | 32.0% | 5.2h | 2.25 |
| 退款退货 | 13 | 26.0% | **30.0h** | 2.00 |
| 物流查询 | 8 | 16.0% | 18.7h | 2.12 |
| 商品咨询 | 5 | 10.0% | 0.9h | 4.20 |
| 投诉 | 4 | 8.0% | 23.0h | **1.00** |
| 账号问题 | 4 | 8.0% | 5.0h | 3.50 |

### 2.3 异常信号（判断依据见第 4 节）
1. **高优先级工单处理反而最慢**：高优先级均值 18.3h > 中 8.2h > 低 1.4h —— 优先级分级未转化为时效保障
2. **电话渠道拖慢高优工单**：高优先级走电话渠道平均 32.7h，vs 在线 21.9h；且高优先级 14/31 条走电话
3. **处理时长 Top3（均已解决）**：
   - T007（退款退货，96h）"退货寄回去三天了钱还没退"
   - T001（退款退货，72h）"退货申请提交一周了还在审核中"
   - T006（物流查询，48h）"显示签收但我根本没收到"
4. **满意度最低 3 条（均 1 分）**：T036 退款退货、T024 投诉（破损商品）、T019 物流（包裹被退回）
5. **满意度-时效强相关**：低满意度(≤2)工单平均 32.0h，高满意度(≥4)仅 1.3h；总体满意度均值仅 2.36，低分占比 54%
6. **日级 z-score**：未发现 |z|>2 的异常日（样本仅 11 天、波动小，该口径不敏感，改用个案口径）

> 📌 **业务归因与建议**：见 `output/report.md` 第 8 节（[人工补充] 待业务侧填写）。

---

## 3. 指标定义与理由

| # | 指标 | 计算方式 | 对主管决策的价值 |
|---|---|---|---|
| 1 | **日趋势** `DailyTrendMetric` | 按日聚合数量 + 日环比 + 前/后 3 日均值趋势方向 | 负载变化、高峰预警 |
| 2 | **类别占比** `CategoryShareMetric` | 类别计数/占比 + 类别×日期长表 | 哪类问题在恶化、资源配置 |
| 3 | **处理时效** `ResolveTimeMetric` | 已解决工单按类别/优先级的均值与中位数 | 定位处理慢的类别与流程瓶颈 |
| 4 | **满意度** `SatisfactionMetric` | 均值/低分(≤2)占比 + 与处理时长的交叉洞察 | 直接关联服务质量短板 |
| 5 | **异常检测** `AnomalyMetric` | 日级 z-score + 个案 Top3（双口径） | 识别需要立即介入的信号 |
| 6 | **渠道×优先级** `ChannelPriorityMetric` | 交叉分布 + 高优工单各渠道均时 | 渠道分流与 SLA 保障 |

---

## 4. 评估 / 分析方法

### 日环比
`环比 = (当日数量 − 前一日数量) / 前一日数量 × 100%`

### 日级异常（z-score）
对每日工单量计算 `z = (x − μ) / σ`（μ 均值、σ 总体标准差），`|z| > 2` 判为异常日。
> 本数据仅 11 天、日波动小，无 |z|>2 的异常日 —— 说明**日粒度口径在短窗口下不敏感**，因此补充个案口径。

### 个案异常（小样本补充口径）
- **处理时长 Top3**：已解决工单按 `resolution_time_hours` 降序取前 3，附描述原文前 30 字供归因
- **满意度最低 3 条**：按 `satisfaction` 升序取前 3

### 数据质量处理
- `created_at` 解析失败 → 丢弃并计数（趋势分析的时间是命脉）
- 其余字段缺失 → 保留记录、字段置 `std::optional`、按字段计数
- 本次数据 50 条全部完整：跳过 0、缺失 0

---

## 5. 架构设计说明（策略 + 观察者）

### 动机
- **策略模式（指标）**：指标是"怎么算"的策略。抽 `IMetric` 接口后，**新增指标 = 新增一个类 + main 里注册一行，引擎零修改**（开闭原则）
- **观察者模式（输出）**：同一份指标结果要同时进终端、CSV、Markdown。`ResultBus` 广播，**新增输出 = 新增一个观察者**，指标侧无感知

### 收益
- 引擎只依赖抽象接口（`IMetric` / `ResultBus`），无具体类耦合，可独立测试
- 指标与输出正交扩展：6 指标 × 3 输出，互不侵入

### 设计取舍
评估过**工厂模式**（指标名 → 实例）与**单例模式**（全局总线）：当前规模下引入属过度设计，`main` 的显式组装已足够清晰且可读；保留 `IMetric` / `IObserver` 扩展点，未来需要反射式注册时再引入工厂。

---

## 6. 构建与运行

环境：CMake ≥ 3.16 + C++17 编译器（本机验证：MinGW g++ 16.2 / MSVC 均可）

```bash
cmake -B build && cmake --build build     # 1. 构建（零警告 -Wall -Wextra）
./build/analyze data/task5_tickets.json   # 2. 运行分析 → output/
./build/analyze --verify                  # 2b. 自检（canonical 测试命令）
bash scripts/verify.sh                    # 2c. 一键验证（构建+自检+产物）
python scripts/plot.py                    # 3. 图表 → output/dashboard.png
```

> Windows 说明：程序启动时自动把控制台切到 UTF-8（`SetConsoleOutputCP`），
> PowerShell / cmd 直接运行即可正常显示中文；若个别终端仍乱码，先执行 `chcp 65001`。

产物：
- `output/report.md` —— 结构化分析报告（含异常 Top case）
- `output/daily.csv` / `category.csv` / `resolve.csv` / `satisfaction.csv`
- `output/dashboard.png` —— 4 子图 Dashboard
- 可执行文件**静态链接、零外部 DLL 依赖**，拷走即跑

---

## 7. 数据探查结论

- 格式：JSON 数组，50 条工单（`T001`–`T050`），字段 9 项全齐
- 时间：`created_at` 为 `YYYY-MM-DD HH:MM`（非 ISO8601，用 `std::get_time` 手动解析）
- 时间跨度：2024-06-01 ~ 2024-06-11（11 天）
- 类别枚举（实际 6 类）：退款退货 / 物流查询 / 商品咨询 / 账号问题 / **支付问题** / **投诉**（比预期多 2 类）
- 优先级：高 31 / 中 13 / 低 6；渠道：在线 34 / 电话 16
- 解决状态：已解决 42 / 未解决 8

---

## 8. 局限性讨论

1. **样本量小**：仅 50 条、11 天，日级统计（均值/中位数/z-score）稳定性有限，结论应视为"方向性信号"而非统计显著性结论
2. **z-score 未考虑周期性**：未做周内季节性（周一/周末效应）校正，跨周数据会误报/漏报
3. **类别标注噪声**：`category` 为用户/客服手工标注，存在一词多义（如"支付问题"与"退款退货"边界模糊），占比可能失真
4. **满意度自选择偏差**：满意度评分非强制，低分用户更倾向填写，总体均值可能偏低
5. **处理时长口径**：`resolution_time_hours` 可能包含跨天/非工作时段，与业务"工时"口径不完全一致

---

## 9. AI 工具使用情况

- **实现方式**：由 Hermes（AI Agent）按本文档规格分阶段实现（Stage 0 学习 → 1 骨架 → 2 模型 → 3 架构 → 4 报告 → 5 图表 → 6 文档），每阶段编译通过后 git commit
- **AI 辅助范围**：代码生成、架构落地、README 撰写；**指标公式、异常判定口径、架构模式选型**由需求方规格明确并复核
- **人工部分**：`report.md` 第 8 节"业务归因与建议"为人工补充项（自动化只产出数据与 case，不替代业务判断）
- **质量保障**：`-Wall -Wextra` 零警告；真实数据全量跑通；图表与 CSV 数字一致性核对

---

## 10. References（Stage 0 学习）

| 项目 | 借鉴点 |
|---|---|
| [nlohmann/json](https://github.com/nlohmann/json) | 单头文件用法、`value()` 容错取值、解析异常处理 |
| [JakubVojvoda/design-patterns-cpp](https://github.com/JakubVojvoda/design-patterns-cpp) | 接口抽象、策略/观察者最小落地 |
| [liu-jianhao/Cpp-Design-Patterns](https://github.com/liu-jianhao/Cpp-Design-Patterns) | 中文注释风格、可读性组织 |

---

## 11. 交付物清单

| 交付物 | 位置 |
|---|---|
| 源码 + README | 本仓库 |
| 分析报告（含人工归因定稿） | [`docs/report.md`](docs/report.md) |
| 分析报告（程序生成版） | `output/report.md`（构建后生成） |
| Dashboard 图表 | `docs/dashboard.png` / `output/dashboard.png` |
| CSV 数据 | `output/*.csv` |
| 终端运行输出 | 见 `./build/analyze` 运行结果（截图见交付说明） |
