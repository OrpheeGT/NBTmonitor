// SPDX-License-Identifier: GPL-3.0-only
// what a page shows besides the reader's numbers: the car of the welcome page and the state of a regeneration
#ifndef APPS_DPF_PAGE_SCENE_HPP
#define APPS_DPF_PAGE_SCENE_HPP
#include "apps/dpf/page/motion.hpp"

namespace dpf_page {
// what opens on the car, in the order of the door bits, then the bonnet and the boot
enum Part { front_left_door, front_right_door, rear_left_door, rear_right_door, bonnet_lid, boot_lid, car_openings };
enum { swing_steps = 3 };  // of a swing, from shut to wide open

struct Scene {
    unsigned doors;  // open doors: bit 0 front left, 1 front right, 2 rear left, 3 rear right
    bool lights, hood, boot;  // hood and boot: the bonnet and the trunk are open
    bool cabin;               // the body unit says the interior light is on
    unsigned turns;           // indicators lit in this beat: bit 0 left, bit 1 right
    unsigned dialog;
    unsigned cylinders;  // of the engine, as the driver set it
    unsigned oil;        // what tells the oil's pressure: dpf::oil_sensor, oil_none or oil_switch
    unsigned xdrive;     // what the button of the xDrive switch shows, 0 on a car without the switch
    unsigned xline;      // what the line under it says, 0 for nothing
    int swing[car_openings];  // the step each part is seen at while it swings, below 0 as the car says it
    Scene() : doors(0), lights(false), hood(false), boot(false), cabin(false), turns(0), dialog(no_dialog),
              cylinders(4), oil(dpf::oil_sensor), xdrive(0), xline(0) {
        for (unsigned i = 0; i < car_openings; ++i) swing[i] = -1;
    }
    // the step a part is seen at: 0 shut, swing_steps wide open
    unsigned swung(unsigned part) const {
        if (swing[part] >= 0) return swing[part];
        const bool open = part == boot_lid ? boot : part == bonnet_lid ? hood : (doors >> part) & 1;
        return open ? swing_steps : 0;
    }
};

// tenths of a bar: low under 1.8 bar, or 0.4 bar and more under the highest wheel
inline bool low_tyre(const Values& v, unsigned wheel) {
    const unsigned metric = dpf::tyre_fl + wheel;
    if (!v.has(metric)) return false;
    int highest = 0;
    for (unsigned i = dpf::tyre_fl; i <= unsigned(dpf::tyre_rr); ++i)
        if (v.has(i) && v.value(i) > highest) highest = v.value(i);
    return v.value(metric) < 18 || v.value(metric) + 4 <= highest;
}

// the pictures of a wheel: none, under 1.0 bar, low ones from 1.0 to 3.5, others from 1.8 to 4.0, over 4.0
inline unsigned tyre_picture(const Values& v, unsigned wheel) {
    const unsigned metric = dpf::tyre_fl + wheel;
    if (!v.has(metric)) return 0;
    const int tenths = v.value(metric);
    if (tenths < 10) return 1;
    if (tenths <= 35 && low_tyre(v, wheel)) return 2 + tenths - 10;
    return tenths <= 40 ? 28 + tenths - 18 : 51;
}

// a door that faces the driver: closed, closed under the cabin's light, or a step of its swing
inline unsigned near_door(unsigned first, unsigned step, bool cabin) {
    return first + (step ? step + 1 : unsigned(cabin));
}

// the indicators of the sides lit in this beat, nothing of the big digits' blank while they are dark
inline unsigned indicator_picture(unsigned turns, unsigned driver_door) {
    if (!turns) return big_digits + 11;
    if (driver_door && (turns & 1)) return car_indicators + 3 + (turns == 3);
    return car_indicators + turns - 1;
}

// the welcome page: the car's parts over its backdrop, each on a model of its own, and a pressure at each corner.
// the cabin's light is on when the unit says so or a door is open
inline void welcome_images(unsigned* ids, const Values& v, const Scene& scene) {
    const unsigned front = scene.swung(front_left_door), rear = scene.swung(rear_left_door);
    const unsigned far_front = scene.swung(front_right_door), far_rear = scene.swung(rear_right_door);
    const unsigned boot = scene.swung(boot_lid);
    const bool cabin = scene.cabin || front || rear || far_front || far_rear;
    ids[photo - backdrop] = cabin ? unsigned(car_cabin) : unsigned(no_filter);
    ids[load - backdrop] = near_door(car_rear_left, rear, cabin);
    ids[percent - backdrop] = car_bonnet + scene.swung(bonnet_lid);
    ids[percent + 1 - backdrop] = near_door(car_front_left, front, cabin);
    ids[percent + 2 - backdrop] = indicator_picture(scene.turns, front);

    ids[corr_cells + near_front_box - backdrop] = tyre_pictures + tyre_picture(v, 0);
    ids[corr_cells + far_front_box - backdrop] = tyre_pictures + tyre_block + tyre_picture(v, 1);
    ids[moving - backdrop] = tyre_pictures + 2 * tyre_block + tyre_picture(v, 2);
    ids[picture - backdrop] = tyre_pictures + 3 * tyre_block + tyre_picture(v, 3);

    ids[corr_cells + far_doors_box - backdrop] = far_front || far_rear
        ? car_far_doors + (swing_steps + 1) * far_front + far_rear - 1 : unsigned(corr_blank);
    const unsigned lid = boot == swing_steps && scene.lights ? unsigned(swing_steps) : boot - 1;
    ids[corr_cells + boot_box - backdrop] = boot ? car_boot + lid : unsigned(corr_blank);
    if (scene.xdrive) ids[button_cell - backdrop] = xdrive_pill + scene.xdrive - 1;
    // the driven axles are lit once the switch has said which they are: the rear one, with xDrive both
    if (scene.xdrive == pill_on || scene.xdrive == pill_off)
        ids[corr_cells + rear_drive_box - backdrop] = car_drive_rear;
    if (scene.xdrive == pill_on) ids[corr_cells + front_drive_box - backdrop] = car_drive_front;
    if (scene.xline) ids[line_cell - backdrop] = xdrive_lines + scene.xline - 1;
    ids[0] = welcome_backdrop + (scene.lights ? 1 : 0);
    ids[split_backdrop - backdrop] = welcome_split;
}

// the pill under the soot load, nothing without a word from the control unit
inline unsigned regen_pill(const Values& v) {
    if (v.has(dpf::regen_locked) && v.value(dpf::regen_locked)) return regen_pills + 2;
    if (regenerating(v)) return regen_pills + 1;
    return v.has(dpf::regen_status) || v.has(dpf::regen_wanted) ? unsigned(regen_pills) : unsigned(pictures);
}
}
#endif
