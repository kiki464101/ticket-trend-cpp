#ifndef SATISFACTIONMETRIC_H
#define SATISFACTIONMETRIC_H

#include "metrics/IMetric.h"

// 指标4：满意度：总体/类别/优先级均值 + 低分占比 + 满意度-时长交叉洞察
class SatisfactionMetric : public IMetric {
public:
    std::string name() const override;
    MetricResult compute(const std::vector<Ticket>& tickets) const override;
};

#endif // SATISFACTIONMETRIC_H
