// SPDX-License-Identifier: GPL-3.0-only
// the welcome page's car: what the vehicle data says is lit and open
#include "apps/dpf/page/car.hpp"
#include <assert.h>

using namespace dpf_page;

static void car() {
    Car seen;
    assert(!seen.lights() && !seen.doors() && !seen.report());
    seen.deliver(Car::lamps, "{\"lights\":{\"brights\":0,\"parking\":1,\"frontFog\":0,\"rearFog\":0}}");
    assert(seen.lights() && strstr(seen.report(), "parking") && !seen.report());
    seen.deliver(Car::lamps, "{\"lights\":{\"brights\":0,\"parking\":0}}");
    assert(!seen.lights());
    // 2 is a door the car does not have
    seen.deliver(Car::doors_feed, "{\"doors\":{\"driver\":0,\"passenger\":1,\"driverRear\":2,\"passengerRear\":1}}");
    assert(seen.doors() == 10);
    seen.deliver(Car::doors_feed, 0);
    assert(seen.doors() == 10);
    seen.deliver(Car::trunk, "{\"trunk\":1}");
    seen.deliver(Car::lid, "{\"lid\":1}");
    assert(seen.boot() && seen.hood());
    seen.deliver(Car::lid, "{\"lid\":0}");
    assert(seen.boot() && !seen.hood());
}

// the car reports only the switch: the flashing is timed from that moment
static void switched() {
    Car seen;
    assert(!seen.due_ms(500) && !seen.changed());
    seen.deliver(Car::indicator, "{\"turnSignal\":3}", 1000);
    assert(seen.changed() && !seen.changed());
    // half a flash after the word, then dark and lit in turn
    assert(seen.turns() == 3 && !seen.lit(1000) && !seen.lit(1349) && seen.lit(1350) == 3 && !seen.lit(1700));
    assert(seen.lit(2050) == 3 && seen.due_ms(1000) == 350 && seen.due_ms(1340) == 10 && seen.due_ms(1600) == 100);
    // the same word again, as the answer to a question, moves nothing
    seen.deliver(Car::indicator, "{\"turnSignal\":3}", 1900);
    assert(!seen.changed() && !seen.lit(1900) && seen.lit(2100) == 3);
    seen.deliver(Car::indicator, "{\"turnSignal\":0}", 5000);
    assert(seen.changed() && !seen.turns() && seen.lit(5000) == 3 && !seen.lit(5350) && !seen.due_ms(5350));
    seen.deliver(Car::indicator, "{\"turnSignal\":1}", 9000);
    assert(!seen.lit(9000) && seen.lit(9350) == 1);
    // a text that stays the same does not use up the log, so a later change still reaches it
    seen.report();
    for (unsigned i = 0; i < 100; ++i) seen.deliver(Car::indicator, "{\"turnSignal\":1}", 9100 + i);
    seen.deliver(Car::indicator, "{\"turnSignal\":2}", 9500);
    assert(seen.turns() == 2 && strstr(seen.report(), "turnSignal\":2"));
}

// the car reports every flash: the picture runs from its "on" to its "off", both half a flash later
static void reported() {
    Car seen;
    seen.deliver(Car::indicator, "{\"turnSignal\":3}", 1000);
    seen.deliver(Car::indicator, "{\"turnSignal\":0}", 1400);
    seen.deliver(Car::indicator, "{\"turnSignal\":3}", 1800);
    assert(!seen.lit(1800) && seen.lit(2150) == 3 && seen.lit(2600) == 3 && seen.due_ms(2150) == 700);
    seen.deliver(Car::indicator, "{\"turnSignal\":0}", 2260);
    assert(seen.lit(2609) == 3 && !seen.lit(2610) && !seen.due_ms(2610));
    seen.deliver(Car::indicator, "{\"turnSignal\":3}", 2650);
    assert(!seen.lit(2650) && seen.lit(3000) == 3);
}

int main() {
    car();
    switched();
    reported();
    puts("DPF car passed");
}
