#include "engine/AnalysisEngine.h"

#include <algorithm>
#include <cstdio>

bool AnalysisEngine::loadData(const std::string& path)
{
    m_load = loadTickets(path);
    std::printf("加载 %zu 条，跳过(时间非法) %d 条，resolveHours 缺失 %d，"
                "satisfaction 缺失 %d\n",
                m_load.tickets.size(), m_load.skippedBadTime,
                m_load.missingResolve, m_load.missingSatisfaction);
    return !m_load.tickets.empty();
}

void AnalysisEngine::run() const
{
    // 1) 合成"整体概况"指标，同样走总线广播
    MetricResult overall;
    overall.metricName = "overall";
    overall.data["metric"] = "overall";

    std::string first, last;
    int resolved = 0;
    for (const auto& t : m_load.tickets) {
        const std::string dk = dateKey(t.created);
        if (first.empty() || dk < first)
            first = dk;
        if (last.empty() || dk > last)
            last = dk;
        if (t.resolved)
            ++resolved;
    }
    overall.data["date_start"] = first;
    overall.data["date_end"] = last;
    overall.data["total"] = static_cast<int>(m_load.tickets.size());
    overall.data["resolved"] = resolved;
    overall.data["unresolved"] = static_cast<int>(m_load.tickets.size()) - resolved;
    overall.data["skipped_bad_time"] = m_load.skippedBadTime;
    overall.data["missing_resolve"] = m_load.missingResolve;
    overall.data["missing_satisfaction"] = m_load.missingSatisfaction;
    m_bus.publish(overall);

    // 2) 依次计算注册指标并广播
    for (const auto* metric : m_metrics)
        m_bus.publish(metric->compute(m_load.tickets));

    // 3) 通知观察者收尾落盘
    m_bus.finish();
}
