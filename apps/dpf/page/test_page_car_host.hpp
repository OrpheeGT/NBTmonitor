// SPDX-License-Identifier: GPL-3.0-only
// the welcome page's car in the page test: parts that swing open and indicators on their own time
#ifndef APPS_DPF_PAGE_TEST_PAGE_CAR_HOST_HPP
#define APPS_DPF_PAGE_TEST_PAGE_CAR_HOST_HPP
#include "apps/dpf/page/test_page_host.hpp"

static void swing() {
    for (unsigned step = 0; step < dpf_page::swing_steps; ++step) bmw::dispatch();
}

static void welcome(Dpf& screen) {
    press(bmw::refresh);
    bmw::dispatch();
    assert(shows(dpf_page::welcome_backdrop, "Welcome"));
    assert(bmw::models[dpf_page::moving] == dpf_page::tyre_pictures + 2*dpf_page::tyre_block);
    assert(!bmw::labels[dpf_page::count_text][0]);
    screen.deliver(dpf_page::Car::doors_feed, "{\"doors\":{\"driver\":1,\"passenger\":0,\"driverRear\":0}}", 0);
    screen.deliver(dpf_page::Car::headlamps, "{\"headlights\":1}", 0);
    // the door is seen swinging, one step each beat, under the cabin's light
    for (unsigned step = 1; step <= dpf_page::swing_steps; ++step) {
        bmw::dispatch();
        assert(bmw::models[dpf_page::percent + 1] == dpf_page::car_front_left + step + 1);
        assert(bmw::models[dpf_page::photo] == dpf_page::car_cabin);
    }
    assert(bmw::models[dpf_page::backdrop] == dpf_page::welcome_backdrop + 1);
    // the bonnet and the trunk come from their own readings
    screen.deliver(dpf_page::Car::doors_feed, "{\"doors\":{\"driver\":0}}", 0);
    screen.deliver(dpf_page::Car::lid, "{\"lid\":1}", 0);
    screen.deliver(dpf_page::Car::trunk, "{\"trunk\":1}", 0);
    swing();
    assert(bmw::models[dpf_page::percent + 1] == dpf_page::car_front_left);
    assert(bmw::models[dpf_page::percent] == dpf_page::car_bonnet + dpf_page::swing_steps);
    assert(bmw::models[dpf_page::corr_cells + dpf_page::boot_box] == dpf_page::car_boot + dpf_page::swing_steps);
    screen.deliver(dpf_page::Car::lid, "{\"lid\":0}", 0);
    screen.deliver(dpf_page::Car::trunk, "{\"trunk\":0}", 0);
    swing();
    assert(bmw::models[dpf_page::percent] == dpf_page::car_bonnet);
    assert(bmw::models[dpf_page::corr_cells + dpf_page::boot_box] == dpf_page::corr_blank);
}

// what the car says of one property, as the vehicle data service hands it over
static void car_says(const char* text, const char* property = "controls.turnSignal") {
    unsigned short payload[64] = {0};
    for (unsigned i = 0; text[i] && i < 63; ++i) payload[i] = (unsigned char)text[i];
    unsigned i = 0;
    while (strcmp(bmw::properties[i].name, property)) ++i;
    assert(property[0] != 'c' || bmw::properties[i].interval_ms == 50);
    const bmw::CdsDelegate& handler = bmw::properties[i].handler;
    assert(handler.function(handler.object, bmw::BasicString<unsigned short>(payload)));
}

// a door opened while another menu is up is drawn open on return, though the car answers no question then
static void away() {
    while (bmw::subscriptions < bmw::expected) bmw::dispatch();
    assert(bmw::models[dpf_page::percent + 1] == dpf_page::car_front_left);
    bmw::setFocus(false);
    car_says("{\"doors\":{\"driver\":1}}", "sensors.doors");
    bmw::setFocus(true);
    bmw::dispatch();
    swing();
    assert(bmw::models[dpf_page::percent + 1] != dpf_page::car_front_left);
    car_says("{\"doors\":{\"driver\":0}}", "sensors.doors");
    swing();
    assert(bmw::models[dpf_page::percent + 1] == dpf_page::car_front_left);
}

// the milliseconds until the indicators' picture is that one
static unsigned until(unsigned picture, uint64_t from) {
    while (bmw::models[dpf_page::percent + 2] != picture) {
        bmw::dispatch();
        assert(page_runtime::now_ms() < from + 2000);
    }
    return unsigned(page_runtime::now_ms() - from);
}

// hazard lights: drawn half a flash after the car says so, on their own time and not the beat's
static void hazards() {
    while (bmw::subscriptions < bmw::expected) bmw::dispatch();
    const unsigned dark = dpf_page::big_digits + 11, lit = dpf_page::car_indicators + 2;
    const uint64_t from = page_runtime::now_ms();
    car_says("{\"turnSignal\":3}");
    const unsigned on = until(lit, from), off = until(dark, from), again = until(lit, from);
    assert(on >= 340 && on < 440 && off >= 690 && off < 790);
    assert(again >= 1040 && again < 1140);
    car_says("{\"turnSignal\":0}");
    const uint64_t stopped = page_runtime::now_ms();
    assert(until(dark, stopped) < 450);
}
#endif
