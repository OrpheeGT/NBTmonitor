// SPDX-License-Identifier: GPL-3.0-only
// DPF metric reader process
#include "apps/dpf/choices.hpp"
#include "apps/dpf/home.h"
#include "apps/dpf/reader/files.hpp"
#include "apps/dpf/reader/profile.hpp"
#include "apps/dpf/reader/transport.hpp"
#include "apps/dpf/reader/diagnostics.hpp"
#include "apps/dpf/reader/enet.hpp"
#include "apps/dpf/reader/xdrive.hpp"

namespace dpf_reader {
namespace {
volatile sig_atomic_t stopping = 0;

void stop(int) { stopping = 1; }

bool setup() {
    struct sigaction action;
    memset(&action, 0, sizeof action);
    action.sa_handler = &stop;
    if (sigemptyset(&action.sa_mask) || sigaction(SIGTERM, &action, NULL) || sigaction(SIGINT, &action, NULL) ||
        signal(SIGPIPE, SIG_IGN) == SIG_ERR) return false;
    // the MOST client prints to stdout; only the diagnostics on stderr belong in the log
    const int sink = open("/dev/null", O_WRONLY);
    if (sink < 0) return false;
    const bool ok = dup2(sink, STDOUT_FILENO) >= 0;
    if (sink != STDOUT_FILENO) close(sink);
    return ok;
}

void clear(Transport& tunnel, const Samples& samples) {
    if (keepFaults(samples.faults)) tunnel.clear();
    else fprintf(stderr, "nbt_dpf clear faults not sent: no copy of the codes\n");
}

// whether nothing has been asked for long enough. looked at each second: the Option menu, where that time is
// chosen, already takes the page's focus
bool left(long long now_ms, long long wanted_ms, long long& look_ms) {
    if (now_ms < look_ms) return false;
    look_ms = now_ms + 1000;
    return now_ms - wanted_ms >= dpf::reader_stay(DPF_READY, DPF_ALERT, DPF_FILTER);
}

Status run(Transport& tunnel, const Table& table) {
    const long long begun_ms = nowMs();
    long long wanted_ms = begun_ms, look_ms = begun_ms;
    Samples samples;
    Diagnostics diagnostics;
    bool started = false, active = false, shown = false;
    dpf::mask_t asked = kIdle;
    while (!stopping) {
        const long long now_ms = nowMs();
        dpf::mask_t mask;
        if (!demand(now_ms, mask) || now_ms < wanted_ms) {
            fprintf(stderr, "nbt_dpf invalid demand or clock\n");
            return kLocal;
        }
        if (xdriveAsked(now_ms)) return kOk;  // the reader started next serves it, off MOST
        const bool want = mask != kIdle;
        // the unit's own server first, the diagnostic tunnel only when that does not restart it
        const bool restart = restartAsked(now_ms) && restartOwnUnit("127.0.0.1", kEnetPort, kEnetWaitMs, stderr);
        if (want && mask != asked) fprintf(stderr, "nbt_dpf page asks mask=%llX\n", asked = mask);
        if (want) wanted_ms = now_ms;
        if (want || restart) {  // the Option menu may ask for a restart while nothing is read
            if (!started && !tunnel.start(&stopping)) return kLink;
            started = true;
        }
        if (!want && active) {
            samples = Samples();
            if (!clearSamples()) return kLocal;
        }
        active = want;
        if (restart) tunnel.restart();
        if (started && want && clearAsked(now_ms)) clear(tunnel, samples);
        if (started) {
            Event event;
            bool updated;
            const bool trimmed = samples.retain(mask);
            const Status status = tunnel.poll(mask, samples, updated, event);
            if (status != kOk || updated) diagnostics.log(stderr, event, status);
            if (status != kOk) return status;
            if (updated) diagnostics.arrived(stderr, table, samples);
            if (!shown && samples.any()) {
                shown = true;
                fprintf(stderr, "nbt_dpf first value after %lld ms\n", nowMs() - begun_ms);
            }
            if (want && (trimmed || updated) && !publish(samples)) return kLocal;
        }
        if (!want && left(now_ms, wanted_ms, look_ms)) return kOk;
        usleep(want ? 10000 : 25000);
    }
    return kOk;
}
}
}

int main(int argc, char**) {
    using namespace dpf_reader;
    if (argc != 1) return kUsage;
    static Table table;
    if (!setup() || !load_table(DPF_TABLE, table)) return kUsage;
    const unsigned oil = dpf::load_oil(DPF_OIL_SENSOR);
    if (oil == dpf::oil_none) table.noOilSensor();
    if (oil == dpf::oil_switch) table.oilSwitch();
    if (!lockReader(kLockWaitMs)) { fprintf(stderr, "nbt_dpf reader lock unavailable\n"); return kLocked; }
    fputs("nbt_dpf start build=32\n", stderr);
    // the survey of further values was read on the car: it stays off, so it costs no requests
    static Transport tunnel(table, false);
    serveXdrive();  // before the tunnel: two programs must not ask the car at once
    Status status = clearSamples() ? run(tunnel, table) : kLocal;
    stopping = 1;
    if (!clearSamples()) status = kLocal;
    // a process held in a MOST call that never returns would keep the lock; not while a send of its own may be out
    if (status != kExchange) close(open(RAM3_DPF_LOCK, O_WRONLY));
    fprintf(stderr, "nbt_dpf exit=%d\n", int(status));
    // DSI retains callbacks until process exit
    _exit(status);
}
