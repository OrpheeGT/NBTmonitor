// SPDX-License-Identifier: GPL-3.0-only
// an engine unit that answers through its lists only and refuses some requests for a moment: every value comes back
#include "apps/dpf/reader/test_list_host.hpp"

namespace {
using namespace list_test;

// the unit's reply to one request, a value asked by itself being refused
std::vector<uint8_t> listed_only(Unit& unit, const std::vector<uint8_t>& ask) {
    const unsigned did = (unsigned(ask[10]) << 8) | ask[11];
    return ask[9] == 0x22 && did != 0xF302 && did != 0xF303 ? Unit::no(0x22, 0x31) : unit.answer(ask);
}

bool fresh(const Samples& out, mask_t page, long long now_ms) {
    for (unsigned i = 0; i < metric_count; ++i)
        if ((page & bit(i)) && out.at[i].stamp_ms + 2000 < uint64_t(now_ms)) return false;
    return true;
}

// after the first requests some are refused for the reason given; whether the page is whole 20 s later
bool back(mask_t page, unsigned first, unsigned count, unsigned nrc) {
    Table table;
    Unit unit;
    Session s(table);
    Samples out;
    long long end_ms = 600000;  // ten minutes for the refusals to be sent
    unsigned asked = 0;
    for (long long time = 1000; time < end_ms; time += 20) {
        if (!s.queue(page, time) || !s.begin(page, time)) continue;
        const unsigned did = s.spec().did;
        const std::vector<uint8_t> ask = request(did, s.spec().width);
        const bool refuse = asked >= first && asked < first + count;
        if (++asked == first + count) end_ms = time + 20000;
        const std::vector<uint8_t> frame = wrap(did, refuse ? Unit::no(ask[9], nrc) : listed_only(unit, ask));
        s.receive(&frame[0], frame.size(), time + 5);
        s.sent(true, time + 8);
        s.take(out, time + 10);
        time += 30;
    }
    return asked >= first + count && s.status() == kOk && fresh(out, page, end_ms);
}

// 22 is a unit that cannot answer now, 21 a busy one; an engine that starts may refuse a few requests or a hundred
void testPassing(mask_t page) {
    for (unsigned first = 0; first < 24; ++first) {
        assert(back(page, first, 1, 0x22) && back(page, first, 3, 0x21));
        assert(back(page, first, 12, 0x22) && back(page, first, 120, 0x22));
    }
}

// one that says it does not have any of them: the lists are given up and tried again
void testGivenUp(mask_t page) {
    for (unsigned first = 0; first < 24; ++first) assert(back(page, first, 120, 0x31));
}
}

int main() {
    testPassing(engine);
    testPassing(battery & ~bit(battery_soc));
    testGivenUp(engine);
    puts("DPF reader passing refusal checks passed");
}
