// SPDX-License-Identifier: GPL-3.0-only
// a demand for any metric alone, or for all of them, is read as written
#include "apps/dpf/ram_files.h"
#undef RAM3_DPF_DEMAND
#define RAM3_DPF_DEMAND "dpf-demand"
#undef RAM3_DPF_RESTART
#define RAM3_DPF_RESTART "dpf-restart"
#include "apps/dpf/reader/files.hpp"
#include <assert.h>
#include <stdio.h>

namespace {
void ask(dpf::mask_t mask, uint64_t ms) {
    char line[48];
    const int size = dpf::format_demand(line, sizeof line, ms, mask);
    const int fd = open(RAM3_DPF_DEMAND, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    assert(size > 0 && fd >= 0 && write(fd, line, size) == size && close(fd) == 0);
}

// a restart the page asked for is taken once, and not when the line is old
void restarts() {
    using namespace dpf_reader;
    for (unsigned late = 0; late < 2; ++late) {
        char line[32];
        const int size = dpf::format_clear(line, sizeof line, 1000);
        const int fd = open(RAM3_DPF_RESTART, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        assert(size > 0 && fd >= 0 && write(fd, line, size) == size && close(fd) == 0);
        assert(restartAsked(late ? 1000 + kClearFreshMs : 1001) == !late && !restartAsked(1001));
    }
}
}

int main() {
    using namespace dpf_reader;
    dpf::mask_t mask;
    for (unsigned i = 0; i <= dpf::fuel_flow; ++i) {  // the computed fuel flow is never asked
        const dpf::mask_t wanted = i < dpf::fuel_flow ? dpf::bit(i) : dpf::all_metrics;
        ask(wanted, 1000);
        assert(demand(1001, mask) && mask == wanted);
    }
    assert(demand(1000 + kFreshMs, mask) && mask == kIdle);
    unlink(RAM3_DPF_DEMAND);
    assert(demand(1001, mask) && mask == kIdle);
    restarts();
    puts("DPF demand checks passed");
}
