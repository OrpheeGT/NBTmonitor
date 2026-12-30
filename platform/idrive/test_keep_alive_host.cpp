// SPDX-License-Identifier: GPL-3.0-only
// a task queue with the iDrive's weakness, and how long a task posted at the wrong moment stays in it
#undef NDEBUG
#include "platform/idrive/keep_alive.hpp"
#include <assert.h>
#include <list>

namespace bmw {
class IDispatcher {};
class Bundle {};
// sorted by the wall clock; the gap before the sleep is made wide, and the long sleep is 3 s instead of 60
struct Queue {
    struct Item { Runnable* task; long long due; };
    pthread_mutex_t items_lock, signal_lock;
    pthread_cond_t changed;
    std::list<Item> items;
    unsigned signals;
    long long wall_shift;  // what the wall clock was set by, in ms
    unsigned stop;
    enum { idle_ms = 3000, gap_us = 1500 };

    Queue() : signals(0), wall_shift(0), stop(0) {
        pthread_mutex_init(&items_lock, 0);
        pthread_mutex_init(&signal_lock, 0);
        pthread_condattr_t attr;
        pthread_condattr_init(&attr);
        pthread_condattr_setclock(&attr, CLOCK_MONOTONIC);
        pthread_cond_init(&changed, &attr);
    }
    long long wall() { return (long long)page_runtime::now_ms() + __sync_add_and_fetch(&wall_shift, 0); }

    void post(Runnable* task, unsigned delay_ms) {
        const Item item = {task, wall() + delay_ms};
        pthread_mutex_lock(&items_lock);
        std::list<Item>::iterator at = items.begin();
        while (at != items.end() && at->due <= item.due) ++at;
        const bool front = at == items.begin();
        items.insert(at, item);
        pthread_mutex_unlock(&items_lock);
        if (!front) return;
        pthread_mutex_lock(&signal_lock);
        ++signals;
        pthread_cond_broadcast(&changed);
        pthread_mutex_unlock(&signal_lock);
    }

    // the task that is due, or how long to sleep
    Runnable* take(long long& sleep_ms) {
        Runnable* task = 0;
        pthread_mutex_lock(&items_lock);
        sleep_ms = idle_ms;
        if (!items.empty()) {
            sleep_ms = items.front().due - wall();
            if (sleep_ms <= 0) {
                task = items.front().task;
                items.pop_front();
            }
        }
        pthread_mutex_unlock(&items_lock);
        return task;
    }

    void run() {
        unsigned seen = 0;
        while (!__sync_fetch_and_add(&stop, 0)) {
            long long sleep_ms;
            if (Runnable* task = take(sleep_ms)) {
                task->run();
                continue;
            }
            pthread_mutex_lock(&signal_lock);
            const bool more = seen != signals;
            seen = signals;
            pthread_mutex_unlock(&signal_lock);
            if (more) continue;
            usleep(gap_us);  // a signal that comes here is lost
            if (sleep_ms > idle_ms) sleep_ms = idle_ms;
            timespec until;
            clock_gettime(CLOCK_MONOTONIC, &until);
            until.tv_nsec += long(sleep_ms % 1000) * 1000000;
            until.tv_sec += sleep_ms / 1000 + until.tv_nsec / 1000000000;
            until.tv_nsec %= 1000000000;
            pthread_mutex_lock(&signal_lock);
            pthread_cond_timedwait(&changed, &signal_lock, &until);
            pthread_mutex_unlock(&signal_lock);
        }
    }
    static void* thread(void* self) { static_cast<Queue*>(self)->run(); return 0; }
};
static Queue* queue;
template<class T> BasicString<T>::BasicString(const T* text) : characters_(const_cast<T*>(text)) {}
template<class T> BasicString<T>::~BasicString() {}
PluginApp::PluginApp(IDispatcher&, BasicString<char>, const Bundle&, const Bundle&) {}
PluginApp::~PluginApp() {}
void PluginApp::post(Runnable* task, unsigned delay_ms) { queue->post(task, delay_ms); }
}

namespace {
struct Probe : bmw::Runnable {
    long long ran;
    Probe() : ran(0) {}
    void run() { __sync_lock_test_and_set(&ran, (long long)page_runtime::now_ms()); }
};

// posts tasks from a thread of its own, one after the other, and returns the longest a task waited
long long longest(bmw::PluginApp& page, unsigned tasks) {
    long long worst = 0;
    for (unsigned i = 0; i < tasks; ++i) {
        Probe probe;
        const long long posted = (long long)page_runtime::now_ms();
        page.post(&probe, 0);
        while (!__sync_fetch_and_add(&probe.ran, 0)) usleep(200);
        if (probe.ran - posted > worst) worst = probe.ran - posted;
        usleep(300 + i * 97 % 3000);
    }
    return worst;
}

long long measure(bool kept, bool stepped) {
    bmw::Queue queue;
    bmw::queue = &queue;
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    bmw::PluginApp page(dispatcher, bmw::BasicString<char>("test"), bundle, bundle);
    page_runtime::KeepAlive keep(page);
    pthread_t thread;
    assert(!pthread_create(&thread, 0, bmw::Queue::thread, &queue));
    if (kept) keep.start();
    if (stepped) {
        usleep(100000);
        __sync_fetch_and_sub(&queue.wall_shift, 20000);  // the car sets its clock back
        usleep(2500000);                                 // by then another task has taken the place
    }
    const long long worst = longest(page, kept ? 400 : 60);
    keep.close();
    __sync_fetch_and_add(&queue.stop, 1);
    queue.post(new Probe, 0);
    pthread_join(thread, 0);
    return worst;
}
}

int main() {
    const long long bare = measure(false, false), kept = measure(true, false), stepped = measure(true, true);
    printf("longest wait of a task: %lld ms without the empty task, %lld ms with it, %lld ms after the clock was set "
           "back\n", bare, kept, stepped);
    assert(bare > 1000);  // the weakness is there, or this test shows nothing
    assert(kept < 400 && stepped < 400);  // 250 ms and some slack for a busy machine
    puts("keep alive passed");
}
