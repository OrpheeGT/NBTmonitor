// SPDX-License-Identifier: GPL-3.0-only
// the fault codes' button when the list changes under the open page: no code is cleared that was not shown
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

// the reader publishes count codes from the first one on, then the page looks at them
static void look(sport_page::Dpf& screen, uint64_t ms, unsigned count, unsigned first, unsigned status) {
    dpf::Faults list;
    list.stamp_ms = ms;
    list.count = count;
    for (unsigned i = 0; i < list.listed(); ++i) list.code[i] = (first + i) << 8 | status;
    char line[dpf::faults_bytes];
    const int size = dpf::format_faults(line, sizeof line, list);
    const int fd = open(RAM3_DPF_FAULTS, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    assert(size > 0 && fd >= 0 && write(fd, line, size) == size && !close(fd));
    screen.expire(ms);
}

static bool bin(const sport_page::Dpf& screen) { return screen.icon() == clear_icon; }
static bool asked() { return access(RAM3_DPF_CLEAR, F_OK) == 0; }

// forty five codes are twelve pages, all shown before the bin; more than the list holds are never cleared
static void longLists(sport_page::Dpf& screen) {
    unlink(RAM3_DPF_CLEAR);
    look(screen, 25000, 45, 0x500000, 0x2F);
    for (unsigned i = 0; i < 11; ++i) screen.pick(faults_page);
    assert(!bin(screen));
    screen.pick(faults_page);
    assert(bin(screen));
    const unsigned many = dpf::max_faults + 1;
    uint64_t ms = 28000;
    look(screen, ms, many, 0x600000, 0x2F);
    for (unsigned i = 0; i < 2 * many; ++i) {
        screen.pick(faults_page);
        look(screen, ms += 3000, many, 0x600000, 0x2F);
        assert(!bin(screen));
    }
    assert(!asked());
}

int main() {
    char dir[] = "dpf-change-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    sport_page::Dpf screen;
    screen.enter();
    screen.pick(faults_page);
    look(screen, 1000, 3, 0x245700, 0x2F);
    screen.pick(faults_page);
    assert(bin(screen));
    // the same codes read again, one with another status: the bin stays
    look(screen, 4000, 3, 0x245700, 0x2C);
    assert(bin(screen));
    // twelve other codes: the bin is gone, and the button goes through their three pages first
    look(screen, 7000, 12, 0x3F0000, 0x2F);
    assert(!bin(screen));
    screen.pick(faults_page);
    screen.pick(faults_page);
    assert(!bin(screen));
    screen.pick(faults_page);
    assert(bin(screen));
    // the question is on screen when the list changes: the next press does not clear the new codes
    screen.pick(faults_page);
    look(screen, 10000, 12, 0x3F0000, 0x2F);
    look(screen, 13000, 4, 0x480000, 0x2F);
    screen.pick(faults_page);
    look(screen, 16000, 4, 0x480000, 0x2F);
    assert(bin(screen) && !asked());
    // unchanged codes are cleared by the question and the press after it
    screen.pick(faults_page);
    look(screen, 19000, 4, 0x480000, 0x2F);
    screen.pick(faults_page);
    look(screen, 22000, 4, 0x480000, 0x2F);
    assert(asked());
    longLists(screen);
    puts("DPF fault list changes passed");
}
