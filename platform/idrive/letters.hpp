// SPDX-License-Identifier: GPL-3.0-only
// the letters of the page's texts, kept in UTF-8, as the framework's two kinds of string take them
#ifndef PLATFORM_IDRIVE_LETTERS_HPP
#define PLATFORM_IDRIVE_LETTERS_HPP
#include <stddef.h>

namespace page_runtime {
// the next letter; a byte that starts none is itself, and a letter cut off by the end of the text is none
inline unsigned next_letter(const unsigned char*& at) {
    const unsigned first = *at++;
    const unsigned more = first >= 0xf0 ? 3 : first >= 0xe0 ? 2 : first >= 0xc0 ? 1 : 0;
    if (!more) return first;
    unsigned letter = first & (0x3fu >> more);
    for (unsigned i = 0; i < more; ++i) {
        if (!at[i]) {
            at += i;
            return 0;
        }
        if ((at[i] & 0xc0) != 0x80) return first;
        letter = (letter << 6) | (at[i] & 0x3fu);
    }
    at += more;
    return letter < 0x10000 ? letter : '?';
}

// s and t with a comma below: the head unit's own font may only have them with a cedilla
inline unsigned drawn_letter(unsigned letter) {
    static const unsigned cedilla[] = {0x15e, 0x15f, 0x162, 0x163};
    return letter >= 0x218 && letter <= 0x21b ? cedilla[letter - 0x218] : letter;
}

inline void to_wide(const char* text, unsigned short* wide, size_t size) {
    const unsigned char* at = reinterpret_cast<const unsigned char*>(text);
    size_t used = 0;
    while (*at && used + 1 < size) {
        const unsigned letter = drawn_letter(next_letter(at));
        if (letter) wide[used++] = static_cast<unsigned short>(letter);
    }
    wide[used] = 0;
}

// what stands for a letter that a string of bytes does not have
inline const char* plain_letter(unsigned letter) {
    switch (letter) {
    case 0x102: return "A";
    case 0x103: return "a";
    case 0x15e: return "S";
    case 0x15f: return "s";
    case 0x162: return "T";
    case 0x163: return "t";
    case 0x152: return "OE";
    case 0x153: return "oe";
    case 0x2013: return "-";
    case 0x2019: return "'";
    case 0x2026: return "...";
    default: return "?";
    }
}

// a string of bytes has the letters up to U+00FF only: the others are written without their marks
inline void to_bytes(const char* text, char* bytes, size_t size) {
    const unsigned char* at = reinterpret_cast<const unsigned char*>(text);
    size_t used = 0;
    while (*at && used + 1 < size) {
        const unsigned letter = drawn_letter(next_letter(at));
        if (!letter) continue;
        if (letter <= 0xff) {
            bytes[used++] = static_cast<char>(letter);
            continue;
        }
        for (const char* plain = plain_letter(letter); *plain && used + 1 < size; ++plain) bytes[used++] = *plain;
    }
    bytes[used] = 0;
}
}
#endif
