#include "metrics/SatisfactionMetric.h"

#include <map>
#include <numeric>

std::string SatisfactionMetric::name() const
{
    return "satisfaction";
}

MetricResult SatisfactionMetric::compute(const std::vector<Ticket>& tickets) const
{
    std::map<std::string, std::vector<int>> satByCategory;
    std::map<std::string, std::vector<int>> satByPriority;
    std::vector<int> allSat;
    std::vector<double> resolveLowSat;   // 满意度≤2 的工单处理时长
    std::vector<double> resolveHighSat;  // 满意度≥4 的工单处理时长

    for (const auto& t : tickets) {
        if (!t.satisfaction)
            continue;
        satByCategory[t.category].push_back(*t.satisfaction);
        satByPriority[t.priority].push_back(*t.satisfaction);
        allSat.push_back(*t.satisfaction);
        if (t.resolveHours) {
            if (*t.satisfaction <= 2)
                resolveLowSat.push_back(*t.resolveHours);
            else if (*t.satisfaction >= 4)
                resolveHighSat.push_back(*t.resolveHours);
        }
    }

    MetricResult r;
    r.metricName = name();
    r.data["metric"] = name();

    const auto avg = [](const std::vector<int>& v) {
        return v.empty() ? 0.0
                         : 1.0 * std::accumulate(v.begin(), v.end(), 0) / v.size();
    };
    const auto lowShare = [](const std::vector<int>& v) {
        if (v.empty())
            return 0.0;
        const int low = static_cast<int>(std::count_if(
            v.begin(), v.end(), [](int s) { return s <= 2; }));
        return 1.0 * low / v.size();
    };
    const auto avgD = [](const std::vector<double>& v) {
        return v.empty() ? 0.0
                         : std::accumulate(v.begin(), v.end(), 0.0) / v.size();
    };

    if (!allSat.empty()) {
        r.data["overall"] = {{"avg", avg(allSat)},
                             {"low_share", lowShare(allSat)},
                             {"n", allSat.size()}};
    }

    nlohmann::json cats = nlohmann::json::array();
    for (const auto& [cat, sats] : satByCategory) {
        nlohmann::json c;
        c["category"] = cat;
        c["avg"] = avg(sats);
        c["low_share"] = lowShare(sats);
        c["n"] = sats.size();
        cats.push_back(c);
    }
    r.data["by_category"] = cats;

    nlohmann::json pri = nlohmann::json::array();
    for (const auto& [level, sats] : satByPriority) {
        nlohmann::json p;
        p["priority"] = level;
        p["avg"] = avg(sats);
        p["n"] = sats.size();
        pri.push_back(p);
    }
    r.data["by_priority"] = pri;

    // 交叉洞察：满意度低(≤2) 与满意度高(≥4) 的工单处理时长对比
    if (!resolveLowSat.empty() && !resolveHighSat.empty()) {
        r.data["insight"] = {{"avg_hours_low_sat", avgD(resolveLowSat)},
                             {"avg_hours_high_sat", avgD(resolveHighSat)},
                             {"low_sat_n", resolveLowSat.size()},
                             {"high_sat_n", resolveHighSat.size()}};
    }
    return r;
}
