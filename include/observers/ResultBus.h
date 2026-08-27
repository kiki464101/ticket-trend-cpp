#ifndef RESULTBUS_H
#define RESULTBUS_H

#include <vector>

#include "observers/IObserver.h"

// 结果总线（观察者模式中的"被观察者"）
// 指标算完 → publish 广播给所有观察者；run 结束 → finish 通知落盘
class ResultBus {
public:
    void subscribe(IObserver* observer) { m_observers.push_back(observer); }

    void publish(const MetricResult& result) const
    {
        for (auto* o : m_observers)
            o->onMetric(result);
    }

    void finish() const
    {
        for (auto* o : m_observers)
            o->onFinish();
    }

private:
    std::vector<IObserver*> m_observers;
};

#endif // RESULTBUS_H
