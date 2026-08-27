#include "observers/ConsoleReporter.h"

#include <cstdio>

namespace {

void printTableHeader(const char* col1, const char* col2, const char* col3)
{
    std::printf("  %-12s %-10s %s\n", col1, col2, col3);
    std::printf("  %s\n", "--------------------------------------------");
}

} // namespace

void ConsoleReporter::onMetric(const MetricResult& r)
{
    const auto& d = r.data;
    if (r.metricName == "overall") {
        std::printf("\n===== 整体概况 =====\n");
        std::printf("  时间范围: %s ~ %s\n",
                    d.value("date_start", "").c_str(),
                    d.value("date_end", "").c_str());
        std::printf("  总工单: %d (已解决 %d / 未解决 %d)\n",
                    d.value("total", 0), d.value("resolved", 0),
                    d.value("unresolved", 0));
        std::printf("  数据质量: 时间非法跳过 %d, resolveHours缺失 %d, satisfaction缺失 %d\n",
                    d.value("skipped_bad_time", 0),
                    d.value("missing_resolve", 0),
                    d.value("missing_satisfaction", 0));
    } else if (r.metricName == "daily_trend") {
        std::printf("\n===== 日工单量趋势 =====\n");
        printTableHeader("日期", "数量", "环比%");
        for (const auto& day : d["days"]) {
            const auto& pc = day["pct_change"];
            std::printf("  %-12s %-10d %s\n",
                        day.value("date", "").c_str(),
                        day.value("count", 0),
                        pc.is_null() ? "-"
                                     : (std::to_string(pc.get<double>()) + "%").c_str());
        }
        if (d.contains("trend_direction"))
            std::printf("  趋势方向: %s (前3日均 %s / 后3日均 %s)\n",
                        d.value("trend_direction", "").c_str(),
                        std::to_string(d.value("first3_avg", 0.0)).c_str(),
                        std::to_string(d.value("last3_avg", 0.0)).c_str());
    } else if (r.metricName == "category_share") {
        std::printf("\n===== 类别分布 =====\n");
        printTableHeader("类别", "数量", "占比");
        for (const auto& c : d["categories"])
            std::printf("  %-12s %-10d %.1f%%\n",
                        c.value("category", "").c_str(),
                        c.value("count", 0), c.value("share", 0.0) * 100.0);
    } else if (r.metricName == "resolve_time") {
        std::printf("\n===== 处理时效（已解决）=====\n");
        const auto& o = d["overall"];
        std::printf("  总体: 均值 %.1f h / 中位数 %.1f h (n=%d)\n",
                    o.value("avg_hours", 0.0), o.value("median_hours", 0.0),
                    o.value("n", 0));
        printTableHeader("类别", "均值h", "中位h");
        for (const auto& c : d["by_category"])
            std::printf("  %-12s %-10.1f %.1f\n",
                        c.value("category", "").c_str(),
                        c.value("avg_hours", 0.0),
                        c.value("median_hours", 0.0));
        std::printf("  -- 按优先级 --\n");
        for (const auto& p : d["by_priority"])
            std::printf("  %s优先级: 均值 %.1f h (n=%d)\n",
                        p.value("priority", "").c_str(),
                        p.value("avg_hours", 0.0), p.value("n", 0));
    } else if (r.metricName == "satisfaction") {
        std::printf("\n===== 满意度 =====\n");
        const auto& o = d["overall"];
        std::printf("  总体: 均值 %.2f / 低分(≤2)占比 %.1f%% (n=%d)\n",
                    o.value("avg", 0.0), o.value("low_share", 0.0) * 100.0,
                    o.value("n", 0));
        printTableHeader("类别", "均值", "低分占比");
        for (const auto& c : d["by_category"])
            std::printf("  %-12s %-10.2f %.1f%%\n",
                        c.value("category", "").c_str(),
                        c.value("avg", 0.0), c.value("low_share", 0.0) * 100.0);
        if (d.contains("insight")) {
            const auto& ins = d["insight"];
            std::printf("  洞察: 低满意度(≤2)工单均时 %.1f h vs 高满意度(≥4) %.1f h\n",
                        ins.value("avg_hours_low_sat", 0.0),
                        ins.value("avg_hours_high_sat", 0.0));
        }
    } else if (r.metricName == "channel_priority") {
        std::printf("\n===== 渠道 × 优先级 =====\n");
        printTableHeader("渠道", "优先级", "数量");
        for (const auto& row : d["cross"])
            std::printf("  %-12s %-10s %d\n",
                        row.value("channel", "").c_str(),
                        row.value("priority", "").c_str(),
                        row.value("count", 0));
        std::printf("  -- 高优先级工单各渠道平均处理时长 --\n");
        for (const auto& row : d["high_priority_avg_by_channel"])
            std::printf("  %s: %.1f h (n=%d)\n",
                        row.value("channel", "").c_str(),
                        row.value("avg_hours", 0.0), row.value("n", 0));
    } else if (r.metricName == "anomaly") {
        std::printf("\n===== 异常信号 =====\n");
        std::printf("  日级 z-score: 均值 %.1f / 标准差 %.1f\n",
                    d.value("daily_mean", 0.0), d.value("daily_sd", 0.0));
        if (d["anomaly_days"].empty()) {
            std::printf("  未发现 |z|>2 的异常日（样本 11 天波动小，改用个案口径）\n");
        } else {
            for (const auto& ad : d["anomaly_days"])
                std::printf("  ⚠ 异常日 %s: %d 单 (z=%.2f), Top类别=%s\n",
                            ad.value("date", "").c_str(), ad.value("count", 0),
                            ad.value("z_score", 0.0),
                            ad.value("top_category", "").c_str());
        }
        std::printf("  处理时长 Top3:\n");
        for (const auto& c : d["top3_resolve_hours"])
            std::printf("    %s [%s] %s: %.0f h | %s\n",
                        c.value("id", "").c_str(), c.value("date", "").c_str(),
                        c.value("category", "").c_str(), c.value("hours", 0.0),
                        c.value("description", "").c_str());
        std::printf("  满意度最低 3 条:\n");
        for (const auto& c : d["lowest3_satisfaction"])
            std::printf("    %s [%s] %s: 评分 %d | %s\n",
                        c.value("id", "").c_str(), c.value("date", "").c_str(),
                        c.value("category", "").c_str(),
                        c.value("satisfaction", 0),
                        c.value("description", "").c_str());
    }
}

void ConsoleReporter::onFinish()
{
    std::printf("\n===== 分析完成（详见 output/report.md 与 CSV）=====\n");
}
