#pragma once
// Razer Nari Essential: battery percent from the voltage in the Avnera reply.
// The headset's own percent byte only moves in steps (100, 80, 50, 30, 10), so the level could sit at
// 80% for days and then drop to 50%. The voltage in the same reply falls smoothly.
// Points from a user's Nari Essential (1532:051E), December 2026, on battery:
// 4128 mV = 100%, 3672 mV = 50%, 3600 mV = 30%, 3480 mV = 10%. The points between 4128 and 3672 mV
// follow the usual Li-ion discharge curve; below 3480 mV the cell is close to its cut-off.

#include <cstddef>

namespace razer_nari {

inline int PercentFromMillivolts(int mv) {
    struct Point { int mv, pct; };
    static constexpr Point kCurve[] = {
        { 4128, 100 }, { 4000, 87 }, { 3900, 76 }, { 3800, 65 }, { 3740, 57 }, { 3672, 50 },
        { 3600, 30 },  { 3480, 10 }, { 3400, 4 },  { 3350, 0 },
    };
    if (mv <= 0) return -1;
    if (mv >= kCurve[0].mv) return 100;
    for (size_t i = 1; i < sizeof(kCurve) / sizeof(kCurve[0]); ++i) {
        const Point hi = kCurve[i - 1], lo = kCurve[i];
        if (mv >= lo.mv) return lo.pct + ((mv - lo.mv) * (hi.pct - lo.pct) + (hi.mv - lo.mv) / 2) / (hi.mv - lo.mv);
    }
    return 0;
}

}  // namespace razer_nari
