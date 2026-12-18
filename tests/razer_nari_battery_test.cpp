#include "../src/drivers/razer_nari_battery.h"

#include <cassert>
#include <cstdio>

int main() {
    using razer_nari::PercentFromMillivolts;

    // Readings from a user's Nari Essential land on the headset's own steps.
    assert(PercentFromMillivolts(4128) == 100);
    assert(PercentFromMillivolts(3672) == 50);
    assert(PercentFromMillivolts(3600) == 30);
    assert(PercentFromMillivolts(3480) == 10);

    // Between the steps the level moves smoothly instead of jumping.
    assert(PercentFromMillivolts(3640) > 30 && PercentFromMillivolts(3640) < 50);
    assert(PercentFromMillivolts(3900) > 50 && PercentFromMillivolts(3900) < 100);

    // Edges: above full, below cut-off and no voltage.
    assert(PercentFromMillivolts(4250) == 100);
    assert(PercentFromMillivolts(3200) == 0);
    assert(PercentFromMillivolts(0) == -1);

    // Never rises as the voltage falls.
    int last = 100;
    for (int mv = 4200; mv >= 3200; mv -= 5) {
        const int pct = PercentFromMillivolts(mv);
        assert(pct >= 0 && pct <= 100 && pct <= last);
        last = pct;
    }

    std::puts("Razer Nari battery tests passed");
    return 0;
}
