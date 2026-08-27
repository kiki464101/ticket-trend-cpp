#include "metrics/ChannelPriorityMetric.h"

#include <map>
#include <numeric>

std::string ChannelPriorityMetric::name() const
{
    return "channel_priority";
}

MetricResult ChannelPriorityMetric::compute(const std::vector<Ticket>& tickets) const
{
    // 渠道 × 优先级 交叉计数
    std::map<std::string, std::map<std::string, int>> cross;
    // 高优先级工单各渠道平均处理时长
    std::map<std::string, std::vector<double>> highByChannel;

    for (const auto& t : tickets) {
        cross[t.channel][t.priority]++;
        if (t.priority == "高" && t.resolveHours)
            highByChannel[t.channel].push_back(*t.resolveHours);
    }

    MetricResult r;
    r.metricName = name();
    r.data["metric"] = name();

    nlohmann::json crossArr = nlohmann::json::array();
    for (const auto& [ch, priMap] : cross)
        for (const auto& [pri, cnt] : priMap) {
            nlohmann::json row;
            row["channel"] = ch;
            row["priority"] = pri;
            row["count"] = cnt;
            crossArr.push_back(row);
        }
    r.data["cross"] = crossArr;

    nlohmann::json highAvg = nlohmann::json::array();
    for (const auto& [ch, hours] : highByChannel) {
        nlohmann::json row;
        row["channel"] = ch;
        row["avg_hours"] = std::accumulate(hours.begin(), hours.end(), 0.0) / hours.size();
        row["n"] = hours.size();
        highAvg.push_back(row);
    }
    r.data["high_priority_avg_by_channel"] = highAvg;
    return r;
}
