#include "metrics/CategoryShareMetric.h"

#include <map>

std::string CategoryShareMetric::name() const
{
    return "category_share";
}

MetricResult CategoryShareMetric::compute(const std::vector<Ticket>& tickets) const
{
    // 类别总数 + 类别×日期长表（CSV/热力图用）
    std::map<std::string, int> catTotal;
    std::map<std::string, std::map<std::string, int>> catDaily;

    for (const auto& t : tickets) {
        catTotal[t.category]++;
        catDaily[t.category][dateKey(t.created)]++;
    }

    const double total = static_cast<double>(tickets.size());

    MetricResult r;
    r.metricName = name();
    r.data["metric"] = name();

    nlohmann::json cats = nlohmann::json::array();
    for (const auto& [cat, cnt] : catTotal) {
        nlohmann::json c;
        c["category"] = cat;
        c["count"] = cnt;
        c["share"] = total > 0.0 ? cnt / total : 0.0;
        cats.push_back(c);
    }
    r.data["categories"] = cats;

    nlohmann::json daily = nlohmann::json::array();
    for (const auto& [cat, dateMap] : catDaily)
        for (const auto& [date, cnt] : dateMap) {
            nlohmann::json row;
            row["date"] = date;
            row["category"] = cat;
            row["count"] = cnt;
            daily.push_back(row);
        }
    r.data["daily"] = daily;
    return r;
}
