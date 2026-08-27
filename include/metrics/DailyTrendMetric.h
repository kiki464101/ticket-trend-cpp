#ifndef DAILYTRENDMETRIC_H
#define DAILYTRENDMETRIC_H

#include "metrics/IMetric.h"

// 指标1：按日工单量趋势（含日环比 pct_change 与整体趋势方向）
class DailyTrendMetric : public IMetric {
public:
    std::string name() const override;
    MetricResult compute(const std::vector<Ticket>& tickets) const override;
};

#endif // DAILYTRENDMETRIC_H
