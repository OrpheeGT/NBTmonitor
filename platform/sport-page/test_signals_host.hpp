// SPDX-License-Identifier: GPL-3.0-only
// a reading of the car's speed or engine speed, as the framework hands it to whoever subscribed
#ifndef PLATFORM_SPORT_PAGE_TEST_SIGNALS_HOST_HPP
#define PLATFORM_SPORT_PAGE_TEST_SIGNALS_HOST_HPP
namespace bmw {
static inline void sample(int value, bool speed = false) {
    char text[64];
    unsigned short payload[64] = {};
    snprintf(text, sizeof text, speed ? "{\"speedActual\":%d}" : "{\"RPMSpeed\":%d}", value);
    for (unsigned i = 0; text[i]; ++i) payload[i] = text[i];
    BasicString<unsigned short> str(payload);
    CdsDelegate handler = speed ? road : rpm;
    handler.function(handler.object, str);
}
}
#endif
