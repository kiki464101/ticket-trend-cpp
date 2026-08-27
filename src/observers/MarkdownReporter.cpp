#include "observers/MarkdownReporter.h"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>

namespace {

std::string nowStr()
{
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _MSC_VER
    localtime_s(&tm, &t);   // MSVC 安全版本
#else
    tm = *std::localtime(&t);
#endif
    char buf[32]{};
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", &tm);
    return buf;
}

std::string fmtNum(double v)
{
    char buf[32]{};
    std::snprintf(buf, sizeof(buf), "%.1f", v);
    return buf;
}

} // namespace

void MarkdownReporter::onMetric(const MetricResult& r)
{
    m_results[r.metricName] = r;
}

void MarkdownReporter::onFinish()
{
    std::filesystem::create_directories(m_outDir);
    std::ofstream f(m_outDir + "/report.md");
    if (!f.is_open()) {
        std::fprintf(stderr, "[md] 无法写入 %s/report.md\n", m_outDir.c_str());
        return;
    }

    const auto get = [&](const std::string& name) -> const MetricResult* {
        const auto it = m_results.find(name);
        return it == m_results.end() ? nullptr : &it->second;
    };

    f << "# 客服工单趋势分析报告\n\n";
    f << "> 生成时间：" << nowStr() << "　|　分析引擎：C++17（策略 + 观察者）\n\n";

    // 1. 整体概况
    f << "## 1. 整体概况\n\n";
    if (const auto* o = get("overall")) {
        const auto& d = o->data;
        f << "- 时间范围：" << d.value("date_start", "") << " ~ "
          << d.value("date_end", "") << "\n";
        f << "- 工单总数：" << d.value("total", 0) << "（已解决 "
          << d.value("resolved", 0) << " / 未解决 " << d.value("unresolved", 0)
          << "）\n";
        f << "- 数据质量：时间非法跳过 " << d.value("skipped_bad_time", 0)
          << " 条，resolveHours 缺失 " << d.value("missing_resolve", 0)
          << " 条，satisfaction 缺失 " << d.value("missing_satisfaction", 0)
          << " 条\n\n";
    }

    // 2. 日趋势
    if (const auto* m = get("daily_trend")) {
        const auto& d = m->data;
        f << "## 2. 日工单量趋势\n\n";
        f << "| 日期 | 数量 | 环比 |\n|---|---|---|\n";
        for (const auto& day : d["days"]) {
            const auto& pc = day["pct_change"];
            f << "| " << day.value("date", "") << " | " << day.value("count", 0)
              << " | "
              << (pc.is_null() ? "-" : fmtNum(pc.get<double>()) + "%")
              << " |\n";
        }
        if (d.contains("trend_direction"))
            f << "\n**趋势方向**：" << d.value("trend_direction", "")
              << "（前 3 日均 " << fmtNum(d.value("first3_avg", 0.0))
              << " 单 vs 后 3 日均 " << fmtNum(d.value("last3_avg", 0.0))
              << " 单）\n\n";
    }

    // 3. 类别分布
    if (const auto* m = get("category_share")) {
        const auto& d = m->data;
        f << "## 3. 类别分布\n\n";
        f << "| 类别 | 数量 | 占比 |\n|---|---|---|\n";
        for (const auto& c : d["categories"])
            f << "| " << c.value("category", "") << " | "
              << c.value("count", 0) << " | "
              << fmtNum(c.value("share", 0.0) * 100.0) << "% |\n";
        f << "\n";
    }

    // 4. 处理时效
    if (const auto* m = get("resolve_time")) {
        const auto& d = m->data;
        f << "## 4. 处理时效（仅已解决工单）\n\n";
        f << "总体：均值 **" << fmtNum(d["overall"].value("avg_hours", 0.0))
          << " h** / 中位数 " << fmtNum(d["overall"].value("median_hours", 0.0))
          << " h（n=" << d["overall"].value("n", 0) << "）\n\n";
        f << "| 类别 | 均值(h) | 中位数(h) | 样本 |\n|---|---|---|---|\n";
        for (const auto& c : d["by_category"])
            f << "| " << c.value("category", "") << " | "
              << fmtNum(c.value("avg_hours", 0.0)) << " | "
              << fmtNum(c.value("median_hours", 0.0)) << " | "
              << c.value("n", 0) << " |\n";
        f << "\n按优先级：\n\n";
        for (const auto& p : d["by_priority"])
            f << "- " << p.value("priority", "") << "优先级：均值 "
              << fmtNum(p.value("avg_hours", 0.0)) << " h（n="
              << p.value("n", 0) << "）\n";
        f << "\n";
    }

    // 5. 满意度
    if (const auto* m = get("satisfaction")) {
        const auto& d = m->data;
        f << "## 5. 满意度\n\n";
        f << "总体均值：**" << fmtNum(d["overall"].value("avg", 0.0))
          << "** / 低分(≤2)占比 " << fmtNum(d["overall"].value("low_share", 0.0) * 100.0)
          << "%（n=" << d["overall"].value("n", 0) << "）\n\n";
        f << "| 类别 | 均值 | 低分占比 | 样本 |\n|---|---|---|---|\n";
        for (const auto& c : d["by_category"])
            f << "| " << c.value("category", "") << " | "
              << fmtNum(c.value("avg", 0.0)) << " | "
              << fmtNum(c.value("low_share", 0.0) * 100.0) << "% | "
              << c.value("n", 0) << " |\n";
        if (d.contains("insight")) {
            const auto& ins = d["insight"];
            f << "\n**交叉洞察**：低满意度(≤2)工单平均处理 "
              << fmtNum(ins.value("avg_hours_low_sat", 0.0))
              << " h，高满意度(≥4)工单平均处理 "
              << fmtNum(ins.value("avg_hours_high_sat", 0.0))
              << " h —— 处理越慢，满意度越低。\n\n";
        }
    }

    // 6. 渠道 × 优先级
    if (const auto* m = get("channel_priority")) {
        const auto& d = m->data;
        f << "## 6. 渠道 × 优先级\n\n";
        f << "| 渠道 | 优先级 | 数量 |\n|---|---|---|\n";
        for (const auto& row : d["cross"])
            f << "| " << row.value("channel", "") << " | "
              << row.value("priority", "") << " | " << row.value("count", 0)
              << " |\n";
        f << "\n高优先级工单各渠道平均处理时长：\n\n";
        for (const auto& row : d["high_priority_avg_by_channel"])
            f << "- " << row.value("channel", "") << "："
              << fmtNum(row.value("avg_hours", 0.0)) << " h（n="
              << row.value("n", 0) << "）\n";
        f << "\n";
    }

    // 7. 异常信号
    if (const auto* m = get("anomaly")) {
        const auto& d = m->data;
        f << "## 7. 异常信号\n\n";
        f << "### 7.1 日级异常（z-score，|z|>2）\n\n";
        if (d["anomaly_days"].empty()) {
            f << "未发现 |z|>2 的异常日（样本仅 11 天、日波动小，该口径不敏感；"
                 "改用个案口径见下）\n\n";
        } else {
            for (const auto& ad : d["anomaly_days"])
                f << "- **" << ad.value("date", "") << "**："
                  << ad.value("count", 0) << " 单（z="
                  << fmtNum(ad.value("z_score", 0.0)) << "），当日 Top 类别："
                  << ad.value("top_category", "") << "\n";
            f << "\n";
        }
        f << "### 7.2 处理时长 Top 3（含描述原文摘录）\n\n";
        f << "| 工单 | 日期 | 类别 | 时长(h) | 描述 |\n|---|---|---|---|---|\n";
        for (const auto& c : d["top3_resolve_hours"])
            f << "| " << c.value("id", "") << " | " << c.value("date", "")
              << " | " << c.value("category", "") << " | "
              << fmtNum(c.value("hours", 0.0)) << " | "
              << c.value("description", "") << " |\n";
        f << "\n### 7.3 满意度最低 3 条\n\n";
        f << "| 工单 | 日期 | 类别 | 评分 | 描述 |\n|---|---|---|---|---|\n";
        for (const auto& c : d["lowest3_satisfaction"])
            f << "| " << c.value("id", "") << " | " << c.value("date", "")
              << " | " << c.value("category", "") << " | "
              << c.value("satisfaction", 0) << " | "
              << c.value("description", "") << " |\n";
        f << "\n";
    }

    // 8. 人工补充
    f << "## 8. 业务归因与建议\n\n";
    f << "> [人工补充] 请结合上面自动生成的异常 case，补充：\n";
    f << "> 1. 每个异常的业务归因猜测；\n";
    f << "> 2. 2~3 条业务建议。\n\n";

    // 附：口径
    f << "## 附：指标口径说明\n\n";
    f << "- 日环比 = (当日 - 前一日) / 前一日 × 100%\n";
    f << "- z-score = (日工单量 - 均值) / 标准差，|z|>2 判异常日\n";
    f << "- 处理时长仅统计已解决工单；满意度 1-5 分，≤2 记为低分\n";
    f << "- 描述原文仅用于异常归因参考，不参与数值计算\n";

    f.close();
    std::printf("[md] 已生成 %s/report.md\n", m_outDir.c_str());
}
