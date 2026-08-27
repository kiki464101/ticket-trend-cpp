#include "observers/CsvWriter.h"

#include <cstdio>
#include <filesystem>
#include <fstream>

void CsvWriter::onMetric(const MetricResult& r)
{
    const auto& d = r.data;
    std::filesystem::create_directories(m_outDir);

    if (r.metricName == "daily_trend") {
        std::ofstream f(m_outDir + "/daily.csv");
        f << "date,count,pct_change\n";
        for (const auto& day : d["days"]) {
            const auto& pc = day["pct_change"];
            f << day.value("date", "") << "," << day.value("count", 0)
              << "," << (pc.is_null() ? "" : std::to_string(pc.get<double>()))
              << "\n";
        }
        std::printf("[csv] 已写 %s/daily.csv\n", m_outDir.c_str());
    } else if (r.metricName == "category_share") {
        // 长表格式：date,category,count（plot.py 按 category×date pivot 做热力图）
        std::ofstream f(m_outDir + "/category.csv");
        f << "date,category,count\n";
        for (const auto& row : d["daily"])
            f << row.value("date", "") << "," << row.value("category", "")
              << "," << row.value("count", 0) << "\n";
        std::printf("[csv] 已写 %s/category.csv\n", m_outDir.c_str());
    } else if (r.metricName == "resolve_time") {
        std::ofstream f(m_outDir + "/resolve.csv");
        f << "category,avg_hours,median_hours,n\n";
        for (const auto& c : d["by_category"])
            f << c.value("category", "") << "," << c.value("avg_hours", 0.0)
              << "," << c.value("median_hours", 0.0) << "," << c.value("n", 0)
              << "\n";
        std::printf("[csv] 已写 %s/resolve.csv\n", m_outDir.c_str());
    } else if (r.metricName == "satisfaction") {
        std::ofstream f(m_outDir + "/satisfaction.csv");
        f << "category,avg,low_share,n\n";
        for (const auto& c : d["by_category"])
            f << c.value("category", "") << "," << c.value("avg", 0.0)
              << "," << c.value("low_share", 0.0) << "," << c.value("n", 0)
              << "\n";
        std::printf("[csv] 已写 %s/satisfaction.csv\n", m_outDir.c_str());
    }
}

void CsvWriter::onFinish()
{
}
