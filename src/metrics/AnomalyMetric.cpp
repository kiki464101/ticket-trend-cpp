#include "metrics/AnomalyMetric.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>

#include "metrics/MetricUtil.h"

std::string AnomalyMetric::name() const
{
    return "anomaly";
}

MetricResult AnomalyMetric::compute(const std::vector<Ticket>& tickets) const
{
    // ── A) 日工单量 z-score ─────────────────────────────
    std::map<std::string, int> counts;
    for (const auto& t : tickets)
        counts[dateKey(t.created)]++;

    std::vector<std::pair<std::string, int>> dayVec(counts.begin(), counts.end());
    const double n = static_cast<double>(dayVec.size());
    const double mean = std::accumulate(dayVec.begin(), dayVec.end(), 0.0,
                                        [](double s, const auto& d) { return s + d.second; }) / n;
    double var = 0.0;
    for (const auto& [date, cnt] : dayVec)
        var += (cnt - mean) * (cnt - mean);
    const double sd = n > 0.0 ? std::sqrt(var / n) : 0.0;

    // 当日 Top 类别（供异常日归因）
    const auto topCategoryOf = [&](const std::string& date) {
        std::map<std::string, int> cat;
        for (const auto& t : tickets)
            if (dateKey(t.created) == date)
                cat[t.category]++;
        std::string best;
        int bestCnt = 0;
        for (const auto& [c, cnt] : cat)
            if (cnt > bestCnt) { best = c; bestCnt = cnt; }
        return best;
    };

    MetricResult r;
    r.metricName = name();
    r.data["metric"] = name();

    nlohmann::json anomalyDays = nlohmann::json::array();
    for (const auto& [date, cnt] : dayVec) {
        const double z = sd > 0.0 ? (cnt - mean) / sd : 0.0;
        if (std::fabs(z) > 2.0) {
            nlohmann::json d;
            d["date"] = date;
            d["count"] = cnt;
            d["z_score"] = z;
            d["top_category"] = topCategoryOf(date);
            anomalyDays.push_back(d);
        }
    }
    r.data["anomaly_days"] = anomalyDays;
    r.data["daily_mean"] = mean;
    r.data["daily_sd"] = sd;

    // ── B) 个案异常：处理时长 Top3（已解决）──────────────
    struct Case { std::string id, date, category, desc; double hours; int sat; };
    std::vector<Case> resolved, all;
    for (const auto& t : tickets) {
        Case c{t.id, dateKey(t.created), t.category,
               utf8Truncate(t.description, 30),
               t.resolveHours.value_or(-1.0), t.satisfaction.value_or(-1)};
        all.push_back(c);
        if (t.resolved && t.resolveHours)
            resolved.push_back(c);
    }
    std::sort(resolved.begin(), resolved.end(),
              [](const Case& a, const Case& b) { return a.hours > b.hours; });

    nlohmann::json top3 = nlohmann::json::array();
    for (size_t i = 0; i < resolved.size() && i < 3; ++i) {
        nlohmann::json c;
        c["id"] = resolved[i].id;
        c["date"] = resolved[i].date;
        c["category"] = resolved[i].category;
        c["hours"] = resolved[i].hours;
        c["description"] = resolved[i].desc;
        top3.push_back(c);
    }
    r.data["top3_resolve_hours"] = top3;

    // ── C) 个案异常：满意度最低 3 条 ─────────────────────
    std::vector<Case> withSat;
    for (const auto& c : all)
        if (c.sat >= 1 && c.sat <= 5)
            withSat.push_back(c);
    std::sort(withSat.begin(), withSat.end(),
              [](const Case& a, const Case& b) { return a.sat < b.sat; });

    nlohmann::json low3 = nlohmann::json::array();
    for (size_t i = 0; i < withSat.size() && i < 3; ++i) {
        nlohmann::json c;
        c["id"] = withSat[i].id;
        c["date"] = withSat[i].date;
        c["category"] = withSat[i].category;
        c["satisfaction"] = withSat[i].sat;
        c["description"] = withSat[i].desc;
        low3.push_back(c);
    }
    r.data["lowest3_satisfaction"] = low3;
    return r;
}
