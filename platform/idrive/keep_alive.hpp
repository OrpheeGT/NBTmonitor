// SPDX-License-Identifier: GPL-3.0-only
// one empty task that always waits in the iDrive's queue: a wake-up it loses then costs a moment, not a minute
#ifndef PLATFORM_IDRIVE_KEEP_ALIVE_HPP
#define PLATFORM_IDRIVE_KEEP_ALIVE_HPP
#include "platform/idrive/idrive_framework.hpp"
#include "platform/idrive/page_runtime.hpp"
#include "platform/idrive/wakeup.hpp"

namespace page_runtime {
// the queue's threads let go of their lock before they sleep, so a task posted in between wakes nobody. only one
// that comes to the front of the queue wakes a thread, so posting again does not help
class KeepAlive {
public:
    // the longest a lost wake-up may last, and how often is looked whether the task still comes back
    enum { keep_ms = 250, look_ms = 1000 };

    explicit KeepAlive(bmw::PluginApp& page)
        : page_(page), clock_(look, this), live_(0), ran_ms_(0), closing_(false) {
        pthread_mutex_init(&lock_, 0);
        for (unsigned i = 0; i < spares; ++i) beats_[i].owner = this;
    }

    void start() {
        pthread_mutex_lock(&lock_);
        ran_ms_ = now_ms();
        beats_[live_].queued = true;
        pthread_mutex_unlock(&lock_);
        page_.post(&beats_[live_], keep_ms);
        clock_.arm(look_ms, 0);
    }

    void close() {
        pthread_mutex_lock(&lock_);
        closing_ = true;
        pthread_mutex_unlock(&lock_);
        clock_.close();
    }

private:
    struct Beat : bmw::Runnable {
        KeepAlive* owner;
        bool queued;
        Beat() : owner(0), queued(false) {}
        void run() { owner->beat(*this); }
    };
    enum { spares = 4 };

    void beat(Beat& task) {
        pthread_mutex_lock(&lock_);
        const bool again = !closing_ && &task == &beats_[live_];
        task.queued = again;
        if (again) ran_ms_ = now_ms();
        pthread_mutex_unlock(&lock_);
        if (again) page_.post(&task, keep_ms);
    }

    // The queue goes by the wall clock: after it was set back the task waits that much longer. Another one takes its
    // place, and the first does nothing when its time comes.
    static void look(void* context, unsigned) {
        KeepAlive& keep = *static_cast<KeepAlive*>(context);
        Beat* next = 0;
        pthread_mutex_lock(&keep.lock_);
        const bool closing = keep.closing_;
        if (!closing && now_ms() - keep.ran_ms_ > uint64_t(look_ms))
            for (unsigned i = 0; i < spares && !next; ++i)
                if (!keep.beats_[i].queued) {
                    next = &keep.beats_[i];
                    next->queued = true;
                    keep.live_ = i;
                }
        pthread_mutex_unlock(&keep.lock_);
        if (next) keep.page_.post(next, keep_ms);
        if (!closing) keep.clock_.arm(look_ms, 0);
    }

    bmw::PluginApp& page_;
    Wakeup clock_;
    pthread_mutex_t lock_;
    Beat beats_[spares];
    unsigned live_;
    uint64_t ran_ms_;
    bool closing_;
};
}
#endif
