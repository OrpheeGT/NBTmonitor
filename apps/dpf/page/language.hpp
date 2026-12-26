// SPDX-License-Identifier: GPL-3.0-only
// OPTION > Settings > Language: the choice kept in the app's folder, and its images and texts put in use
#ifndef APPS_DPF_PAGE_LANGUAGE_HPP
#define APPS_DPF_PAGE_LANGUAGE_HPP
#include "apps/dpf/page/settings.hpp"

namespace dpf_page {
// the order of the radio buttons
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

// copied to aside, which is renamed later so that no half of a file is ever in use
inline bool copy_aside(const char* from, const char* aside) {
    const int in = open(from, O_RDONLY | O_NONBLOCK);
    if (in < 0) return false;
    unlink(aside);
    const int out = open(aside, O_WRONLY | O_CREAT | O_EXCL, 0644);
    char block[4096];
    ssize_t got = -1;
    bool whole = out >= 0;
    while (whole && (got = read(in, block, sizeof block)) > 0) whole = write(out, block, got) == got;
    whole = whole && got == 0 && fsync(out) == 0;
    if (out >= 0 && close(out) != 0) whole = false;
    close(in);
    if (!whole) unlink(aside);
    return whole;
}

// iDrive reads the images and the texts in use at its next start
inline bool save_language(const char* folder, const char* path, unsigned language) {
    static const char* const packs[2] = {"images", "texts"};
    static const char* const used[2] = {"Dpf_ALL_Images.zip", "Dpf_ALL_Texts.zip"};
    char from[160], target[2][160], aside[2][168];
    bool whole = true;
    for (unsigned i = 0; i < 2 && whole; ++i) {
        snprintf(from, sizeof from, "%s/%s-%s.zip", folder, packs[i], language_code(language));
        snprintf(target[i], sizeof target[i], "%s/%s", folder, used[i]);
        snprintf(aside[i], sizeof aside[i], "%s.tmp", target[i]);
        whole = copy_aside(from, aside[i]);
    }
    for (unsigned i = 0; i < 2 && whole; ++i) whole = rename(aside[i], target[i]) == 0;
    for (unsigned i = 0; i < 2 && !whole; ++i) unlink(aside[i]);
    char line[8];
    snprintf(line, sizeof line, "%s\n", language_code(language));
    return whole && save(path, line);
}
}
#endif
