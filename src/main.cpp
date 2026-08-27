// 客服工单趋势分析 —— main 只做依赖组装（无业务逻辑）
#include "engine/AnalysisEngine.h"
#include "metrics/AnomalyMetric.h"
#include "metrics/CategoryShareMetric.h"
#include "metrics/ChannelPriorityMetric.h"
#include "metrics/DailyTrendMetric.h"
#include "metrics/ResolveTimeMetric.h"
#include "metrics/SatisfactionMetric.h"
#include "observers/ConsoleReporter.h"
#include "observers/CsvWriter.h"
#include "observers/MarkdownReporter.h"
#include "observers/ResultBus.h"

#include <cstdio>

int main(int argc, char* argv[])
{
    const std::string dataPath = (argc > 1) ? argv[1]
                                            : "data/task5_tickets.json";

    // ── 组装：总线 + 观察者 ─────────────────────────────
    ResultBus bus;
    ConsoleReporter console;
    CsvWriter csv("output");
    MarkdownReporter md("output");

    bus.subscribe(&console);
    bus.subscribe(&csv);
    bus.subscribe(&md);

    // ── 组装：引擎 + 指标（新增指标 = 新增类 + 一行注册）──
    AnalysisEngine engine(bus);
    DailyTrendMetric daily;
    CategoryShareMetric category;
    ResolveTimeMetric resolve;
    SatisfactionMetric satisfaction;
    AnomalyMetric anomaly;
    ChannelPriorityMetric channel;

    engine.addMetric(&daily);
    engine.addMetric(&category);
    engine.addMetric(&resolve);
    engine.addMetric(&satisfaction);
    engine.addMetric(&anomaly);
    engine.addMetric(&channel);

    // ── 运行 ────────────────────────────────────────────
    if (!engine.loadData(dataPath)) {
        std::fprintf(stderr, "加载数据失败，请检查路径: %s\n", dataPath.c_str());
        return 1;
    }
    engine.run();
    return 0;
}
