#ifndef IMETRIC_H
#define IMETRIC_H

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "model/Ticket.h"

// 指标计算结果：结构化 JSON（各观察者按约定字段消费）
struct MetricResult {
    std::string metricName;
    nlohmann::json data;
};

// 指标策略接口
// 开闭原则：新增指标 = 新增一个实现类 + 在 main 注册一行，引擎零修改
class IMetric {
public:
    virtual ~IMetric() = default;
    virtual std::string name() const = 0;
    virtual MetricResult compute(const std::vector<Ticket>& tickets) const = 0;
};

#endif // IMETRIC_H
