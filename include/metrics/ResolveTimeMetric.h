#ifndef RESOLVETIMEMETRIC_H
#define RESOLVETIMEMETRIC_H

#include "metrics/IMetric.h"

// 指标3：处理时效（仅已解决工单）：类别均值/中位数 + 优先级对比
class ResolveTimeMetric : public IMetric {
public:
    std::string name() const override;
    MetricResult compute(const std::vector<Ticket>& tickets) const override;
};

#endif // RESOLVETIMEMETRIC_H
