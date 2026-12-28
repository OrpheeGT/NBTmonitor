// SPDX-License-Identifier: GPL-3.0-only
// host test of the letters a text model is given, with a wide string and with a plain one
#include "platform/idrive/text.hpp"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned short wide_seen[page_runtime::text_letters];
static char bytes_seen[page_runtime::text_letters];

namespace bmw {
template<class T> BasicString<T>::BasicString(const T* text) : characters_(const_cast<T*>(text)) {}
template<class T> BasicString<T>::~BasicString() {}
PluginApp::PluginApp(IDispatcher&, BasicString<char>, const Bundle&, const Bundle&) {}
PluginApp::~PluginApp() {}
bool PluginApp::updateModel(unsigned, const char* text) {
    snprintf(bytes_seen, sizeof bytes_seen, "%s", text);
    return true;
}
bool PluginApp::updateModel(unsigned, const BasicString<unsigned short>& text) {
    unsigned i = 0;
    while ((wide_seen[i] = text.data()[i]) != 0) ++i;
    return true;
}
class IDispatcher {};
class Bundle {};
}

static void expect(const char* text, const unsigned short* wide, const char* bytes) {
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    bmw::PluginApp page(dispatcher, "test", bundle, bundle);
    assert(page_runtime::write_text(page, 1, text));
#ifdef IDRIVE_WIDE_TEXT
    (void)bytes;
    for (unsigned i = 0;; ++i) {
        assert(wide_seen[i] == wide[i]);
        if (!wide[i]) break;
    }
#else
    (void)wide;
    assert(!strcmp(bytes_seen, bytes));
#endif
}

int main() {
    const unsigned short injection[] = {'I', 'n', 'j', 'e', 'c', 0x163, 'i', 'e', 0};
    expect("Injecţie", injection, "Injectie");
    expect("Injecție", injection, "Injectie");  // comma below
    const unsigned short drive[] = {'D', 'a', 'c', 0x103, ' ', 'c', 0xe2, 't', 0};
    expect("Dacă cât", drive, "Daca c\xe2t");
    const unsigned short german[] = {0xdc, 'b', 'e', 'r', ' ', 0x153, 0};
    expect("Über œ", german, "\xdc" "ber oe");
    // a text cut in the middle of a letter ends before it, and a byte that is no letter stays itself
    const unsigned short cut[] = {'a', 0};
    expect("a\xc4", cut, "a");
    const unsigned short stray[] = {0xc4, 'a', 0};
    expect("\xc4" "a", stray, "\xc4" "a");
    expect("", cut + 1, "");
    puts("page text letters passed");
}
