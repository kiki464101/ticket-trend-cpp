#ifndef ANOMALYMETRIC_H
#define ANOMALYMETRIC_H

#include "metrics/IMetric.h"

// 指标5：异常检测（双口径）：
//   A) 日工单量 z-score（|z|>2 判异常日）
//   B) 个案异常：处理时长 Top3 + 满意度最低 3 条（含描述原文摘录，供人工归因）
class AnomalyMetric : public IMetric {
public:
    std::string name() const override;
    MetricResult compute(const std::vector<Ticket>& tickets) const override;
};

#endif // ANOMALYMETRIC_H
