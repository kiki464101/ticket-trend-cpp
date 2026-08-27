#ifndef CHANNELPRIORITYMETRIC_H
#define CHANNELPRIORITYMETRIC_H

#include "metrics/IMetric.h"

// 指标6（亮点）：渠道 × 优先级交叉分布 + 高优先级慢渠道洞察
class ChannelPriorityMetric : public IMetric {
public:
    std::string name() const override;
    MetricResult compute(const std::vector<Ticket>& tickets) const override;
};

#endif // CHANNELPRIORITYMETRIC_H
