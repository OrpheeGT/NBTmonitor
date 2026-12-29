// SPDX-License-Identifier: GPL-3.0-only
// one-line files of the app's folder: what the Option menu keeps, and what the setup wrote for the page
#ifndef APPS_DPF_PAGE_SETTINGS_HPP
#define APPS_DPF_PAGE_SETTINGS_HPP
#include "apps/dpf/choices.hpp"
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

namespace dpf_page {
using dpf::kept;
using dpf::load_cylinders;
using dpf::load_sensor;

inline bool load_animations(const char* path) {
    char word[4];
    kept(path, word);
    return strcmp(word, "0") != 0;
}

// whether the car has its particulate filter: it has, unless the setup was told otherwise
inline bool load_filter(const char* path) {
    char word[4];
    kept(path, word);
    return strcmp(word, "0") != 0;
}

// whether a one-line file says this word: false without the file
inline bool load_word(const char* path, const char* expected) {
    char word[4];
    kept(path, word);
    return !strcmp(word, expected);
}

// written beside it and renamed, so a power cut leaves the old choice or the new one
inline bool save(const char* path, const char* line) {
    char temporary[128];
    if (snprintf(temporary, sizeof temporary, "%s.tmp", path) >= int(sizeof temporary)) return false;
    unlink(temporary);
    const int fd = open(temporary, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return false;
    const ssize_t size = ssize_t(strlen(line));
    const bool written = write(fd, line, size) == size && fsync(fd) == 0;
    if (close(fd) != 0 || !written || rename(temporary, path) != 0) {
        unlink(temporary);
        return false;
    }
    return true;
}

inline bool save_animations(const char* path, bool on) { return save(path, on ? "1\n" : "0\n"); }
}
#endif
