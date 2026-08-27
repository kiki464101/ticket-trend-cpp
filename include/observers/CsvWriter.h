#ifndef CSVWRITER_H
#define CSVWRITER_H

#include <string>

#include "observers/IObserver.h"

// 观察者2：CSV 输出（daily.csv / category.csv / resolve.csv / satisfaction.csv）
class CsvWriter : public IObserver {
public:
    explicit CsvWriter(std::string outDir)
        : m_outDir(std::move(outDir))
    {
    }

    void onMetric(const MetricResult& result) override;
    void onFinish() override;

private:
    std::string m_outDir;
};

#endif // CSVWRITER_H
