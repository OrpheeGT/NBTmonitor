// SPDX-License-Identifier: GPL-3.0-only
// when the app's program is started again while its page is shown and brings nothing
#ifndef PLATFORM_SPORT_PAGE_PROGRAM_HPP
#define PLATFORM_SPORT_PAGE_PROGRAM_HPP
#include <stdint.h>
#include <sys/types.h>

namespace sport_page {
struct Program {
    // it ends when the car stops answering, as with the engine off: longer pauses while nothing comes back
    enum { wait_ms = 15000, wait_max_ms = 60000 };
    pid_t pid;

    Program() : pid(0), heard_(0), wait_(wait_ms) {}

    void enter(uint64_t now) {
        heard_ = now;
        wait_ = wait_ms;
    }
    void started(uint64_t now) { heard_ = now; }

    // brings: a reading of this moment is there
    bool due(uint64_t now, bool brings) {
        if (brings) enter(now);
        if (now - heard_ < wait_) return false;
        heard_ = now;
        wait_ = 2 * wait_ < unsigned(wait_max_ms) ? 2 * wait_ : unsigned(wait_max_ms);
        return true;
    }

private:
    uint64_t heard_;  // when it was started or last brought something
    unsigned wait_;
};
}
#endif
