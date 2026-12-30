// SPDX-License-Identifier: GPL-3.0-only
// a page left open over a stop of the engine: its program comes back without the driver leaving the page
#undef NDEBUG
#include "platform/sport-page/program.hpp"
#include <assert.h>
#include <stdio.h>

int main() {
    using sport_page::Program;
    Program program;
    program.enter(1000);
    uint64_t now = 1000;
    for (; now < 100000; now += 150) assert(!program.due(now, true));  // it brings readings: left alone
    unsigned starts = 0;
    uint64_t first = 0;
    const uint64_t ended = now;
    for (; now < ended + 600000; now += 150)
        if (program.due(now, false)) {
            if (!starts++) first = now - ended;
        }
    assert(first >= Program::wait_ms - 150u && first <= Program::wait_ms + 150u);
    assert(starts >= 9 && starts <= 12);  // ten minutes of a silent car: about one a minute
    // the car answers, then falls silent again: the short pause counts anew
    assert(!program.due(now, true) && !program.due(now + Program::wait_ms - 1, false));
    assert(program.due(now + Program::wait_ms, false));
    puts("app program restarts passed");
}
