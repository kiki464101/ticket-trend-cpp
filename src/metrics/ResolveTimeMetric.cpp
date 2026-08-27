#include "metrics/ResolveTimeMetric.h"

#include <map>
#include <numeric>

#include "metrics/MetricUtil.h"

std::string ResolveTimeMetric::name() const
{
    return "resolve_time";
}

MetricResult ResolveTimeMetric::compute(const std::vector<Ticket>& tickets) const
{
    // 仅统计已解决工单（未解决无完成时间）
    std::map<std::string, std::vector<double>> byCategory;
    std::map<std::string, std::vector<double>> byPriority;
    std::vector<double> all;

    for (const auto& t : tickets) {
        if (!t.resolved || !t.resolveHours)
            continue;
        byCategory[t.category].push_back(*t.resolveHours);
        byPriority[t.priority].push_back(*t.resolveHours);
        all.push_back(*t.resolveHours);
    }

    MetricResult r;
    r.metricName = name();
    r.data["metric"] = name();

    if (!all.empty()) {
        r.data["overall"] = {{"avg_hours", std::accumulate(all.begin(), all.end(), 0.0) / all.size()},
                             {"median_hours", median(all)},
                             {"n", all.size()}};
    }

    nlohmann::json cats = nlohmann::json::array();
    for (const auto& [cat, hours] : byCategory) {
        nlohmann::json c;
        c["category"] = cat;
        c["avg_hours"] = std::accumulate(hours.begin(), hours.end(), 0.0) / hours.size();
        c["median_hours"] = median(hours);
        c["n"] = hours.size();
        cats.push_back(c);
    }
    r.data["by_category"] = cats;

    // 洞察：优先级是否真的"优先"（高优先级处理时长应更短）
    nlohmann::json pri = nlohmann::json::array();
    for (const auto& [level, hours] : byPriority) {
        nlohmann::json p;
        p["priority"] = level;
        p["avg_hours"] = std::accumulate(hours.begin(), hours.end(), 0.0) / hours.size();
        p["n"] = hours.size();
        pri.push_back(p);
    }
    r.data["by_priority"] = pri;
    return r;
}
