// SPDX-License-Identifier: GPL-3.0-only
// the Option menu's settings: radio buttons for the choices of the screen, and the restart of the head unit
#include "platform/sport-page/page.hpp"

namespace sport_page {
void Page::configureSettings() {
    typedef bool (*Handler)(void*, const bmw::Parcel&);
    static const Handler buttons[settings_menus][max_choices] = {
        {&Page::option<0, 0>, &Page::option<0, 1>, &Page::option<0, 2>, &Page::option<0, 3>},
        {&Page::option<1, 0>, &Page::option<1, 1>, &Page::option<1, 2>, &Page::option<1, 3>},
        {&Page::option<2, 0>, &Page::option<2, 1>, &Page::option<2, 2>, &Page::option<2, 3>}};
    static const Handler opened[settings_menus] = {&Page::menuFocus<0>, &Page::menuFocus<1>, &Page::menuFocus<2>};
    for (unsigned m = 0; m < settings_menus; ++m) {
        if (!screen_.choices(m)) continue;
        for (unsigned i = 0; i < screen_.choices(m) && i < max_choices; ++i) {
            const bmw::FocusHandler button = {this, buttons[m][i]};
            addHandler(settings_menu(m).action + i, button);
        }
        const bmw::FocusHandler shown = {this, opened[m]};
        addHandler(settings_menu(m).state, 1, shown);
    }
    const bmw::FocusHandler reboot = {this, askRestart};
    if (screen_.restartable()) addHandler(restart_action, reboot);
}

// a restart the driver asks for is not a failed start, also while a new page is still proving itself
bool Page::askRestart(void* object, const bmw::Parcel&) {
    Page& p = *static_cast<Page*>(object);
    pthread_mutex_lock(&p.lock_);
    const bool live = !p.closing_;
    if (live) {
        unlink(files.guard.attempt);
        unlink(files.active);
        page_guard::sync_directory(files.guard.directory);
        p.screen_.restart();
        p.startProgram(p.screen_.program(), page_runtime::now_ms());
    }
    pthread_mutex_unlock(&p.lock_);
    if (!live) return false;
    note("restart asked");
    return true;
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
    const bool changed = !closing_ && wanted != before, watched = screen_.watches();
    if (changed) screen_.choose(menu, wanted);
    pthread_mutex_unlock(&lock_);
    if (changed && !screen_.store(menu, wanted)) {
        // back to the kept choice, so the radio buttons show what the next start will use
        note("setting not saved");
        pthread_mutex_lock(&lock_);
        if (screen_.choice(menu) == wanted) screen_.choose(menu, before);
        pthread_mutex_unlock(&lock_);
    }
    if (!watched && screen_.watches()) watching_.chosen();
    tickSettings(menu);
    return true;
}
}
