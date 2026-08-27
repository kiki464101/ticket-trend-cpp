#ifndef ANALYSISENGINE_H
#define ANALYSISENGINE_H

#include <string>
#include <vector>

#include "metrics/IMetric.h"
#include "observers/ResultBus.h"

// 分析引擎：只依赖抽象接口（IMetric / ResultBus），不耦合任何具体指标或输出
// 职责：加载数据 → 依次计算注册的指标 → publish 到总线 → finish
class AnalysisEngine {
public:
    explicit AnalysisEngine(ResultBus& bus)
        : m_bus(bus)
    {
    }

    void addMetric(IMetric* metric) { m_metrics.push_back(metric); }

    bool loadData(const std::string& path);   // 加载 + 打印容错统计
    void run() const;                          // 逐指标计算 → 广播 → 完成

    const LoadResult& loadResult() const { return m_load; }

private:
    ResultBus& m_bus;
    std::vector<IMetric*> m_metrics;
    LoadResult m_load;
};

#endif // ANALYSISENGINE_H
