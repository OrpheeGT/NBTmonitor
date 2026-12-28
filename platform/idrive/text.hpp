// SPDX-License-Identifier: GPL-3.0-only
// writes a text to a text model: the framework takes each byte of a plain string for a whole letter
#ifndef PLATFORM_IDRIVE_TEXT_HPP
#define PLATFORM_IDRIVE_TEXT_HPP
#include "platform/idrive/idrive_framework.hpp"
#include "platform/idrive/letters.hpp"

namespace page_runtime {
enum { text_letters = 160 };

// IDRIVE_WIDE_TEXT: set by the build when the framework libraries export what a wide string needs
inline bool write_text(bmw::PluginApp& page, unsigned model, const char* text) {
#ifdef IDRIVE_WIDE_TEXT
    unsigned short wide[text_letters];
    to_wide(text, wide, text_letters);
    return page.updateModel(model, bmw::BasicString<unsigned short>(wide));
#else
    char bytes[text_letters];
    to_bytes(text, bytes, sizeof bytes);
    return page.updateModel(model, bytes);
#endif
}
}
#endif
