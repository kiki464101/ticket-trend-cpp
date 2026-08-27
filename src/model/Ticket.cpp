#include "model/Ticket.h"

#include <nlohmann/json.hpp>

#include <cstdio>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>

using json = nlohmann::json;

// 解析 "YYYY-MM-DD HH:MM"（非 ISO8601，用 std::get_time 手动解析）
static bool parseCreatedAt(const std::string& s,
                           std::chrono::system_clock::time_point& out)
{
    std::tm tm{};
    std::istringstream ss(s);
    ss >> std::get_time(&tm, "%Y-%m-%d %H:%M");
    if (ss.fail())
        return false;
    tm.tm_isdst = -1;
    out = std::chrono::system_clock::from_time_t(std::mktime(&tm));
    return true;
}

std::string dateKey(const std::chrono::system_clock::time_point& tp)
{
    const std::time_t t = std::chrono::system_clock::to_time_t(tp);
    std::tm tm{};
#ifdef _MSC_VER
    localtime_s(&tm, &t);   // MSVC 安全版本
#else
    tm = *std::localtime(&t);
#endif
    char buf[16]{};
    std::strftime(buf, sizeof(buf), "%Y-%m-%d", &tm);
    return std::string(buf);
}

LoadResult loadTickets(const std::string& path)
{
    LoadResult res;
    std::ifstream f(path);
    if (!f.is_open()) {
        std::fprintf(stderr, "[model] 无法打开数据文件: %s\n", path.c_str());
        return res;
    }

    json arr;
    try {
        arr = json::parse(f);
    } catch (const json::parse_error& e) {
        std::fprintf(stderr, "[model] JSON 解析失败: %s\n", e.what());
        return res;
    }
    if (!arr.is_array()) {
        std::fprintf(stderr, "[model] 顶层应为 JSON 数组\n");
        return res;
    }

    for (const auto& el : arr) {
        if (!el.is_object())
            continue;

        Ticket t;
        t.id = el.value("ticket_id", "");

        // 时间是趋势分析的命脉：解析失败宁可丢弃该条
        const std::string createdStr = el.value("created_at", "");
        if (createdStr.empty() || !parseCreatedAt(createdStr, t.created)) {
            res.skippedBadTime++;
            continue;
        }

        t.category    = el.value("category", "");
        t.priority    = el.value("priority", "");
        t.channel     = el.value("channel", "");
        t.description = el.value("description", "");
        t.resolved    = el.value("is_resolved", false);

        if (el.contains("resolution_time_hours")
            && el["resolution_time_hours"].is_number()) {
            t.resolveHours = el["resolution_time_hours"].get<double>();
        } else {
            res.missingResolve++;
        }

        if (el.contains("satisfaction") && el["satisfaction"].is_number()) {
            t.satisfaction = el["satisfaction"].get<int>();
        } else {
            res.missingSatisfaction++;
        }

        if (t.category.empty()) res.missingCategory++;
        if (t.priority.empty()) res.missingPriority++;
        if (t.channel.empty())  res.missingChannel++;

        res.tickets.push_back(std::move(t));
    }
    return res;
}
