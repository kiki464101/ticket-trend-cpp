#ifndef CONSOLEREPORTER_H
#define CONSOLEREPORTER_H

#include "observers/IObserver.h"

// 观察者1：终端汇总报告
class ConsoleReporter : public IObserver {
public:
    void onMetric(const MetricResult& result) override;
    void onFinish() override;
};

#endif // CONSOLEREPORTER_H
