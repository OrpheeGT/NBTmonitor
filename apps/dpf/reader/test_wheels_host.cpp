// SPDX-License-Identifier: GPL-3.0-only
// the tyre pressures of a car without the tyre pressure unit: its stability control is asked under its own numbers
#include "apps/dpf/reader/test_session_host.hpp"

namespace {
using namespace session_test;

const dpf::mask_t wheels = dpf::tyre_metrics;

// the block of a wheel as the stability control gives it
Spec stable(const Table& table, unsigned metric) {
    Spec spec = table.at[metric];
    spec.did = spec.spare[0];
    return spec;
}

// nothing comes back from the tyre pressure unit: the next wheel is asked of the stability control, and it stays there
void testSilent() {
    Table table = direct();
    Session s(table);
    Samples out;
    assert(s.queue(wheels, 1000) && s.spec().did == 0x2000DCD5 && s.begin(wheels, 1000));
    s.sent(true, 1001);
    assert(s.check(1000 + kReplyMs) && s.take(out, 1001 + kReplyMs) && !out.at[dpf::tyre_fl].stamp_ms);
    assert(read(s, out, reply(stable(table, dpf::tyre_fr), 3260), 5000, wheels) && s.event().id == 0x2900DC99);
    assert(out.at[dpf::tyre_fr].value == 23 && s.event().choice == 2);
    assert(read(s, out, reply(stable(table, dpf::tyre_rl), 3360), 7000, wheels) && s.event().id == 0x2900DC9A);
    assert(read(s, out, reply(stable(table, dpf::tyre_rr), 3360), 8000, wheels));
    assert(read(s, out, reply(stable(table, dpf::tyre_fl), 3460), 9000, wheels) && out.at[dpf::tyre_fl].value == 25);
}

// a car with the tyre pressure unit is never asked anywhere else, not even after it has been silent once
void testKept() {
    Table table = direct();
    Session s(table);
    Samples out;
    assert(read(s, out, reply(table.at[dpf::tyre_fl], 3260), 1000, wheels) && s.event().choice == 1);
    assert(s.queue(wheels, 2000) && s.begin(wheels, 2000));
    s.sent(true, 2001);
    assert(s.check(2000 + kReplyMs) && s.take(out, 2001 + kReplyMs));
    assert(s.queue(wheels, 6000) && s.spec().did == 0x2000DCD7);
}

// the engine family found before the wheels is not changed by the unit they are in
void testFamily() {
    Table table = direct();
    Choice choice;
    const Spec &wheel = table.at[dpf::tyre_fl], &soot = table.at[dpf::soot];
    assert(choice.refuse(wheel, dpf::tyre_fl) && wheel.choice(choice.index(wheel, dpf::tyre_fl)) == 0x2900DC98);
    choice.answer(wheel, dpf::tyre_fl);
    assert(soot.choice(choice.index(soot, dpf::soot)) == 0x44BE);
    const Spec& next = table.at[dpf::tyre_fr];
    assert(next.choice(choice.index(next, dpf::tyre_fr)) == 0x2900DC99);
}
}

int main() {
    testSilent();
    testKept();
    testFamily();
    puts("DPF reader wheel unit checks passed");
}
