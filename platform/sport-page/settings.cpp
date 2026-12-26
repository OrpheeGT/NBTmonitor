// SPDX-License-Identifier: GPL-3.0-only
// the Option menu's settings: a radio button for each choice of the screen, which keeps the chosen one
#include "platform/sport-page/page.hpp"

namespace sport_page {
void Page::configureSettings() {
    typedef bool (*Handler)(void*, const bmw::Parcel&);
    static const Handler buttons[settings_menus][max_choices] = {
        {&Page::option<0, 0>, &Page::option<0, 1>, &Page::option<0, 2>, &Page::option<0, 3>},
        {&Page::option<1, 0>, &Page::option<1, 1>, &Page::option<1, 2>, &Page::option<1, 3>}};
    static const Handler opened[settings_menus] = {&Page::menuFocus<0>, &Page::menuFocus<1>};
    for (unsigned m = 0; m < settings_menus; ++m) {
        if (!screen_.choices(m)) continue;
        for (unsigned i = 0; i < screen_.choices(m) && i < max_choices; ++i) {
            const bmw::FocusHandler button = {this, buttons[m][i]};
            addHandler(settings_menu(m).action + i, button);
        }
        const bmw::FocusHandler shown = {this, opened[m]};
        addHandler(settings_menu(m).state, 1, shown);
    }
}

// the radio buttons are checkboxes underneath: a press may untick the ticked one, so all are sent again
void Page::tickSettings(unsigned menu) {
    pthread_mutex_lock(&lock_);
    const unsigned chosen = screen_.choice(menu);
    pthread_mutex_unlock(&lock_);
    for (unsigned i = 0; i < screen_.choices(menu) && i < max_choices; ++i)
        updateModel(settings_menu(menu).tick + i, i == chosen);
}

bool Page::take(unsigned menu, unsigned wanted) {
    pthread_mutex_lock(&lock_);
    const unsigned before = screen_.choice(menu);
    const bool changed = !closing_ && wanted != before;
    if (changed) screen_.choose(menu, wanted);
    pthread_mutex_unlock(&lock_);
    if (changed && !screen_.store(menu, wanted)) {
        // back to the kept choice, so the radio buttons show what the next start will use
        note("setting not saved");
        pthread_mutex_lock(&lock_);
        if (screen_.choice(menu) == wanted) screen_.choose(menu, before);
        pthread_mutex_unlock(&lock_);
    }
    tickSettings(menu);
    return true;
}
}
