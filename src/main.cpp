// Stage 2 探查程序：加载数据并输出字段结构、条数、类别枚举、时间跨度、缺失情况
#include "model/Ticket.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>

int main(int argc, char* argv[])
{
    const std::string dataPath = (argc > 1) ? argv[1]
                                            : "data/task5_tickets.json";

    const LoadResult res = loadTickets(dataPath);
    if (res.tickets.empty()) {
        std::fprintf(stderr, "加载失败或无有效数据\n");
        return 1;
    }

    std::printf("===== 数据探查 =====\n");
    std::printf("加载: %zu 条\n", res.tickets.size());

    std::map<std::string, int> byCategory, byPriority, byChannel;
    std::set<std::string> dates;
    int resolved = 0, unresolved = 0;
    int satSum = 0, satN = 0, resolveSum = 0, resolveN = 0;

    for (const auto& t : res.tickets) {
        byCategory[t.category]++;
        byPriority[t.priority]++;
        byChannel[t.channel]++;
        dates.insert(dateKey(t.created));
        if (t.resolved) resolved++; else unresolved++;
        if (t.satisfaction) { satSum += *t.satisfaction; satN++; }
        if (t.resolveHours) { resolveSum += static_cast<int>(*t.resolveHours); resolveN++; }
    }

    std::printf("时间范围: %s ~ %s (%zu 天)\n",
                dates.empty() ? "-" : dates.begin()->c_str(),
                dates.empty() ? "-" : dates.rbegin()->c_str(),
                dates.size());
    std::printf("已解决: %d / 未解决: %d\n", resolved, unresolved);
    std::printf("\n类别分布:\n");
    for (const auto& [k, v] : byCategory)
        std::printf("  %s: %d\n", k.c_str(), v);
    std::printf("\n优先级分布:\n");
    for (const auto& [k, v] : byPriority)
        std::printf("  %s: %d\n", k.c_str(), v);
    std::printf("\n渠道分布:\n");
    for (const auto& [k, v] : byChannel)
        std::printf("  %s: %d\n", k.c_str(), v);
    if (satN) std::printf("\n平均满意度: %.2f (n=%d)\n", 1.0 * satSum / satN, satN);
    if (resolveN) std::printf("平均处理时长: %.1f 小时 (n=%d)\n",
                              1.0 * resolveSum / resolveN, resolveN);

    std::printf("\n数据质量:\n");
    std::printf("  时间解析失败跳过: %d\n", res.skippedBadTime);
    std::printf("  resolveHours 缺失: %d\n", res.missingResolve);
    std::printf("  satisfaction 缺失: %d\n", res.missingSatisfaction);
    std::printf("  category 缺失: %d\n", res.missingCategory);
    std::printf("  priority 缺失: %d\n", res.missingPriority);
    std::printf("  channel 缺失: %d\n", res.missingChannel);
    return 0;
}
