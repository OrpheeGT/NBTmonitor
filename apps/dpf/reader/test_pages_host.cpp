// SPDX-License-Identifier: GPL-3.0-only
// the values of the other pages: another width is not an error, and their refusal never asks for a session
#include "apps/dpf/reader/test_session_host.hpp"
#include <string>

namespace {
using namespace session_test;

const std::vector<uint8_t> bad(denied, denied + sizeof denied);
const dpf::mask_t engine = dpf::bit(dpf::rpm) | dpf::bit(dpf::coolant);

// the value in one byte more than the table says: left out, logged with the reply, and the session goes on
void testWidth() {
    Table table = direct();
    Session s(table);
    Samples out;
    Spec wide = table.at[dpf::rpm];
    wide.width = 4;
    assert(read(s, out, reply(table.at[dpf::soot], 1861), 500, dpf::bit(dpf::soot)));
    for (unsigned i = 0; i < 2 * kMaxErrors; ++i) {
        assert(read(s, out, reply(wide, 9000), 1000 + 1000 * i, dpf::bit(dpf::rpm)));
        assert(std::string(s.event().error) == "width" && s.event().size == 16 && !out.at[dpf::rpm].stamp_ms);
    }
    assert(s.status() == kOk);
}

// after the filter answered, a page whose values are all refused waits and asks again, without a session
void testRefusedPage() {
    Table table = direct();
    Session s(table);
    Samples out;
    assert(read(s, out, reply(table.at[dpf::soot], 1861), 1000, dpf::bit(dpf::soot)));
    assert(read(s, out, bad, 2000, engine) && read(s, out, bad, 3000, engine));
    assert(!s.queue(engine, 4000) && !s.queue(engine, 2000 + kAgainMs - 1));
    assert(s.queue(engine, 3000 + kAgainMs) && !s.event().wake && s.spec().did == 0x427F);
}

// nothing has answered yet: whatever the page, the filter's six are asked first, then the extended session
void testNothingYet() {
    Table table = direct();
    Session s(table);
    Samples out;
    for (unsigned i = 0; i < 12; ++i) {
        assert(read(s, out, bad, 1000 + 500 * i, engine) && !s.event().wake);
        assert(dpf::monitor_metrics & dpf::bit(s.event().metric));
    }
    assert(s.queue(engine, 8000) && s.event().wake && s.spec().did == kExtended);
}

// every value of the table is scaled into its plausible range, and the corrections keep their sign
void testScales() {
    Table table = direct();
    assert(table.readable() == (dpf::all_metrics & ~kFollowers));
    Reading out;
    const std::vector<uint8_t> high = reply(table.at[dpf::corr_1], 0x807E);
    assert(decode(table.at[dpf::corr_1], &high[0], high.size(), out) == kValue && out.value == 38);
    const std::vector<uint8_t> low = reply(table.at[dpf::corr_2], 0x7F78);
    assert(decode(table.at[dpf::corr_2], &low[0], low.size(), out) == kValue && out.value == -42);
    const std::vector<uint8_t> speed = reply(table.at[dpf::rpm], 20206);
    assert(decode(table.at[dpf::rpm], &speed[0], speed.size(), out) == kValue && out.value == 1850);
    const std::vector<uint8_t> volts = reply(table.at[dpf::voltage], 33600);
    assert(decode(table.at[dpf::voltage], &volts[0], volts.size(), out) == kValue && out.value == 144);
}

// the gearbox page with the watch for a regeneration: the clutches' pause leaves the oil temperature its read
void testGearPause() {
    Table table = direct();
    Session s(table);
    Samples out;
    const dpf::mask_t page = dpf::gearbox_metrics | dpf::bit(dpf::regen_wanted);
    unsigned reads[dpf::metric_count] = {0};
    for (long long time = 1000; time < 61000; time += 200) {
        if (!s.queue(page, time) || !s.begin(page, time)) continue;
        const unsigned metric = s.metric();
        const std::vector<uint8_t> frame = reply(s.spec(), plausible(metric));
        s.receive(&frame[0], frame.size(), time + 30);
        s.sent(true, time + 45);
        assert(s.take(out, time + 50));
        ++reads[metric];
    }
    // the temperature once a round with the clutches, not over and over while they pause
    assert(reads[dpf::rapid_a] > 10 && reads[dpf::gear_temp] + 1 >= reads[dpf::rapid_a]);
    assert(reads[dpf::gear_temp] <= reads[dpf::rapid_a] + 1);
}

// six cylinders inject half as much again as four, and the reader knows which from what the page asks
void testFlow() {
    const dpf::mask_t quantity = dpf::bit(dpf::inj_quantity), fifth = dpf::bit(dpf::corr_5);
    assert(cylinders(quantity | fifth, 4) == 6 && cylinders(quantity, 6) == 4 && cylinders(fifth, 6) == 6);
    Table table = direct();
    assert(table.at[dpf::corr_5].did == 0x5595 && table.at[dpf::corr_6].did == 0x5596);
    Samples out;
    out.at[dpf::rpm].stamp_ms = out.at[dpf::inj_quantity].stamp_ms = 1000;
    out.at[dpf::rpm].value = 800;
    out.at[dpf::inj_quantity].value = 80;
    derive(table, out, 4);
    assert(out.at[dpf::fuel_flow].value == 9);
    derive(table, out, 6);
    assert(out.at[dpf::fuel_flow].value == 14);
}
}

// an N47's oil pressure switch: a bit in one byte or two, under each family's identifier, and the engine load
void testOilSwitch() {
    Table table = direct();
    table.oilSwitch();
    const Spec &low = table.at[dpf::oil_pressure], &load = table.at[dpf::oil_target];
    assert(low.did == 0x4B61 && low.spare[0] == 0x0ABE && load.did == 0xF404);
    const dpf::mask_t both = dpf::bit(dpf::oil_pressure) | dpf::bit(dpf::coolant);
    Table listed;
    listed.oilSwitch();
    assert(List().takes(listed, both) == dpf::bit(dpf::coolant));
    Reading out;
    const std::vector<uint8_t> two = reply(low, 1);
    assert(decode(low, &two[0], two.size(), out) == kValue && out.value == 1);
    Spec one = low;
    one.width = 1;  // as the first family's unit answers
    const std::vector<uint8_t> single = reply(one, 0), far = reply(low, 7);
    assert(decode(low, &single[0], single.size(), out) == kValue && out.value == 0);
    assert(decode(low, &far[0], far.size(), out) == kRange);
}

// the filter's life in tens of kilometres, under each family's identifier; the end of the scale is no reading
void testFilterLife() {
    const Table table = direct();
    const Spec &left = table.at[dpf::life_left], &done = table.at[dpf::since_change];
    assert(left.did == 0x4C78 && left.spare[0] == 0x0BA4 && done.did == 0x4C79 && done.spare[0] == 0x0BA5);
    Reading out;
    const std::vector<uint8_t> near = reply(left, 18000), none = reply(left, 0xFFFF), driven = reply(done, 6000);
    assert(decode(left, &near[0], near.size(), out) == kValue && out.value == 180000);
    assert(decode(left, &none[0], none.size(), out) == kRange);
    assert(decode(done, &driven[0], driven.size(), out) == kValue && out.value == 60000);
}

int main() {
    testFlow();
    testGearPause();
    testWidth();
    testRefusedPage();
    testNothingYet();
    testScales();
    testOilSwitch();
    testFilterLife();
    puts("DPF reader page value checks passed");
}
