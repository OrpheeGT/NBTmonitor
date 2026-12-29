// SPDX-License-Identifier: GPL-3.0-only
// what the page and its reader say about xDrive: the request, the answer and what the programs of NBTxDrive print
#ifndef APPS_DPF_XDRIVE_HPP
#define APPS_DPF_XDRIVE_HPP
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace dpf {
enum XAction { xdrive_check, xdrive_on, xdrive_off };
enum XDriveIs { xdrive_unknown, xdrive_four, xdrive_rear };  // on: four wheels driven; off: the rear ones
// why a request did not end as asked. 23 to 50 are the reasons the switch program gives when it refuses
enum XNote { note_none = 0, note_ready = 23, note_ready_unknown = 24, note_engine = 26, note_stop = 41,
             note_park = 42, note_park_unknown = 43, note_already = 47, note_neutral = 49, note_last = 50,
             note_unsupported = 60, note_no_answer = 61, note_unconfirmed = 62 };

struct XAsk {
    uint64_t ms;
    unsigned action;
};
struct XState {
    uint64_t ms;
    unsigned is, note;
};

enum { xline_bytes = 64 };

inline int format_ask(char* line, size_t size, const XAsk& ask) {
    return snprintf(line, size, "X1 %llu %u\n", (unsigned long long)ask.ms, ask.action);
}
inline bool parse_ask(const char* line, XAsk& ask) {
    unsigned long long ms;
    unsigned action;
    char end;
    if (sscanf(line, "X1 %llu %u%c", &ms, &action, &end) != 3 || end != '\n' || !ms || action > xdrive_off)
        return false;
    ask.ms = ms;
    ask.action = action;
    return true;
}
inline int format_state(char* line, size_t size, const XState& state) {
    return snprintf(line, size, "X1 %llu %u %u\n", (unsigned long long)state.ms, state.is, state.note);
}
inline bool parse_state(const char* line, XState& state) {
    unsigned long long ms;
    unsigned is, note;
    char end;
    if (sscanf(line, "X1 %llu %u %u%c", &ms, &is, &note, &end) != 4 || end != '\n' || !ms || is > xdrive_rear)
        return false;
    state.ms = ms;
    state.is = is;
    state.note = note;
    return true;
}

// the lines of a program's output that tell how it ended
struct XOutput {
    bool other_car;  // its check of the control units does not know this car
    int function, qualifier;
    unsigned reason;
    char action[16];
    XOutput() : other_car(false), function(-1), qualifier(-1), reason(0) { action[0] = 0; }

    void line(const char* text) {
        char word[32];
        unsigned value;
        if (sscanf(text, "XDRIVE STATUS %31[^\r\n]", word) == 1) other_car = strcmp(word, "Verified") != 0;
        if (sscanf(text, "XDRIVE DSC_LMV_FUNCTION %x", &value) == 1) function = int(value);
        if (sscanf(text, "XDRIVE QUALIFIER %x", &value) == 1) qualifier = int(value);
        if (sscanf(text, "XDRIVE BLOCK_REASON %u", &value) == 1) reason = value;
        if (sscanf(text, "XDRIVE ACTION %15s", word) == 1) snprintf(action, sizeof action, "%.15s", word);
    }
    // the drive as read back, with the pairs of values the programs of NBTxDrive accept
    unsigned drive() const {
        if (function == 1 && qualifier == 0x20) return xdrive_four;
        if (function == 0 && (qualifier == 0x28 || qualifier == 0x70 || qualifier == 0xE8)) return xdrive_rear;
        return xdrive_unknown;
    }
};

// code: how the program ended. before: the drive as last known, which a refused request leaves as it was
inline XState xdrive_result(const XOutput& out, int code, unsigned action, unsigned before) {
    XState state = {0, out.drive(), note_none};
    if (out.other_car) {
        state.is = xdrive_unknown;
        state.note = note_unsupported;
    } else if (action == xdrive_check) {
        if (code != 0 || state.is == xdrive_unknown) state.note = note_no_answer;
    } else if (!strcmp(out.action, "blocked")) {
        state.note = out.reason >= note_ready && out.reason <= note_last ? out.reason : unsigned(note_no_answer);
        state.is = state.note == note_already ? unsigned(xdrive_rear) : before;
    } else if (!strcmp(out.action, "accepted")) {
        if (state.is != (action == xdrive_on ? xdrive_four : xdrive_rear)) state.note = note_unconfirmed;
    } else {
        state.note = strcmp(out.action, "unconfirmed") ? note_no_answer : note_unconfirmed;
    }
    return state;
}
}
#endif
