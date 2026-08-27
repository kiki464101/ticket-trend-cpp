#ifndef TICKET_H
#define TICKET_H

#include <chrono>
#include <optional>
#include <string>
#include <vector>

// 工单数据模型（对应 data/task5_ticket_fields.md）
struct Ticket {
    std::string id;                          // ticket_id
    std::chrono::system_clock::time_point created;  // created_at (YYYY-MM-DD HH:MM)
    std::string category;                    // 问题分类（退款退货/物流查询/商品咨询/账号问题/支付问题/投诉）
    std::string priority;                    // 高/中/低
    std::optional<double> resolveHours;      // resolution_time_hours；未解决/缺失 → nullopt
    std::optional<int> satisfaction;         // satisfaction 1-5；缺失 → nullopt
    std::string channel;                     // 在线/电话/邮件
    bool resolved = false;                   // is_resolved
    std::string description;                 // 用户原文（仅归因参考，不参与数值计算）
};

// 加载结果：数据 + 容错统计
struct LoadResult {
    std::vector<Ticket> tickets;
    int skippedBadTime = 0;      // created_at 解析失败被丢弃的条数
    int missingResolve = 0;      // resolveHours 缺失条数
    int missingSatisfaction = 0; // satisfaction 缺失条数
    int missingCategory = 0;     // category 为空条数
    int missingPriority = 0;     // priority 为空条数
    int missingChannel = 0;      // channel 为空条数
};

// 从 JSON 文件加载工单（容错：坏时间丢弃，其余缺失置 nullopt 并计数）
LoadResult loadTickets(const std::string& path);

// 时间点 → "YYYY-MM-DD" 日期键（趋势/热力图分组用）
std::string dateKey(const std::chrono::system_clock::time_point& tp);

#endif // TICKET_H
