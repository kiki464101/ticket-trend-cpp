#ifndef CATEGORYSHAREMETRIC_H
#define CATEGORYSHAREMETRIC_H

#include "metrics/IMetric.h"

// 指标2：类别占比 + 日粒度长表（供热力图与 CSV）
class CategoryShareMetric : public IMetric {
public:
    std::string name() const override;
    MetricResult compute(const std::vector<Ticket>& tickets) const override;
};

#endif // CATEGORYSHAREMETRIC_H
