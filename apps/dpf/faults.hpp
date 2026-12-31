// SPDX-License-Identifier: GPL-3.0-only
// the fault codes of the engine control unit as last read, and the page's one request to clear them
#ifndef APPS_DPF_FAULTS_HPP
#define APPS_DPF_FAULTS_HPP
#include "apps/dpf/record.hpp"

namespace dpf {
enum { max_faults = 100, faults_bytes = 1200 };
enum { fault_failed_now = 0x01, fault_confirmed = 0x08 };  // bits of a code's status byte

struct Faults {
    uint64_t stamp_ms;          // zero when not read
    unsigned count;             // how many the unit reported
    uint32_t code[max_faults];  // the first ones: the code's three bytes, then its status byte
    uint64_t refused_ms;        // when the unit refused the last clearing, zero when it did not
    uint64_t cleared_ms;        // when the unit did the last clearing, zero when it did not

    Faults() : stamp_ms(0), count(0), code(), refused_ms(0), cleared_ms(0) {}
    // a list read after a clearing keeps the unit's answer to it
    void keep_answer(const Faults& old) { refused_ms = old.refused_ms; cleared_ms = old.cleared_ms; }
    unsigned listed() const { return count < unsigned(max_faults) ? count : unsigned(max_faults); }
    bool complete() const { return stamp_ms && count <= unsigned(max_faults); }  // every code is in the list
};

// "F2 <ms> <count> <refused_ms> <cleared_ms>" and one number per listed code
inline int format_faults(char* line, size_t size, const Faults& faults) {
    const unsigned long long ms = faults.stamp_ms, refused_ms = faults.refused_ms, cleared_ms = faults.cleared_ms;
    int used = snprintf(line, size, "F2 %llu %u %llu %llu", ms, faults.count, refused_ms, cleared_ms);
    for (unsigned i = 0; i < faults.listed() && used > 0 && size_t(used) < size; ++i)
        used += snprintf(line + used, size - used, " %lu", (unsigned long)faults.code[i]);
    if (used <= 0 || size_t(used) + 2 > size) return -1;
    line[used++] = '\n';
    line[used] = 0;
    return used;
}

inline bool parse_faults(const char* line, Faults& out) {
    if (!line || strncmp(line, "F2", 2)) return false;
    const char* p = line + 2;
    long long ms, count, refused_ms, cleared_ms, code;
    if (!detail::space(p) || !detail::number(p, ms, false) || !detail::space(p) ||
        !detail::number(p, count, false, 10000) || !detail::space(p) ||
        !detail::number(p, refused_ms, false) || !detail::space(p) || !detail::number(p, cleared_ms, false))
        return false;
    Faults parsed;
    parsed.stamp_ms = (uint64_t)ms;
    parsed.refused_ms = (uint64_t)refused_ms;
    parsed.cleared_ms = (uint64_t)cleared_ms;
    parsed.count = unsigned(count);
    for (unsigned i = 0; i < parsed.listed(); ++i) {
        if (!detail::space(p) || !detail::number(p, code, false, 0xFFFFFFFFLL)) return false;
        parsed.code[i] = uint32_t(code);
    }
    if (*p++ != '\n' || *p) return false;
    out = parsed;
    return true;
}

// the page writes this line once, after the driver confirmed; the reader removes it before it clears
inline int format_clear(char* line, size_t size, uint64_t ms) {
    return snprintf(line, size, "C1 %llu\n", (unsigned long long)ms);
}

inline bool parse_clear(const char* line, uint64_t& ms) {
    long long stamp;
    if (!line || strncmp(line, "C1", 2)) return false;
    const char* p = line + 2;
    if (!detail::space(p) || !detail::number(p, stamp, false) || !stamp || *p++ != '\n' || *p) return false;
    ms = (uint64_t)stamp;
    return true;
}
}
#endif
