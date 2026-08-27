#ifndef MARKDOWNREPORTER_H
#define MARKDOWNREPORTER_H

#include <map>
#include <string>

#include "observers/IObserver.h"

// 观察者3：Markdown 报告（output/report.md，数字自动填充，归因留人工补充占位）
class MarkdownReporter : public IObserver {
public:
    explicit MarkdownReporter(std::string outDir)
        : m_outDir(std::move(outDir))
    {
    }

    void onMetric(const MetricResult& result) override;
    void onFinish() override;

private:
    std::string m_outDir;
    std::map<std::string, MetricResult> m_results;   // 汇总所有指标结果
};

#endif // MARKDOWNREPORTER_H
