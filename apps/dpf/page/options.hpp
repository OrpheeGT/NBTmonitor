// SPDX-License-Identifier: GPL-3.0-only
// OPTION > Settings of the page: the animations and the restart of the head unit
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
    // one menu: the animations on or off
    unsigned choices(unsigned menu) const { return menu ? 0 : 2; }
    unsigned choice(unsigned) const { return still_; }
    void choose(unsigned, unsigned i) { still_ = i != 0; }
    bool store(unsigned, unsigned i) const { return dpf_page::save_animations(DPF_ANIMATIONS, !i); }
    // the reader takes this line and sends the restart
    bool restartable() const { return true; }
    void restart() { dpf_page::write_clear(page_runtime::now_ms(), RAM3_DPF_RESTART); }

protected:
    DpfOptions() : still_(!dpf_page::load_animations(DPF_ANIMATIONS)),
                   language_(dpf_page::load_language(DPF_LANGUAGE)) {}
    ~DpfOptions() {}
    unsigned still_;  // 1 with the animations off
    unsigned language_;  // picked in the setup, as the images and texts on the head unit are
};
}
#endif
