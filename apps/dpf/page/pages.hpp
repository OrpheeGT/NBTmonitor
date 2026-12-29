// SPDX-License-Identifier: GPL-3.0-only
// what the engine, turbo, injection and battery pages put in the cards, the centre and the pictures
#ifndef APPS_DPF_PAGE_PAGES_HPP
#define APPS_DPF_PAGE_PAGES_HPP
#include "apps/dpf/page/cards.hpp"
#include "apps/dpf/page/values.hpp"

namespace dpf_page {
struct Shown {
    unsigned metric, decimals;
};

// the card of a metric on each page, in the order of the cards
// the four pages from the engine to the battery
static const Shown page_cards[4][6] = {
    {{dpf::coolant, 0}, {dpf::fuel_temp, 0}, {dpf::rpm, 0},
     {dpf::oil_pressure, 1}, {dpf::oil_target, 1}, {dpf::oil_level, 0}},
    {{dpf::boost_target, 2}, {dpf::turbo_speed, 0}, {dpf::air_mass, 0},
     {dpf::intake_temp, 0}, {dpf::charge_temp, 0}, {dpf::ambient, 0}},
    {{dpf::inj_quantity, 1}, {dpf::fuel_flow, 1}, {dpf::rail, 0},
     {dpf::fuel_temp, 0}, {dpf::avg_consumption, 1}, {dpf::rail_target, 0}},
    {{dpf::voltage, 1}, {dpf::battery_temp, 0}, {dpf::current, 0},
     {dpf::alternator, 0}, {dpf::voltage_dde, 1}, {dpf::outside_temp, 0}}};

// without an oil pressure sensor the fourth and fifth cards show other things: on an N57 the gearbox's oil temperature,
// on an N47 its switch; then the engine load, which the reader puts in the place of the pressure's target
static const Shown n57_cards[2] = {{dpf::gear_temp, 0}, {dpf::oil_target, 0}};
static const Shown n47_cards[2] = {{dpf::oil_pressure, 0}, {dpf::oil_target, 0}};

// the switch in words: OK, or the word for low. it says nothing of a standing engine, so that shows a dash
inline void switch_value(unsigned* ids, const Cells& cells, const Values& v) {
    const Number none = {0, 0, false};
    digits(ids, cells, none, false);
    if (!v.has(dpf::oil_pressure) || !v.has(dpf::rpm) || v.value(dpf::rpm) < 400) return;
    const bool low = v.value(dpf::oil_pressure) != 0;
    const unsigned count = low ? 3 : 2, first = oil_words + (low ? 2 : 0);
    for (unsigned i = 0; i < count; ++i) ids[i] = first + count - 1 - i;
}

// boost pressures are shown above the ambient one, in hundredths of a bar
inline Number number(const Values& v, const Shown& s) {
    Number n = {v.value(s.metric), s.decimals, s.metric == dpf::current};
    if (s.metric != dpf::boost && s.metric != dpf::boost_target) return n;
    const int above = n.value - (v.has(dpf::ambient) ? v.value(dpf::ambient) : int(standard_hpa));
    n.value = above > 0 ? (above + 5) / 10 : 0;
    return n;
}

// the image of a cylinder's correction in hundredths of a milligram
inline unsigned correction(int hundredths) {
    if (hundredths < -corr_limit) return corr_below;
    if (hundredths > corr_limit) return corr_above;
    return corr_values + (hundredths + corr_limit + corr_step / 2) / corr_step;
}

// under the gearbox's picture its oil temperature. an N57 has it on the engine page
inline void gearbox_values(unsigned* ids, const Values& v, unsigned oil) {
    const Shown temperature = {dpf::gear_temp, 0};
    if (oil != dpf::oil_none)
        digits(ids + percent - backdrop, centre, number(v, temperature), v.has(temperature.metric));
}

// ids is indexed by slot - backdrop
inline void page_values(unsigned* ids, const Values& v, unsigned page, unsigned cylinders = 4,
                        unsigned oil = dpf::oil_sensor) {
    for (unsigned i = 0; i < 6; ++i) {
        const bool other = page == engine_page && oil != dpf::oil_sensor && (i == 3 || i == 4);
        const Shown* without = oil == dpf::oil_switch ? n47_cards : n57_cards;
        const Shown& s = other ? without[i - 3] : page_cards[page - engine_page][i];
        unsigned* cell = ids + cards[i].slot - backdrop;
        if (other && s.metric == dpf::oil_pressure) switch_value(cell, cards[i], v);
        else digits(cell, cards[i], number(v, s), v.has(s.metric));
    }
    static const Shown middle[4] = {
        {dpf::oil_temp, 0}, {dpf::boost, 2}, {dpf::metric_count, 0}, {dpf::battery_soc, 0}};
    const Shown& m = middle[page - engine_page];
    if (m.metric != dpf::metric_count) digits(ids + percent - backdrop, centre, number(v, m), v.has(m.metric));
    if (page == injection_page)
        for (unsigned i = 0; i < cylinders; ++i) {
            const unsigned metric = dpf::corr_1 + i, box = (corr_boxes - cylinders) / 2 + i;
            ids[corr_cells - backdrop + box] = v.has(metric) ? correction(v.value(metric)) : unsigned(corr_dash);
        }
    if (page == battery_page && v.has(dpf::battery_soc)) {
        const int soc = v.value(dpf::battery_soc);
        const int level = soc < 0 ? 0 : soc > 100 ? 100 : soc;
        ids[moving - backdrop] = charges + (level * charge_steps + 50) / 100;
    }
}
}
#endif
