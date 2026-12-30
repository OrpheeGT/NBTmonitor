// SPDX-License-Identifier: GPL-3.0-only
// OPTION > Settings of the page: animations, regeneration alert, quick return and the restart of the head unit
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
    // each menu is on or off
    enum { animations, alert, ready };
    unsigned choices(unsigned) const { return 2; }
    unsigned choice(unsigned menu) const { return off_[menu]; }
    void choose(unsigned menu, unsigned i) { off_[menu] = i != 0; }
    bool store(unsigned menu, unsigned i) const { return dpf_page::save_switch(kept_in(menu), !i); }
    // the reader takes this line and sends the restart
    bool restartable() const { return true; }
    void restart() { dpf_page::write_clear(page_runtime::now_ms(), RAM3_DPF_RESTART); }

protected:
    DpfOptions() : language_(dpf_page::load_language(DPF_LANGUAGE)) {
        for (unsigned m = 0; m < settings_menus; ++m) off_[m] = !dpf_page::load_switch(kept_in(m));
    }
    ~DpfOptions() {}
    unsigned off_[settings_menus];  // 1 with the menu's choice off
    unsigned language_;  // picked in the setup, as the images and texts on the head unit are

private:
    static const char* kept_in(unsigned menu) {
        static const char* const files[settings_menus] = {DPF_ANIMATIONS, DPF_ALERT, DPF_READY};
        return files[menu];
    }
};
}
#endif
