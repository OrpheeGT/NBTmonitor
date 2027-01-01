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

// what tells the engine's oil pressure: a sensor (B47, B57), nothing the app reads (N57) or a switch (N47)
enum { oil_none, oil_sensor, oil_switch };

// as the setup wrote it: 0 for none, 2 for the switch, the sensor otherwise
inline unsigned load_oil(const char* path) {
    char word[4];
    kept(path, word);
    return !strcmp(word, "0") ? oil_none : !strcmp(word, "2") ? oil_switch : oil_sensor;
}

// what is on until its file says 0: a choice of the Option menu, or the car's particulate filter
inline bool load_switch(const char* path) {
    char word[4];
    kept(path, word);
    return strcmp(word, "0") != 0;
}

// how long the reader stays once nothing is asked: long enough for a camera or a call over the page, or so that
// the values are there at once when it comes back. the alert's looks would else start the reader each time
enum { leave_ms = 10000, stay_ms = 300000 };
inline int reader_stay(const char* ready, const char* alert, const char* filter) {
    return load_switch(ready) || (load_switch(alert) && load_switch(filter)) ? stay_ms : leave_ms;
}
}
#endif
