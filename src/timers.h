// Rolling-average debug timer behind the menu's "avg mmi: ... (st: ...)" line.
// Layout (MSVC x86): std::deque<double> +0x00..+0x13 (proxy, map, mapsize, off, size), maxSamples +0x14, sum +0x18.
// Instances: 0x1005c1a0 ("avg mmi") and 0x1005bf30 ("st"), both constructed with maxSamples = 50
// (initializers 0x10001640 / 0x10001680, atexit dtors 0x10049b30 / 0x10049b40 -> deque dtor FUN_1000ed20).
#pragma once
#include <deque>

struct RollingAvg {
    std::deque<double> samples;
    size_t maxSamples = 50;
    double sum = 0.0;

    // FUN_10002be0: defined out of line in TU A (modules/helpers.cpp, right after Timestamp), where the original emits it.
    void Add(double v);
    // Inlined at the menu call site (0x1000d549..): 0 when empty, else sum / size (unsigned -> double).
    double Average() const { return samples.empty() ? 0.0 : sum / samples.size(); }
};

extern RollingAvg g_curMmiTimer;   // 0x1005c1a0
extern RollingAvg s_stTimer;    // 0x1005bf30
