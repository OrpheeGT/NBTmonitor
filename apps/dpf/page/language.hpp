// SPDX-License-Identifier: GPL-3.0-only
// the language picked in the setup on the PC: a line in the app's folder
#ifndef APPS_DPF_PAGE_LANGUAGE_HPP
#define APPS_DPF_PAGE_LANGUAGE_HPP
#include "apps/dpf/page/settings.hpp"

namespace dpf_page {
enum Language { romanian, english, french, german, language_count };

inline const char* language_code(unsigned language) {
    static const char* const codes[language_count] = {"ro", "en", "fr", "de"};
    return codes[language < language_count ? language : unsigned(english)];
}

inline unsigned load_language(const char* path) {
    char word[4];
    kept(path, word);
    for (unsigned i = 0; i < language_count; ++i)
        if (!strcmp(word, language_code(i))) return i;
    return english;
}
}
#endif
