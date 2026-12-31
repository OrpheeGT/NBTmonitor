// SPDX-License-Identifier: GPL-3.0-only
// prints the image of every model and every text for the design figures, for the previews and the panel test
#include "apps/dpf/page/models.hpp"
#include "apps/dpf/page/texts.hpp"
#include "apps/dpf/page/xdrive.hpp"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using namespace dpf_page;

// the figures of a car for the design pictures
static void record(Values& values, const char* scene, const char* soot, const char* regen) {
    int figures[dpf::metric_count] = {
        284, 7, 143, 245, 6, 521, 8, 0, 90, 154, 141, 284, 0, 0, 231, 0,
        180000, 60000,                                      // the filter's km left and done
        1850, 88, 41, 32, 31, 42, 92,                       // engine
        2453, 2503, 112, 318, 24, 38, 1003,                 // turbo
        184, 942, 950, 65, 35, -80, 12, 33, -15, 22,        // injection
        144, 143, 6, 18, 32, -3, 82,                        // battery
        24, 24, 26, 24,                                     // tyres
        30, 75, 83, 0, 4,                                   // clutch A, gearbox oil, cabin light, fault codes
        168, 40, -17, 114, 83, 44, 36, 21,                  // clutches B to E: fill pressures, rapid fill times
        42};                                                // fuel flow
    if (soot) figures[dpf::soot] = atoi(soot);
    if (regen) figures[dpf::regen_status] = atoi(regen);
    if (!strcmp(scene, "low")) figures[dpf::tyre_rl] = 19;
    if (strstr(scene, "engine-n")) figures[dpf::oil_target] = 24;  // the engine load
    if (!strncmp(scene, "engine-n47", 10)) figures[dpf::oil_pressure] = strstr(scene, "-low") != 0;  // the switch
    if (!strcmp(scene, "locked")) figures[dpf::regen_locked] = 1;
    dpf::Sample samples[dpf::metric_count];
    for (unsigned i = 0; i < dpf::metric_count; ++i) {
        samples[i].stamp_ms = 2000;
        samples[i].value = figures[i];
    }
    char line[dpf::record_bytes];
    const int size = dpf::format_record(line, sizeof line, samples);
    const char* path = "dpf-dump-record";
    FILE* file = fopen(path, "w");
    assert(size > 0 && file && fwrite(line, 1, size, file) == size_t(size) && !fclose(file));
    values.read(1000, path);
    values.read(2100, path);
    remove(path);
}

// the xDrive switch as the scene's name says: on, off, asking before a switch, at work or refused
static void switched(XDrive& xdrive, const char* scene) {
    const bool rear = !strcmp(scene, "xdrive-off");
    const dpf::XState state = {900, rear ? unsigned(dpf::xdrive_rear) : unsigned(dpf::xdrive_four),
                               !strcmp(scene, "xdrive-refused") ? unsigned(dpf::note_stop) : unsigned(dpf::note_none)};
    char line[dpf::xline_bytes];
    dpf::format_state(line, sizeof line, state);
    FILE* file = fopen("dpf-dump-xdrive", "w");
    assert(file && fputs(line, file) >= 0 && !fclose(file));
    xdrive.step(1000, true);
    if (!strcmp(scene, "xdrive-ask") || !strcmp(scene, "xdrive-busy")) xdrive.press();
    xdrive.step(2000, true);
    if (!strcmp(scene, "xdrive-busy")) xdrive.press();
    xdrive.step(2000 + guard_ms, true);
    remove("dpf-dump-xdrive");
    remove("dpf-dump-ask");
}

static unsigned page_of(const char* scene) {
    static const char* const names[] = {"monitor", "statistics", "running", "locked", "engine", "turbo",
                                        "injection", "injection-six", "battery", "faults", "clear", "clearing",
                                        "refused", "cleared", "gearbox", "engine-n57", "gearbox-n57", "engine-n47",
                                        "engine-n47-low"};
    static const unsigned pages[] = {filter_page, filter_page, filter_page, filter_page, engine_page,
                                     turbo_page, injection_page, injection_page, battery_page, faults_page,
                                     faults_page, faults_page, faults_page, faults_page, gearbox_page,
                                     engine_page, gearbox_page, engine_page, engine_page};
    for (unsigned i = 0; i < sizeof pages / sizeof *pages; ++i)
        if (!strcmp(scene, names[i])) return pages[i];
    return welcome_page;
}

static dpf::Faults example() {
    static const uint32_t codes[] = {0x24570009, 0x245B0008, 0x245E0008, 0x24650008};
    dpf::Faults faults;
    faults.stamp_ms = 2000;
    faults.count = 4;
    for (unsigned i = 0; i < 4; ++i) faults.code[i] = codes[i];
    return faults;
}

// usage: dump SCENE [soot in tenths of a gram [beat [regen]]], the scene being one of the names in page_of,
// or blank, welcome, lights, doors, dome, hood, boot, open, low or xdrive-*. DPF_TEXTS picks the texts' language
int main(int argc, char** argv) {
    assert(argc >= 2);
    const char* scene = argv[1];
    Values values;
    const char* regen = !strcmp(scene, "running") ? "1" : argc > 4 ? argv[4] : 0;
    if (strcmp(scene, "blank")) record(values, scene, argc > 2 ? argv[2] : 0, regen);
    Scene shown;
    shown.doors = !strcmp(scene, "doors") ? 5 : !strcmp(scene, "open") ? 15 : 0;
    shown.hood = !strcmp(scene, "hood") || !strcmp(scene, "open");
    shown.boot = !strcmp(scene, "boot") || !strcmp(scene, "open");
    shown.lights = !strcmp(scene, "lights") || !strcmp(scene, "open");
    shown.turns = !strcmp(scene, "hazard") ? 3 : 0;
    shown.cabin = !strcmp(scene, "dome");
    shown.oil = strstr(scene, "-n57") ? dpf::oil_none : strstr(scene, "-n47") ? dpf::oil_switch : dpf::oil_sensor;
    shown.cylinders = strstr(scene, "-six") || shown.oil == dpf::oil_none ? 6 : 4;
    shown.dialog = !strcmp(scene, "clear") ? confirm_clear : !strcmp(scene, "clearing") ? clearing_codes :
                   !strcmp(scene, "refused") ? clear_refused :
                   !strcmp(scene, "cleared") ? codes_cleared : no_dialog;
    XDrive xdrive(!strncmp(scene, "xdrive", 6), "dpf-dump-ask", "dpf-dump-xdrive");
    if (!strncmp(scene, "xdrive", 6)) switched(xdrive, scene);
    shown.xdrive = xdrive.pill();
    shown.xline = xdrive.line();
    const unsigned page = page_of(scene), beat = argc > 3 ? atoi(argv[3]) : 0;
    const Models models(values, page, !strcmp(scene, "statistics") ? statistics : monitor, beat, shown);
    for (unsigned model = backdrop; model <= last_slot; ++model) printf("%u %u\n", model, models.ids[model - backdrop]);
    Texts texts;
    const char* code = getenv("DPF_TEXTS");
    for (unsigned i = 0; code && i < language_count; ++i)
        if (!strcmp(code, language_code(i))) texts.speak(i);
    const unsigned tab = !strcmp(scene, "statistics") ? statistics : monitor;
    if (strcmp(scene, "blank")) texts.compose(page, shown, example(), 0, values, tab);
    for (unsigned i = 0; i < Texts::count; ++i) printf("text %u %s\n", Texts::model(i), texts.at(i));
    return 0;
}
