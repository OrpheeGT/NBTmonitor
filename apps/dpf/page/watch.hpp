// SPDX-License-Identifier: GPL-3.0-only
// the watch for a regeneration: what a reading says of it, and when to look while no page is shown
#ifndef APPS_DPF_PAGE_WATCH_HPP
#define APPS_DPF_PAGE_WATCH_HPP
#include "apps/dpf/page/motion.hpp"

namespace dpf_page {
// a look lasts until the car said how it is, at most look_ms, and the next one comes rest_ms later. a
// regeneration is told after steady_ms of it, and again only after calm_ms without one or off_ms of a still engine
enum { look_ms = 12000, rest_ms = 20000, steady_ms = 1500, calm_ms = 60000, off_ms = 300000 };
enum { program_ms = 3000 };  // without a reading this long, the reader is not running

enum Regen { regen_unread, regen_idle, regen_waiting, regen_running };

// waiting: the control unit asks for a regeneration and the filter is not hot
inline Regen regen_of(const Values& v) {
    if (regenerating(v)) return regen_running;
    if (v.has(dpf::regen_status)) return regen_idle;
    if (!v.has(dpf::regen_wanted)) return regen_unread;
    return v.value(dpf::regen_wanted) ? regen_waiting : regen_idle;
}

class Watch {
public:
    Watch() : next_(0), since_(0), still_(0), running_(0), idle_(0),
              told_(false), heard_(false), started_(false) {}

    // a step: true while a look is under way. running: the engine runs
    bool step(uint64_t ms, bool running) {
        if (!running) {
            if (!still_) still_ = ms;
            else if (ms - still_ >= uint64_t(off_ms)) told_ = false;
            since_ = next_ = running_ = idle_ = 0;
            return false;
        }
        still_ = 0;
        if (since_ && ms - since_ >= uint64_t(look_ms)) done(ms);
        if (!since_ && ms >= next_) {
            since_ = ms;
            heard_ = started_ = false;
        }
        return since_ != 0;
    }

    bool looking() const { return since_ != 0; }

    // true once in a look that brings no reading: the reader has to be started
    bool silent(uint64_t ms) {
        if (!since_ || heard_ || started_ || ms - since_ < uint64_t(program_ms)) return false;
        started_ = true;
        return true;
    }

    // the latest readings, of a look or of a shown page: true when a regeneration has begun
    bool began(const Values& v, uint64_t ms) {
        const Regen state = regen_of(v);
        if (state == regen_unread) return false;
        heard_ = true;
        if (state != regen_running) running_ = 0;
        if (state != regen_idle) idle_ = 0;
        if (state == regen_idle) {
            if (!idle_) idle_ = ms;
            else if (ms - idle_ >= uint64_t(calm_ms)) told_ = false;
            done(ms);
        }
        if (state != regen_running) return false;
        // readings taken that far apart, not one reading held that long
        const uint64_t read = v.read_at(v.has(dpf::regen_status) ? dpf::regen_status : dpf::filter_temp);
        if (!running_) running_ = read;
        if (read - running_ < uint64_t(steady_ms)) return false;
        done(ms);
        const bool news = !told_;
        told_ = true;
        return news;
    }

private:
    void done(uint64_t ms) {
        since_ = running_ = 0;
        next_ = ms + rest_ms;
    }
    uint64_t next_, since_, still_, running_, idle_;  // zero: none
    bool told_, heard_, started_;
};
}
#endif
