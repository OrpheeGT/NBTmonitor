// SPDX-License-Identifier: GPL-3.0-only
// the engine's fault codes by name in each language: the lists the build found in local/, else the built-in ones
#ifndef APPS_DPF_PAGE_FAULT_NAMES_HPP
#define APPS_DPF_PAGE_FAULT_NAMES_HPP
#include "apps/dpf/page/fault_short_de.hpp"
#include "apps/dpf/page/fault_short_en.hpp"
#include "apps/dpf/page/fault_short_fr.hpp"
#include "apps/dpf/page/fault_short_ro.hpp"
#include "apps/dpf/page/language.hpp"

#ifdef DPF_FAULT_TEXTS
namespace dpf_page {
#include "apps/dpf/page/fault_texts.inc"  // written by the build
}
#endif

namespace dpf_page {
inline FaultList short_list(unsigned language) {
    static const FaultList all[language_count] = {
        {short_names_ro, sizeof short_names_ro / sizeof *short_names_ro},
        {short_names_en, sizeof short_names_en / sizeof *short_names_en},
        {short_names_fr, sizeof short_names_fr / sizeof *short_names_fr},
        {short_names_de, sizeof short_names_de / sizeof *short_names_de}};
    return all[language < language_count ? language : unsigned(english)];
}

// a language's name of a code: the one of its list, else its built-in one
inline const char* named(unsigned language, unsigned long code) {
#ifdef DPF_FAULT_TEXTS
    if (language < language_count)
        if (const char* found = found_in(fault_lists[language], code)) return found;
#endif
    return found_in(short_list(language), code);
}

// a code neither of the two knows is named in English, if it is known there
inline const char* fault_name(unsigned long code, const char* unnamed = "No short text for this code",
                              unsigned language = english) {
    const char* found = named(language, code);
    if (!found && language != english) found = named(english, code);
    return found ? found : unnamed;
}
}
#endif
