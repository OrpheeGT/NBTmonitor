// SPDX-License-Identifier: GPL-3.0-only
// the xDrive switch: what a press does, what the reader is asked and how the programs' answers read
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "apps/dpf/page/xdrive.hpp"

using namespace dpf_page;

#define ASK "test-xdrive-ask"
#define ANSWER "test-xdrive"

static void put(const char* path, const char* text) {
    FILE* f = fopen(path, "w");
    assert(f && fputs(text, f) >= 0 && !fclose(f));
}
// the request written last, or false without one; it is taken away as the reader takes it
static bool asked(dpf::XAsk& ask) {
    char line[dpf::xline_bytes] = "";
    FILE* f = fopen(ASK, "r");
    if (!f) return false;
    const bool read = fgets(line, sizeof line, f) != 0;
    fclose(f);
    unlink(ASK);
    return read && dpf::parse_ask(line, ask);
}
static void answer(uint64_t ms, unsigned is, unsigned note) {
    const dpf::XState state = {ms, is, note};
    char line[dpf::xline_bytes];
    dpf::format_state(line, sizeof line, state);
    put(ANSWER, line);
}

static dpf::XState result(const char* const* lines, int code, unsigned action, unsigned before) {
    dpf::XOutput out;
    for (; *lines; ++lines) out.line(*lines);
    return dpf::xdrive_result(out, code, action, before);
}

static void outputs() {
    const char* on[] = {"XDRIVE STATUS Verified\n", "XDRIVE DSC_LMV_FUNCTION 01\n", "XDRIVE QUALIFIER 20\n", 0};
    assert(result(on, 0, dpf::xdrive_check, 0).is == dpf::xdrive_four);
    assert(result(on, 0, dpf::xdrive_check, 0).note == dpf::note_none);
    const char* off[] = {"XDRIVE STATUS Verified\n", "XDRIVE DSC_LMV_FUNCTION 00\n", "XDRIVE QUALIFIER E8\n",
                         "XDRIVE ACTION accepted\n", 0};
    assert(result(off, 0, dpf::xdrive_off, 1).is == dpf::xdrive_rear);
    assert(result(off, 0, dpf::xdrive_off, 1).note == dpf::note_none);
    assert(result(off, 0, dpf::xdrive_on, 2).note == dpf::note_unconfirmed);
    const char* moving[] = {"XDRIVE STATUS Verified\n", "XDRIVE BLOCK_REASON 41\n", "XDRIVE ACTION blocked\n", 0};
    const dpf::XState blocked = result(moving, 2, dpf::xdrive_off, dpf::xdrive_four);
    assert(blocked.is == dpf::xdrive_four && blocked.note == dpf::note_stop);
    const char* other[] = {"XDRIVE STATUS Diagnostic only\n", "XDRIVE DSC_LMV_FUNCTION 01\n",
                           "XDRIVE QUALIFIER 20\n", 0};
    assert(result(other, 0, dpf::xdrive_check, 0).note == dpf::note_unsupported);
    assert(result(other, 0, dpf::xdrive_check, 0).is == dpf::xdrive_unknown);
    const char* silent[] = {"XDRIVE no MOST diagnostic tunnel\n", 0};
    assert(result(silent, 2, dpf::xdrive_check, 1).note == dpf::note_no_answer);
    assert(result(silent, 16, dpf::xdrive_off, 1).note == dpf::note_no_answer);
}

static void lines_of_the_reader() {
    dpf::XAsk ask;
    dpf::XState state;
    assert(dpf::parse_ask("X1 5 2\n", ask) && ask.ms == 5 && ask.action == dpf::xdrive_off);
    assert(!dpf::parse_ask("X1 5 3\n", ask) && !dpf::parse_ask("X1 0 1\n", ask) && !dpf::parse_ask("X1 5 1", ask));
    assert(dpf::parse_state("X1 9 1 41\n", state) && state.is == 1 && state.note == 41);
    assert(!dpf::parse_state("X1 9 3 0\n", state) && !dpf::parse_state("D1 9 1 0\n", state));
}

// a car without the switch: nothing is asked and nothing is written
static void without() {
    unlink(ASK);
    unlink(ANSWER);
    XDrive x(false, ASK, ANSWER);
    x.shown();
    x.press();
    dpf::XAsk ask;
    assert(!x.step(1000, true) && !asked(ask) && x.pill() == pill_none && x.line() == line_none);
}

static void switching() {
    unlink(ASK);
    unlink(ANSWER);
    XDrive x(true, ASK, ANSWER);
    dpf::XAsk ask;
    assert(x.step(1000, true) && asked(ask) && ask.action == dpf::xdrive_check);
    assert(x.pill() == pill_busy && x.line() == line_checking);
    x.press();
    assert(!x.step(1100, true) && !asked(ask));  // nothing while the reader works
    answer(4000, dpf::xdrive_four, dpf::note_none);
    assert(!x.step(4100, true) && x.pill() == pill_on && x.line() == line_none);  // nothing to say while all is well
    x.press();
    assert(!x.step(5000, true) && !asked(ask) && x.line() == line_again);
    x.press();
    assert(!x.step(5500, true) && !asked(ask));  // too soon after the question
    x.press();
    assert(x.step(7100, true) && asked(ask) && ask.action == dpf::xdrive_off && x.pill() == pill_busy);
    answer(9000, dpf::xdrive_four, dpf::note_stop);  // refused: the car moved
    assert(!x.step(9100, true) && x.pill() == pill_on && x.line() == line_stop);
}

static void lapses() {
    unlink(ASK);
    answer(100, dpf::xdrive_rear, dpf::note_none);
    XDrive x(true, ASK, ANSWER);
    dpf::XAsk ask;
    assert(!x.step(1000, true) && !asked(ask) && x.pill() == pill_off);  // a fresh state is not asked again
    x.press();
    x.step(1100, true);
    x.step(1100 + confirm_ms, true);  // the question lapses
    x.press();
    assert(!x.step(1200 + confirm_ms, true) && !asked(ask));
    x.press();
    x.step(20000, false);  // another page: the press and the question are forgotten
    x.press();
    assert(!x.step(20100, true) && !asked(ask));
    x.press();
    assert(x.step(20100 + guard_ms, true) && asked(ask) && ask.action == dpf::xdrive_on);
    x.step(20100 + guard_ms + answer_ms, true);
    assert(x.pill() == pill_unknown && x.line() == line_no_answer);
    x.press();
    assert(x.step(200000, true) && asked(ask) && ask.action == dpf::xdrive_check);  // unknown: it looks first
}

int main() {
    outputs();
    lines_of_the_reader();
    without();
    switching();
    lapses();
    unlink(ASK);
    unlink(ANSWER);
    puts("xDrive switch passed");
    return 0;
}
