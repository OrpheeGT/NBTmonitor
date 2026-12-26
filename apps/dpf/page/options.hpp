// SPDX-License-Identifier: GPL-3.0-only
// OPTION > Settings of the page: the animations, the language and the restart of the head unit
#ifndef APPS_DPF_PAGE_OPTIONS_HPP
#define APPS_DPF_PAGE_OPTIONS_HPP
#include "apps/dpf/home.h"
#include "apps/dpf/page/codes.hpp"
#include "apps/dpf/page/language.hpp"
#include "apps/dpf/page/settings.hpp"
#include "apps/dpf/ram_files.h"
#include "platform/sport-page/sport-page.hpp"

namespace sport_page {
class DpfOptions : public Screen {
public:
    // menu 0 has the animations on or off, menu 1 the languages
    unsigned choices(unsigned menu) const { return menu ? unsigned(dpf_page::language_count) : 2; }
    unsigned choice(unsigned menu) const { return menu ? chosen_ : still_; }
    void choose(unsigned menu, unsigned i) {
        if (menu) chosen_ = i;
        else still_ = i != 0;
    }
    bool store(unsigned menu, unsigned i) const {
        if (menu) return dpf_page::save_language(DPF_PACKS, DPF_LANGUAGE, i);
        return dpf_page::save_animations(DPF_ANIMATIONS, !i);
    }
    // the reader takes this line and sends the restart
    bool restartable() const { return true; }
    void restart() { dpf_page::write_clear(page_runtime::now_ms(), RAM3_DPF_RESTART); }

protected:
    DpfOptions() : still_(!dpf_page::load_animations(DPF_ANIMATIONS)),
                   language_(dpf_page::load_language(DPF_LANGUAGE)), chosen_(language_) {}
    ~DpfOptions() {}
    unsigned still_;  // 1 with the animations off
    unsigned language_, chosen_;  // of this start, as the images are, and as picked for the next one
};
}
#endif
