// SPDX-License-Identifier: GPL-3.0-only
// the shared page harness with the DPF screen
#ifndef APPS_DPF_PAGE_TEST_PAGE_HOST_HPP
#define APPS_DPF_PAGE_TEST_PAGE_HOST_HPP
#define DPF_CYLINDERS "test-dpf-cylinders"
#define DPF_ANIMATIONS "test-dpf-animations"
#define DPF_LANGUAGE "test-dpf-language"
#define DPF_PACKS "test-dpf-packs"
#include "platform/sport-page/test_hmi_host.hpp"
#include "apps/dpf/ram_files.h"
#undef RAM3_DPF_RESTART
#define RAM3_DPF_RESTART "test-dpf-restart"
#include "apps/dpf/page/dpf.hpp"
#include <sys/stat.h>

TEST_SPORT_FILES("libDpf.so", "DPF");

inline void press(const bmw::FocusHandler& button) { assert(button.function(button.object, bmw::Parcel())); }

inline bool shows(unsigned backdrop, const char* title) {
    return bmw::models[dpf_page::backdrop] == backdrop && !strcmp(bmw::title, title);
}

// the button of a page is the action after the flag's: choices[0] is the filter's
inline void open(unsigned page) {
    press(bmw::choices[page - 1]);
    bmw::dispatch();
}
// where in the order of the writes since a mark a model was first written, -1 when it was not
inline int written(unsigned mark, unsigned model) {
    for (unsigned i = mark; i < bmw::ordered; ++i)
        if (bmw::order[i % 1024] == model) return int(i - mark);
    return -1;
}

// the image models in the order of the writes since a mark, the first of them
inline unsigned firstImage(unsigned mark) {
    for (unsigned i = mark; i < bmw::ordered; ++i) {
        const unsigned model = bmw::order[i % 1024];
        if (model >= dpf_page::backdrop && model <= dpf_page::last_slot) return model;
    }
    return 0;
}

// leaving a page: its words go first, then the new backdrop and picture, and the figures after them
inline void turns() {
    open(dpf_page::gearbox_page);
    unsigned mark = bmw::ordered;
    open(dpf_page::engine_page);
    assert(firstImage(mark) == dpf_page::backdrop);
    for (unsigned i = 0; i < 10; ++i) {
        const int cleared = written(mark, dpf_page::clutch_texts + i);
        assert(cleared >= 0 && cleared < written(mark, dpf_page::backdrop));
        assert(!bmw::labels[dpf_page::clutch_texts + i][0]);
    }
    mark = bmw::ordered;
    open(dpf_page::faults_page);
    assert(firstImage(mark) == dpf_page::backdrop);
    const int picture = written(mark, dpf_page::picture), figure = written(mark, dpf_page::soot_cells);
    assert(picture >= 0 && figure >= 0 && picture < figure);
}

// OPTION > Settings > Animations > Off: the turbo stands still, and On turns it again
static void animations() {
    open(dpf_page::turbo_page);
    assert(bmw::settings[0].function(bmw::settings[0].object, bmw::Parcel(true)));
    assert(bmw::ticks[0][0] == 1 && bmw::ticks[0][1] == 0);
    press(bmw::options[0][1]);
    assert(bmw::ticks[0][0] == 0 && bmw::ticks[0][1] == 1 && !dpf_page::load_animations(DPF_ANIMATIONS));
    for (unsigned beat = 0; beat < 12; ++beat) {
        bmw::dispatch();
        assert(bmw::models[dpf_page::moving] == dpf_page::charges);
    }
    // pressing the ticked one unticks it on screen, so it is sent again
    bmw::ticks[0][1] = 0;
    press(bmw::options[0][1]);
    assert(bmw::ticks[0][1] == 1);
    press(bmw::options[0][0]);
    assert(bmw::ticks[0][0] == 1 && bmw::ticks[0][1] == 0 && dpf_page::load_animations(DPF_ANIMATIONS));
}

static void put(const char* path, const char* words) {
    const int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    assert(fd >= 0 && write(fd, words, strlen(words)) == ssize_t(strlen(words)) && !close(fd));
}

static bool holds(const char* path, const char* words) {
    char text[64] = {};
    const int fd = open(path, O_RDONLY);
    if (fd < 0) return false;
    const ssize_t got = read(fd, text, sizeof text - 1);
    close(fd);
    return got >= 0 && !strcmp(text, words);
}

// OPTION > Settings > Language: the images and texts of the language are put in use for the next start, and the
// words of this start stay. a language whose files are not there is not taken
static void languages() {
    mkdir(DPF_PACKS, 0755);
    put(DPF_PACKS "/images-ro.zip", "romanian images");
    put(DPF_PACKS "/texts-ro.zip", "romanian texts");
    put(DPF_PACKS "/Dpf_ALL_Images.zip", "english images");
    unlink(DPF_PACKS "/images-de.zip");
    assert(bmw::settings[1].function(bmw::settings[1].object, bmw::Parcel(true)));
    assert(bmw::ticks[1][0] == 0 && bmw::ticks[1][1] == 1 && bmw::ticks[1][2] == 0 && bmw::ticks[1][3] == 0);
    press(bmw::options[1][0]);
    assert(bmw::ticks[1][0] == 1 && bmw::ticks[1][1] == 0 && holds(DPF_LANGUAGE, "ro\n"));
    assert(holds(DPF_PACKS "/Dpf_ALL_Images.zip", "romanian images"));
    assert(holds(DPF_PACKS "/Dpf_ALL_Texts.zip", "romanian texts"));
    open(dpf_page::injection_page);
    assert(!strcmp(bmw::title, "Injection"));
    press(bmw::options[1][3]);
    assert(bmw::ticks[1][0] == 1 && bmw::ticks[1][3] == 0 && holds(DPF_LANGUAGE, "ro\n"));
    assert(holds(DPF_PACKS "/Dpf_ALL_Images.zip", "romanian images"));
    unlink(DPF_LANGUAGE);
}

// OPTION > Settings > Reboot > Yes, reboot: the reader is asked and one is started. a start still being
// proven is not counted as a failed one
static void restarting() {
    put("attempt", "1\n");
    put("active", "1\n");
    const unsigned started = sport_page::programs;
    press(bmw::restart);
    assert(sport_page::programs == started + 1 && access("attempt", F_OK) && access("active", F_OK));
    char line[32] = {};
    const int fd = open(RAM3_DPF_RESTART, O_RDONLY);
    uint64_t ms = 0;
    assert(fd >= 0 && read(fd, line, sizeof line - 1) > 0 && !close(fd) && dpf::parse_clear(line, ms));
    assert(ms <= page_runtime::now_ms() && page_runtime::now_ms() < ms + 1000);
}

static void settings() {
    animations();
    languages();
}
#endif
