// SPDX-License-Identifier: GPL-3.0-only
// a popup of the page over whatever the head unit shows, closed by its button or after a while
#ifndef PLATFORM_IDRIVE_POPUP_HPP
#define PLATFORM_IDRIVE_POPUP_HPP
#include "platform/idrive/idrive_framework.hpp"
#include "platform/idrive/page_runtime.hpp"
#include "platform/idrive/text.hpp"

#ifndef POPUP_SHOWN_MS
#define POPUP_SHOWN_MS 20000
#endif

namespace page_runtime {
// every call comes on the page's own thread
class Popup {
public:
    // ids in tools/build/first_start_notice.py
    enum { state = 970, event = 971, dismiss = 972, title_model = 973, button_model = 974, line_model = 976 };
    enum { lines = 2 };

    explicit Popup(bmw::PluginApp& page) : page_(page), since_(0), shown_(false) {
        bmw::FocusHandler focus = {this, onFocus}, button = {this, onDismiss};
        page.addHandler(state, 1, focus);
        page.addHandler(dismiss, button);
    }

    void open(const char* title, const char* const* text, const char* button) {
        write_text(page_, title_model, title);
        write_text(page_, button_model, button);
        for (unsigned i = 0; i < lines; ++i) write_text(page_, line_model + i, text[i]);
        page_.triggerEvent(event);
    }

    // closes itself some time after it came up, which iDrive may put off
    void step(uint64_t ms) {
        if (shown_ && ms - since_ >= uint64_t(POPUP_SHOWN_MS)) hide();
    }

private:
    static bool onFocus(void* context, const bmw::Parcel& parcel) {
        Popup& popup = *static_cast<Popup*>(context);
        bool shown = false;
        if (!parcel.readBool(shown)) return false;
        popup.shown_ = shown;
        popup.since_ = now_ms();
        return true;
    }

    static bool onDismiss(void* context, const bmw::Parcel&) {
        static_cast<Popup*>(context)->hide();
        return true;
    }

    // iDrive does not check that the popup is still open
    void hide() {
        const bool shown = shown_;
        shown_ = false;
        if (shown) page_.triggerEvent(event, bmw::Parcel(false));
    }

    bmw::PluginApp& page_;
    uint64_t since_;
    bool shown_;
};
}
#endif
