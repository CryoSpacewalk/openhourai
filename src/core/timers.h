// Rolling-average debug timer for the menu's "avg mmi: ... (st: ...)" display.
#pragma once

#include <cstddef>
#include <deque>

struct RollingAvg {
    std::deque<double> samples;
    size_t maxSamples = 50;
    double sum = 0.0;

    void Add(double v);
    double Average() const { return samples.empty() ? 0.0 : sum / static_cast<double>(samples.size()); }
};

extern RollingAvg g_tickTimerClock;
extern RollingAvg g_buildTimer;
