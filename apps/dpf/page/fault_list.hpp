// SPDX-License-Identifier: GPL-3.0-only
// a table of fault codes by name, sorted by code
#ifndef APPS_DPF_PAGE_FAULT_LIST_HPP
#define APPS_DPF_PAGE_FAULT_LIST_HPP

namespace dpf_page {
struct FaultName {
    unsigned long code;  // the three bytes of a code as the unit sends them
    const char* text;
};
struct FaultList {
    const FaultName* names;
    unsigned count;
};

// the table's name of a code, 0 without one
inline const char* found_in(const FaultList& list, unsigned long code) {
    unsigned low = 0, high = list.count;
    while (low < high) {
        const unsigned middle = (low + high) / 2;
        if (list.names[middle].code == code) return list.names[middle].text;
        if (list.names[middle].code < code) low = middle + 1;
        else high = middle;
    }
    return 0;
}
}
#endif
