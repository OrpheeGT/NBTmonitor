// SPDX-License-Identifier: GPL-3.0-only
// the dids.cfg that ships with the app says exactly what the reader's built-in table says
#include "apps/dpf/reader/profile.hpp"
#include "apps/dpf/reader/reading.hpp"
#include <assert.h>
#include <stdio.h>

using namespace dpf_reader;

bool loads(const char* text, Table& table) {
    const char* path = "test-alternates.cfg";
    FILE* file = fopen(path, "w");
    fputs(text, file);
    fclose(file);
    const bool ok = load_table(path, table);
    remove(path);
    return ok;
}

// one line may name up to three identifiers, each different and a hexadecimal number of at most four digits
void testAlternates() {
    Table one, two, three, off;
    assert(loads("soot 44BE 2 0 1 0\n", one) && one.at[dpf::soot].choices() == 1 && !one.at[dpf::soot].spare[0]);
    assert(loads("soot 44be/03EA 2 0 1 0\n", two) && two.at[dpf::soot].did == 0x44BE);
    assert(two.at[dpf::soot].choices() == 2 && two.at[dpf::soot].choice(1) == 0x03EA);
    assert(loads("soot 44BE/03EA/0123 2 0 1 0\n", three) && three.at[dpf::soot].choices() == 3);
    assert(three.at[dpf::soot].choice(2) == 0x0123 && three.at[dpf::ash].choices() == 2);
    assert(loads("soot off\n", off) && !off.at[dpf::soot].choices() && !off.at[dpf::soot].spare[0]);
    const char* bad[] = {"soot 44BE/ 2 0 1 0\n", "soot /03EA 2 0 1 0\n", "soot 44BE//03EA 2 0 1 0\n",
                         "soot 44BE/44BE 2 0 1 0\n", "soot 1/2/3/4 2 0 1 0\n", "soot 44BE/GGGG 2 0 1 0\n",
                         "soot 44BE/03EA/ 2 0 1 0\n", "soot 44BE/00000 2 0 1 0\n", "soot 44BE/0 2 0 1 0\n"};
    for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) {
        Table table;
        assert(!loads(bad[i], table));
    }
}

// charging reads as plus and discharging as minus: the sensor's figure the other way round
void testCurrentSign() {
    const Table defaults;
    const Spec& spec = defaults.at[dpf::current];
    const uint8_t charging[2] = {0x08, 0x98}, parked[2] = {0x0A, 0x28};  // the sensor says -24 A and 8 A
    assert(convert(spec, charging) == 24 && convert(spec, parked) == -8);
    Table turned, none;
    assert(loads("current 4286 2 0 -0.08 200\n", turned) && turned.at[dpf::current].mul == spec.mul);
    assert(!loads("current 4286 2 0 0 200\n", none));
}

int main(int argc, char** argv) {
    assert(argc == 2);
    const Table defaults;
    Table shipped;
    // the file names the engine unit's values; the tyre blocks and the fault codes are built in only
    for (unsigned i = 0; i < dpf::metric_other; ++i) shipped.at[i].did = 0;
    assert(load_table(argv[1], shipped) && shipped.readable() == (dpf::all_metrics & ~kFollowers));
    for (unsigned i = 0; i < dpf::metric_other; ++i) {
        const Spec &a = defaults.at[i], &b = shipped.at[i];
        assert(a.did == b.did && a.width == b.width && a.is_signed == b.is_signed);
        assert(a.spare[0] == b.spare[0] && a.spare[1] == b.spare[1]);
        const bool two = (i < dpf::metric_engine && i != dpf::regen_status) || i == dpf::battery_soc;
        const unsigned names = two ? 2 : 1;
        assert(b.choices() == names);
        assert(a.mul == b.mul && a.add == b.add && a.low == b.low && a.high == b.high);
    }
    testAlternates();
    testCurrentSign();
    puts("DPF dids.cfg matches the built-in table");
    return 0;
}
