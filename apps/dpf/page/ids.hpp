// SPDX-License-Identifier: GPL-3.0-only
// the image models of the pages and the first installed image of each kind
#ifndef APPS_DPF_PAGE_IDS_HPP
#define APPS_DPF_PAGE_IDS_HPP

namespace dpf_page {
// a model of digits takes its cells from the ones up; a decimal model has one more cell for the tenths.
// iDrive draws 60 components of a page and no more: these 35 images and the 25 texts below
enum Slot {
    backdrop = 32, split_backdrop = 33, photo = 34, load = 35, percent = 36,
    soot_cells = 39, ash_cells = 42, since_km_cells = 45, filter_cells = 49, pressure_cells = 52,
    interval_cells = 55, picture = 59, moving = 60, corr_cells = 61, last_slot = 66,
    // the components of two cells are larger: they hold the welcome page's xDrive button and the line under it
    button_cell = soot_cells + 1, line_cell = since_km_cells + 3,
    faults_button = 92  // the icon of the fault codes' button, not drawn on the page
};
// the text models: the fault table's rows and count, the gearbox's ten figures, the Statistics tab's six rows
enum { fault_rows = 4, stat_rows = 6 };
enum Text { entry_texts = 200, state_texts = 204, count_text = 208, clutch_texts = 209, stat_texts = 219,
            text_end = 225 };
// a picture and a box for each cylinder, six of them; four cylinders use the four in the middle
enum { corr_boxes = 6 };
enum Dialog { no_dialog, confirm_clear, clearing_codes, clear_refused, codes_cleared };
// what the xDrive button shows, nothing on a car without the switch
enum XPill { pill_none, pill_unknown, pill_on, pill_off, pill_busy };
// glyph sets hold the digits 0 to 9, a dash, a blank, ".0" to ".9" and a blank tenth; "points" sets hold "0." to "9."
enum Image {
    monitor_backdrop = 55000, statistics_backdrop = 55001, split_monitor_backdrop = 55002,
    split_statistics_backdrop = 55003,
    welcome_backdrop = 55004,  // lamps off, then on
    welcome_split = 55006, faults_backdrop = 55007, faults_split = 55008,
    xdrive_pill = 55050,      // the xDrive button, one picture for each state, on button_cell
    button_glyphs = 55060,    // what button_cell shows of 12 digits, 10 points and the plus, padded to its size
    line_glyphs = 55160,      // the same for line_cell
    xdrive_lines = 55200,     // what the line under the xDrive button says, one picture for each, on line_cell
    filter_image = 55010, no_filter = 55011, soot_load = 55020,
    no_load = 55040, big_digits = 55100, monitor_digits = 55130,
    toolbar_icon = 55300,
    page_icons = 55301,      // one for each page from the engine to the battery
    welcome_icon = 55305, faults_icon = 55306, gearbox_icon = 55307, clear_icon = 55308,
    page_backdrops = 55400,  // full and split screen of each page after the filter
    pictures = 55410,        // nothing, then the picture of each page after the filter
    charges = 55420,         // on the moving layer: nothing, then the battery's window filled in ten levels
    dpf_soot = 55440, dpf_burn = 55444, engine_spin = 55448, turbo_spin = 55451,
    points = 55500, plus_sign = 55510, wide_digits = 55511, big_points = 55530,
    oil_words = 55540,  // an N47's oil pressure switch in the digit cells: the letters of OK, then of the word for low
    corr_dash = 55600, corr_blank = 55601, corr_below = 55602, corr_above = 55603,
    corr_values = 55610,     // -4.00 to 4.00 milligrams in steps of 0.05
    regen_pills = 55820,     // not running, running, blocked
    dialogs = 55830,         // ask to clear, clearing, refused, cleared
    // the parts of the car of the welcome page, layers of light over its backdrop
    car_cabin = 55900,       // the light of the cabin
    car_front_left = 55910,  // closed, closed under the cabin's light, then the steps of its swing
    car_rear_left = 55920,   // as the front left
    car_bonnet = 55930,      // closed, then the steps of its swing
    car_far_doors = 55940,   // both on one picture: (swing_steps + 1) steps of the front right times the rear right's
    car_boot = 55960,        // the steps of its swing, then wide open with its lamp lit
    car_indicators = 55970,  // left, right, both, then left and both with the driver's door open
    car_drive_front = 55980,  // the front axle lit, which the xDrive switch adds to the drawing while it is on
    car_drive_rear = 55981,   // the rear one, lit while the switch says which wheels are driven
    tyre_pictures = 56000    // a block of tyre_block pressures for each wheel
};
enum { load_steps = 10, soot_full_tenths = 450 };
enum { tyre_block = 100 };
// the box of the cylinders that shows each of these on the welcome page; the front axle's lies under the car's parts
enum { near_front_box = 0, far_front_box = 1, front_drive_box = 2, far_doors_box = 3, rear_drive_box = 4,
       boot_box = 5 };
enum { charge_steps = 10, corr_limit = 400, corr_step = 5, corr_count = 2 * corr_limit / corr_step + 1 };
enum { standard_hpa = 1013 };  // the ambient pressure assumed while the control unit does not give it
enum { soot_frames = 4, burn_frames = 4, spin_phases = 4 };
// speeds from which a part turns a phase every beat, and the filter temperature that goes with a regeneration
enum { fast_rpm = 1500, fast_krpm = 60, hot_filter_c = 500 };
}
#endif
