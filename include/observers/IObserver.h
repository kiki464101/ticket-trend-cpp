#ifndef IOBSERVER_H
#define IOBSERVER_H

#include "metrics/IMetric.h"

// 观察者接口：订阅指标结果（Console / CSV / Markdown 各一份实现）
class IObserver {
public:
    virtual ~IObserver() = default;
    virtual void onMetric(const MetricResult& result) = 0;
    virtual void onFinish() = 0;   // 全部指标计算完毕（报告类在此统一落盘）
};

#endif // IOBSERVER_H
