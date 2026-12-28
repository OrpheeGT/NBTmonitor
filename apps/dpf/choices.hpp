// SPDX-License-Identifier: GPL-3.0-only
// the one-line files of the app's folder that the page and the reader both read
#ifndef APPS_DPF_CHOICES_HPP
#define APPS_DPF_CHOICES_HPP
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

namespace dpf {
// the word of such a one-line file, empty when the file is missing
inline void kept(const char* path, char (&word)[4]) {
    memset(word, 0, sizeof word);
    const int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return;
    const ssize_t got = read(fd, word, sizeof word - 1);
    close(fd);
    if (got > 0 && word[got - 1] == '\n') word[got - 1] = 0;
}

// the cylinders of the engine, as the installer wrote them
inline unsigned load_cylinders(const char* path) {
    char word[4];
    kept(path, word);
    return !strcmp(word, "6") ? 6 : 4;
}

// whether the engine has an oil pressure sensor: it has, unless the setup was told it is an N57
inline bool load_sensor(const char* path) {
    char word[4];
    kept(path, word);
    return strcmp(word, "0") != 0;
}
}
#endif
