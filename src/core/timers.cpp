#include "core/timers.h"

RollingAvg g_tickTimerClock;
RollingAvg g_buildTimer;

void RollingAvg::Add(double v) {
    samples.push_back(v);
    sum += v;
    if (samples.size() > maxSamples) {
        sum -= samples.front();
        samples.pop_front();
    }
}
