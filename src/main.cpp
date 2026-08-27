// 客服工单趋势分析 —— main 只做依赖组装（无业务逻辑）
#include "engine/AnalysisEngine.h"
#include "metrics/AnomalyMetric.h"
#include "metrics/CategoryShareMetric.h"
#include "metrics/ChannelPriorityMetric.h"
#include "metrics/DailyTrendMetric.h"
#include "metrics/ResolveTimeMetric.h"
#include "metrics/SatisfactionMetric.h"
#include "observers/ConsoleReporter.h"
#include "observers/CsvWriter.h"
#include "observers/MarkdownReporter.h"
#include "observers/ResultBus.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>

#ifdef _WIN32
#include <windows.h>   // SetConsoleOutputCP：Windows 控制台编码适配
#endif

// --verify 自检：校验产物完整性与数据一致性（canonical 测试入口）
static int verifyOutputs(int total)
{
    int fail = 0, checks = 0;
    const auto check = [&fail, &checks](bool ok, const char* msg) {
        ++checks;
        std::printf("%s %s\n", ok ? "  PASS:" : "  FAIL:", msg);
        if (!ok)
            ++fail;
    };

    auto sumCsv = [](const char* path, int col) {
        int sum = 0;
        std::ifstream f(path);
        std::string line;
        std::getline(f, line);               // 跳过表头
        while (std::getline(f, line)) {
            std::size_t pos = 0;
            for (int i = 0; i < col; ++i) {
                pos = line.find(',', pos);
                if (pos == std::string::npos) break;
                ++pos;
            }
            if (pos != std::string::npos && pos < line.size())
                sum += std::atoi(line.c_str() + pos);
        }
        return sum;
    };

    check(sumCsv("output/daily.csv", 1) == total, "daily.csv 日合计 == 总工单数");
    check(sumCsv("output/category.csv", 2) == total, "category.csv 合计 == 总工单数");
    {
        std::ifstream f("output/report.md");
        check(f.good() && f.peek() != std::ifstream::traits_type::eof(),
              "report.md 存在且非空");
    }
    std::printf("\nSELF-TEST %s (%d/%d checks)\n",
                fail == 0 ? "PASS" : "FAIL", checks - fail, checks);
    return fail == 0 ? 0 : 1;
}

int main(int argc, char* argv[])
{
#ifdef _WIN32
    // 程序输出 UTF-8，Windows 控制台默认 GBK(936) 会乱码；切换为 UTF-8
    SetConsoleOutputCP(CP_UTF8);
#endif

    bool verifyMode = false;
    std::string dataPath = "data/task5_tickets.json";
    if (argc > 1 && std::string(argv[1]) == "--verify") {
        verifyMode = true;
        if (argc > 2)
            dataPath = argv[2];
    } else if (argc > 1) {
        dataPath = argv[1];
    }

    // ── 组装：总线 + 观察者 ─────────────────────────────
    ResultBus bus;
    ConsoleReporter console;
    CsvWriter csv("output");
    MarkdownReporter md("output");

    bus.subscribe(&console);
    bus.subscribe(&csv);
    bus.subscribe(&md);

    // ── 组装：引擎 + 指标（新增指标 = 新增类 + 一行注册）──
    AnalysisEngine engine(bus);
    DailyTrendMetric daily;
    CategoryShareMetric category;
    ResolveTimeMetric resolve;
    SatisfactionMetric satisfaction;
    AnomalyMetric anomaly;
    ChannelPriorityMetric channel;

    engine.addMetric(&daily);
    engine.addMetric(&category);
    engine.addMetric(&resolve);
    engine.addMetric(&satisfaction);
    engine.addMetric(&anomaly);
    engine.addMetric(&channel);

    // ── 运行 ────────────────────────────────────────────
    if (!engine.loadData(dataPath)) {
        std::fprintf(stderr, "加载数据失败，请检查路径: %s\n", dataPath.c_str());
        return 1;
    }
    engine.run();
    return verifyMode ? verifyOutputs(static_cast<int>(engine.loadResult().tickets.size()))
                      : 0;
}
