#include "metrics/DailyTrendMetric.h"

#include <map>

#include "metrics/MetricUtil.h"

std::string DailyTrendMetric::name() const
{
    return "daily_trend";
}

MetricResult DailyTrendMetric::compute(const std::vector<Ticket>& tickets) const
{
    std::map<std::string, int> counts;   // map 按日期字典序 = 时间序
    for (const auto& t : tickets)
        counts[dateKey(t.created)]++;

    MetricResult r;
    r.metricName = name();
    r.data["metric"] = name();

    nlohmann::json days = nlohmann::json::array();
    double prev = 0.0;
    for (const auto& [date, count] : counts) {
        nlohmann::json d;
        d["date"] = date;
        d["count"] = count;
        if (prev > 0.0)
            d["pct_change"] = 100.0 * (count - prev) / prev;   // 日环比
        else
            d["pct_change"] = nullptr;                         // 首日无环比
        days.push_back(d);
        prev = count;
    }
    r.data["days"] = days;

    // 趋势方向：前 3 日均值 vs 后 3 日均值（样本充足时才有意义）
    if (days.size() >= 6) {
        double first3 = 0.0, last3 = 0.0;
        for (size_t i = 0; i < 3; ++i)
            first3 += days[i]["count"].get<double>();
        for (size_t i = days.size() - 3; i < days.size(); ++i)
            last3 += days[i]["count"].get<double>();
        first3 /= 3.0;
        last3 /= 3.0;
        r.data["first3_avg"] = first3;
        r.data["last3_avg"] = last3;
        r.data["trend_direction"] =
            (last3 > first3 * 1.1) ? "上升"
            : (last3 < first3 * 0.9) ? "下降"
                                     : "平稳";
    }
    return r;
}
