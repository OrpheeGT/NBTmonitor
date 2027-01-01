// SPDX-License-Identifier: GPL-3.0-only
// what the page says once the engine unit has answered to a clearing: done, refused, or nothing it does not know
#include <stdlib.h>
#define DPF_CYLINDERS "test-dpf-cylinders"
#define DPF_ANIMATIONS "test-dpf-animations"
#define DPF_LANGUAGE "test-dpf-language"
#include "apps/dpf/ram_files.h"
#undef RAM3_DPF_FAULTS
#define RAM3_DPF_FAULTS "test-dpf-faults"
#undef RAM3_DPF_CLEAR
#define RAM3_DPF_CLEAR "test-dpf-clear"
#undef RAM3_DPF_DEMAND
#define RAM3_DPF_DEMAND "test-dpf-demand"
#pragma GCC diagnostic ignored "-Wunused-function"  // the screen alone, without the page around it
#include "platform/sport-page/test_hmi_host.hpp"
#include "apps/dpf/page/dpf.hpp"

using namespace dpf_page;

TEST_SPORT_FILES("libDpf.so", "DPF");

// the reader publishes count codes with the unit's answer to the last clearing, then the page looks at them
static void look(sport_page::Dpf& screen, uint64_t ms, unsigned count, uint64_t refused_ms = 0,
                 uint64_t cleared_ms = 0) {
    dpf::Faults list;
    list.stamp_ms = ms;
    list.count = count;
    list.refused_ms = refused_ms;
    list.cleared_ms = cleared_ms;
    for (unsigned i = 0; i < list.listed(); ++i) list.code[i] = (0x3F0000 + i) << 8 | 0x2F;
    char line[dpf::faults_bytes];
    const int size = dpf::format_faults(line, sizeof line, list);
    const int fd = open(RAM3_DPF_FAULTS, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    assert(size > 0 && fd >= 0 && write(fd, line, size) == size && !close(fd));
    screen.expire(ms);
}

static bool bin(const sport_page::Dpf& screen) { return screen.icon() == clear_icon; }
static bool asked() { return access(RAM3_DPF_CLEAR, F_OK) == 0; }
static bool says(sport_page::Dpf& screen, unsigned dialog) {
    unsigned ids[Models::size];
    screen.select(SportData(), ids);
    return ids[picture - Models::start] == dialogs + dialog - 1;
}

// the button to the bin, to the question, then the press that clears: sent at the time that is returned
static uint64_t confirmed(sport_page::Dpf& screen, uint64_t ms) {
    unlink(RAM3_DPF_CLEAR);
    screen.enter();
    screen.pick(welcome_page);
    screen.pick(faults_page);
    look(screen, ms, 6);
    for (unsigned i = 0; i < 12 && !bin(screen); ++i) screen.pick(faults_page);
    screen.pick(faults_page);
    look(screen, ms + 100, 6);
    screen.pick(faults_page);
    look(screen, ms + 3000, 6);
    assert(asked() && says(screen, clearing_codes));
    return ms + 3000;
}

// a press takes the message away and does nothing else
static void pressed(sport_page::Dpf& screen, uint64_t ms, unsigned count, uint64_t refused_ms, uint64_t cleared_ms) {
    unlink(RAM3_DPF_CLEAR);
    screen.pick(faults_page);
    look(screen, ms, count, refused_ms, cleared_ms);
    assert(!says(screen, clear_refused) && !says(screen, codes_cleared) && !bin(screen) && !asked());
}

static void refusals(sport_page::Dpf& screen) {
    uint64_t sent = confirmed(screen, 100000);
    look(screen, sent + 40, 6);  // a list that was on its way comes first
    look(screen, sent + 500, 6, sent + 60);
    assert(says(screen, clear_refused) && !bin(screen));
    look(screen, sent + 500 + refusal_ms, 6, sent + 60);
    assert(!says(screen, clear_refused));
    sent = confirmed(screen, 200000);
    look(screen, sent + 500, 6, sent + 60);
    assert(says(screen, clear_refused));
    pressed(screen, sent + 600, 6, sent + 60, 0);
}

static void clearings(sport_page::Dpf& screen) {
    uint64_t sent = confirmed(screen, 300000);
    look(screen, sent + 40, 6);
    look(screen, sent + 500, 0, 0, sent + 60);
    assert(says(screen, codes_cleared) && !bin(screen));
    look(screen, sent + 4000, 1, 0, sent + 60);  // a fault that is still there came back
    assert(says(screen, codes_cleared));
    look(screen, sent + 500 + cleared_ms, 1, 0, sent + 60);
    assert(!says(screen, codes_cleared));
    sent = confirmed(screen, 400000);
    look(screen, sent + 500, 0, 0, sent + 60);
    assert(says(screen, codes_cleared));
    pressed(screen, sent + 600, 0, 0, sent + 60);
}

// no answer, or the one to an earlier clearing: nothing is claimed
static void silences(sport_page::Dpf& screen) {
    const uint64_t earlier_ms = 403060;
    uint64_t sent = confirmed(screen, 500000);
    look(screen, sent + 500, 6, earlier_ms);
    assert(!says(screen, clear_refused) && !says(screen, codes_cleared));
    sent = confirmed(screen, 600000);
    look(screen, sent + 500, 6, 0, earlier_ms);
    assert(!says(screen, clear_refused) && !says(screen, codes_cleared));
}

int main() {
    char dir[] = "dpf-answer-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    sport_page::Dpf screen;
    refusals(screen);
    clearings(screen);
    silences(screen);
    puts("DPF answers to a clearing passed");
}
