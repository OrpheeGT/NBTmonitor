// SPDX-License-Identifier: GPL-3.0-only
// the digits, pictures and images of the engine, turbo, injection and battery pages
#include "apps/dpf/page/dpf.hpp"
#include "apps/dpf/page/test_readings_host.hpp"
#include <assert.h>
#include <stdlib.h>

static unsigned id(const Models& m, unsigned slot) { return m.ids[slot - backdrop]; }

static void engine() {
    const int figures[][2] = {{dpf::coolant, 88}, {dpf::rpm, 1850}, {dpf::oil_pressure, 32},
                              {dpf::oil_temp, -7}, {dpf::fuel_temp, 100}};
    const Models m(history(figures, 5), engine_page, monitor);
    const unsigned d = monitor_digits;
    assert(id(m, backdrop) == page_backdrops && id(m, split_backdrop) == page_backdrops + 1);
    assert(id(m, picture) == pictures + 1 && id(m, photo) == no_filter && id(m, load) == no_load);
    assert(id(m, soot_cells + 2) == wide_digits + 8 && id(m, soot_cells) == d + 8);
    assert(id(m, soot_cells + 1) == padded(d + 11, button_glyphs));
    assert(id(m, ash_cells + 2) == wide_digits && id(m, ash_cells) == d && id(m, ash_cells + 1) == d + 1);
    assert(id(m, since_km_cells) == d && id(m, since_km_cells + 1) == d + 5);
    assert(id(m, since_km_cells + 3) == padded(d + 1, line_glyphs));
    assert(id(m, filter_cells) == d + 2 && id(m, filter_cells + 1) == points + 3 && id(m, filter_cells + 2) == d + 11);
    assert(id(m, pressure_cells) == d + 10 && id(m, interval_cells) == d + 10);
    assert(id(m, percent) == big_digits + 7 && id(m, percent + 1) == big_digits + 10);
}

static void turbo() {
    const int figures[][2] = {{dpf::boost, 2453}, {dpf::boost_target, 2503}, {dpf::ambient, 1003},
                              {dpf::turbo_speed, 112}};
    Models m(history(figures, 4), turbo_page, monitor);
    assert(id(m, soot_cells + 2) == wide_digits && id(m, soot_cells) == monitor_digits + 5);
    assert(id(m, soot_cells + 1) == padded(points + 1, button_glyphs));
    assert(id(m, ash_cells + 2) == wide_digits + 2 && id(m, ash_cells + 1) == monitor_digits + 1);
    assert(id(m, percent) == big_digits + 5 && id(m, percent + 1) == big_digits + 4);
    assert(id(m, percent + 2) == big_points + 1);
    // without the ambient pressure the standard one is taken; below it the boost shows zero
    const int vacuum[][2] = {{dpf::boost, 990}};
    m = Models(history(vacuum, 1), turbo_page, monitor);
    assert(id(m, percent) == big_digits && id(m, percent + 1) == big_digits);
    assert(id(m, percent + 2) == big_points);
}

static void injection() {
    const int figures[][2] = {{dpf::inj_quantity, 184}, {dpf::fuel_flow, 2000}, {dpf::corr_1, 35},
                              {dpf::corr_2, -80}, {dpf::corr_3, 401}};
    const Models m(history(figures, 5), injection_page, monitor);
    const unsigned d = monitor_digits;
    assert(id(m, soot_cells + 2) == d + 16 && id(m, soot_cells) == d + 8);
    assert(id(m, soot_cells + 1) == padded(d + 1, button_glyphs));
    assert(id(m, ash_cells + 2) == d + 21 && id(m, ash_cells) == d + 9 && id(m, ash_cells + 1) == d + 9);
    // four cylinders use the four boxes in the middle of the six
    assert(id(m, corr_cells) == corr_blank && id(m, corr_cells + 5) == corr_blank);
    assert(id(m, corr_cells + 1) == corr_values + 87 && id(m, corr_cells + 2) == corr_values + 64);
    assert(id(m, corr_cells + 3) == corr_above && id(m, corr_cells + 4) == corr_dash);
    assert(id(m, picture) == pictures + 3);
    assert(correction(-400) == corr_values && correction(400) == corr_values + corr_count - 1);
    assert(correction(-401) == corr_below && id(m, percent) == big_digits + 11);
}

static void six() {
    const int figures[][2] = {{dpf::corr_1, 35}, {dpf::corr_5, -80}, {dpf::corr_6, -401}};
    Scene scene;
    scene.cylinders = 6;
    const Models m(history(figures, 3), injection_page, monitor, 0, scene);
    assert(id(m, picture) == pictures + 3);
    assert(id(m, corr_cells) == corr_values + 87 && id(m, corr_cells + 4) == corr_values + 64);
    assert(id(m, corr_cells + 1) == corr_dash && id(m, corr_cells + 5) == corr_below);
    // the other pages stay as they are with six
    assert(id(Models(Values(), engine_page, monitor, 0, scene), corr_cells) == corr_blank);
    assert(id(Models(Values(), engine_page, monitor, 0, scene), picture) == pictures + 1);
}

// an N57: the gearbox's oil temperature and the engine load are whole numbers in the pressures' cards. any other
// six cylinders keeps its pressures, with their decimal point, and has the temperature on the gearbox page
static void n57Engine() {
    const int figures[][2] = {{dpf::oil_pressure, 79}, {dpf::oil_target, 24}, {dpf::gear_temp, 83}};
    const unsigned d = monitor_digits, big = big_digits;
    Scene scene;
    scene.cylinders = 6;
    Models m(history(figures, 3), engine_page, monitor, 0, scene);
    assert(id(m, filter_cells) == d + 9 && id(m, filter_cells + 1) == points + 7);
    m = Models(history(figures, 3), gearbox_page, monitor, 0, scene);
    assert(id(m, percent) == big + 3 && id(m, percent + 1) == big + 8 && id(m, percent + 2) == big + 11);
    scene.oil = dpf::oil_none;
    m = Models(history(figures, 3), engine_page, monitor, 0, scene);
    assert(id(m, filter_cells) == d + 3 && id(m, filter_cells + 1) == d + 8 && id(m, filter_cells + 2) == d + 11);
    assert(id(m, pressure_cells) == d + 4 && id(m, pressure_cells + 1) == d + 2);
    m = Models(history(figures, 3), gearbox_page, monitor, 0, scene);
    assert(id(m, percent) == big + 11 && id(m, percent + 1) == big + 11);
}

// an N47: its switch in the oil pressure's card, in words and only while the engine runs, the load beside it
static void n47Engine() {
    Scene scene;
    scene.oil = dpf::oil_switch;
    const unsigned d = monitor_digits;
    const int good[][2] = {{dpf::oil_pressure, 0}, {dpf::oil_target, 24}, {dpf::rpm, 800}, {dpf::gear_temp, 83}};
    Models m(history(good, 4), engine_page, monitor, 0, scene);
    assert(id(m, filter_cells) == oil_words + 1 && id(m, filter_cells + 1) == oil_words);
    assert(id(m, filter_cells + 2) == d + 11 && id(m, pressure_cells) == d + 4 && id(m, pressure_cells + 1) == d + 2);
    const int low[][2] = {{dpf::oil_pressure, 1}, {dpf::rpm, 800}};
    m = Models(history(low, 2), engine_page, monitor, 0, scene);
    assert(id(m, filter_cells) == oil_words + 4 && id(m, filter_cells + 1) == oil_words + 3);
    assert(id(m, filter_cells + 2) == oil_words + 2);
    const int still[][2] = {{dpf::oil_pressure, 1}, {dpf::rpm, 0}};
    m = Models(history(still, 2), engine_page, monitor, 0, scene);
    assert(id(m, filter_cells) == d + 10 && id(m, filter_cells + 1) == d + 11);
    m = Models(history(good, 4), gearbox_page, monitor, 0, scene);
    assert(id(m, percent) == big_digits + 3 && id(m, percent + 1) == big_digits + 8);
}

static void battery() {
    const int figures[][2] = {{dpf::current, 6}, {dpf::battery_temp, -20}, {dpf::outside_temp, -3},
                              {dpf::battery_soc, 82}, {dpf::voltage, 144}};
    Models m(history(figures, 5), battery_page, monitor);
    const unsigned d = monitor_digits;
    assert(id(m, since_km_cells) == d + 6 && id(m, since_km_cells + 1) == plus_sign);
    assert(id(m, ash_cells + 2) == wide_digits && id(m, ash_cells) == d + 2 && id(m, ash_cells + 1) == d + 10);
    assert(id(m, interval_cells) == d + 3 && id(m, interval_cells + 1) == d + 10);
    assert(id(m, soot_cells + 2) == d + 16 && id(m, moving) == charges + 8 && id(m, picture) == pictures + 4);
    const int loose[][2] = {{dpf::current, -150}};
    m = Models(history(loose, 1), battery_page, monitor);
    assert(id(m, since_km_cells + 3) == padded(d + 10, line_glyphs) && id(m, since_km_cells + 2) == d + 1);
    assert(id(m, moving) == charges && id(m, percent) == big_digits + 10);
}

int main() {
    engine();
    turbo();
    injection();
    six();
    n57Engine();
    n47Engine();
    battery();
    puts("DPF page cards passed");
}
