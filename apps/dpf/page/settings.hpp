// SPDX-License-Identifier: GPL-3.0-only
// one-line files of the app's folder: the cylinders the installer wrote and what the Option menu keeps
#ifndef APPS_DPF_PAGE_SETTINGS_HPP
#define APPS_DPF_PAGE_SETTINGS_HPP
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

namespace dpf_page {
// the word of such a one-line file, empty when the file is missing
inline void kept(const char* path, char (&word)[4]) {
    memset(word, 0, sizeof word);
    const int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return;
    const ssize_t got = read(fd, word, sizeof word - 1);
    close(fd);
    if (got > 0 && word[got - 1] == '\n') word[got - 1] = 0;
}

inline unsigned load_cylinders(const char* path) {
    char word[4];
    kept(path, word);
    return !strcmp(word, "6") ? 6 : 4;
}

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
