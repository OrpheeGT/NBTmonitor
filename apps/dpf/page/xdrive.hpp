// SPDX-License-Identifier: GPL-3.0-only
// the xDrive switch of the welcome page: the first button pressed again asks, pressed once more switches
#ifndef APPS_DPF_PAGE_XDRIVE_HPP
#define APPS_DPF_PAGE_XDRIVE_HPP
#include "apps/dpf/page/actions.hpp"
#include "apps/dpf/ram_files.h"
#include "apps/dpf/xdrive.hpp"
#include <fcntl.h>
#include <unistd.h>

namespace dpf_page {
// what the line under the button says, in the order of its pictures
enum XLine { line_none, line_checking, line_switching, line_press_check, line_again, line_stop, line_park, line_engine,
             line_not_ready, line_no_data, line_already, line_neutral, line_unsupported, line_no_answer,
             line_unconfirmed };
// stale_ms: a state this old is asked for again when the page comes up. answer_ms: the reader's time to answer
enum { stale_ms = 60000, answer_ms = 65000 };

// the line for the way a request ended, none when it went as asked
inline unsigned note_line(unsigned note) {
    using namespace dpf;
    if (note == note_none) return line_none;
    if (note == note_ready || note == note_ready_unknown) return line_not_ready;
    if (note == note_engine) return line_engine;
    if (note == note_stop) return line_stop;
    if (note == note_park || note == note_park_unknown) return line_park;
    if (note == note_already) return line_already;
    if (note == note_neutral) return line_neutral;
    if (note == note_unsupported) return line_unsupported;
    if (note == note_no_answer) return line_no_answer;
    if (note == note_unconfirmed) return line_unconfirmed;
    return line_no_data;
}

class XDrive {
public:
    explicit XDrive(bool fitted, const char* ask = RAM3_DPF_XDRIVE_ASK, const char* answer = RAM3_DPF_XDRIVE)
        : ask_(ask), answer_(answer), now_ms_(0), sent_ms_(0), armed_ms_(0), action_(0), fitted_(fitted),
          look_(true), pressed_(false), state_() {}

    // the welcome page came up
    void shown() { look_ = true; }
    void press() { pressed_ = true; }

    // takes a press, writes a request and reads the answer. true when a reader has to be started to serve it
    bool step(uint64_t ms, bool welcome) {
        if (!fitted_) return false;
        now_ms_ = ms;
        read();
        if (!welcome || (armed_ms_ && ms - armed_ms_ >= confirm_ms)) armed_ms_ = 0;
        if (!welcome) {
            pressed_ = false;
            return false;
        }
        const bool look = look_ && !busy() && (!state_.ms || ms - state_.ms >= stale_ms);
        const bool pressed = pressed_;
        look_ = pressed_ = false;
        if (look) return send(dpf::xdrive_check);
        if (!pressed || busy()) return false;
        if (drive() == dpf::xdrive_unknown) return send(dpf::xdrive_check);
        if (!armed_ms_) armed_ms_ = ms;
        else if (ms - armed_ms_ >= guard_ms) {
            armed_ms_ = 0;
            return send(drive() == dpf::xdrive_four ? dpf::xdrive_off : dpf::xdrive_on);
        }
        return false;
    }

    unsigned pill() const {
        if (!fitted_) return pill_none;
        if (busy()) return pill_busy;
        const unsigned is = drive();
        return is == dpf::xdrive_four ? pill_on : is == dpf::xdrive_rear ? pill_off : pill_unknown;
    }

    // the line under the requirements: what is going on, or why the last press did nothing. none when all is well
    unsigned line() const {
        if (!fitted_) return line_none;
        if (busy()) return action_ == dpf::xdrive_check ? line_checking : line_switching;
        if (armed_ms_) return line_again;
        const unsigned why = note_line(late() ? unsigned(dpf::note_no_answer) : state_.note);
        return why != line_none || drive() != dpf::xdrive_unknown ? why : unsigned(line_press_check);
    }

private:
    // no answer to the last request within answer_ms
    bool late() const { return sent_ms_ && state_.ms < sent_ms_ && now_ms_ - sent_ms_ >= uint64_t(answer_ms); }
    bool busy() const { return sent_ms_ && state_.ms < sent_ms_ && !late(); }
    unsigned drive() const { return late() ? unsigned(dpf::xdrive_unknown) : state_.is; }

    void read() {
        char line[dpf::xline_bytes];
        const int fd = open(answer_, O_RDONLY | O_NONBLOCK);
        if (fd < 0) return;
        const ssize_t size = ::read(fd, line, sizeof line - 1);
        close(fd);
        line[size > 0 ? size : 0] = 0;
        dpf::XState state;
        if (dpf::parse_state(line, state) && state.ms <= now_ms_) state_ = state;
    }

    bool send(unsigned action) {
        const dpf::XAsk ask = {now_ms_, action};
        char line[dpf::xline_bytes], temporary[96];
        const int size = dpf::format_ask(line, sizeof line, ask);
        if (snprintf(temporary, sizeof temporary, "%s.new", ask_) >= int(sizeof temporary)) return false;
        const int fd = open(temporary, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd < 0) return false;
        const bool written = write(fd, line, size) == size;
        if (close(fd) != 0 || !written || rename(temporary, ask_) != 0) {
            unlink(temporary);
            return false;
        }
        sent_ms_ = now_ms_;
        action_ = action;
        return true;
    }

    const char *ask_, *answer_;
    uint64_t now_ms_, sent_ms_, armed_ms_;
    unsigned action_;
    bool fitted_, look_, pressed_;
    dpf::XState state_;
};
}
#endif
