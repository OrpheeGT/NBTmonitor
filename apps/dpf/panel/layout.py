# SPDX-License-Identifier: GPL-3.0-only
# the image database of the app's pages and the Classic positions of their models
import io
from pathlib import Path

from PIL import Image

from sport_panel import Panel as SportPanel
from scene import GLYPHS, monitor, statistics
from shapes import fewer_shades
from png_pack import smaller
import car_art
import honeycomb
import icons
import indexed
import injector_art as injectors
import labels
import motion_art as motion
import notice_art as notices
import pages_art as art
import parts
import spin_art
import tyre_art
import welcome_art
import words
import xdrive_art

BASES = {"big": 55100, "monitor": 55130}
FACTORY_FLAG = 56892
# two of the monitor page's cells are larger, for the welcome page's xDrive button and the line under it. by model:
# the first of its glyphs padded to its size, its place as a cell, and its component
LARGE_CELLS = {40: (55060, xdrive_art.BUTTON_CELL_AT, xdrive_art.BUTTON_SLOT),
               48: (55160, xdrive_art.LINE_CELL_AT, xdrive_art.LINE_SLOT)}
# right of the filter's middle, so that two digits and the percent sign are centred under it
PERCENT_AT = tuple(at + offset for at, offset in zip(honeycomb.AT, honeycomb.PERCENT_AT))
# the big digits sit low in their three models, whose shared size reaches the parts of the car they also show
BIG_SIZE, BIG_AT = (584, 246), (23, 172)
BIG_END, BIG_LINE = 92, 60  # the large cells end here, beside the unit, on the baseline of 60 high ones
FIGURE_AT = (BIG_AT[0], BIG_AT[1] + BIG_LINE - GLYPHS["big"][1])
SOOT_PERCENT = (36, "big", 3, False, PERCENT_AT[0] - BIG_AT[0], PERCENT_AT[1] - BIG_AT[1])
# a model has one size, so that each picture of it is padded to the slot that holds all of them
HONEYCOMB_SLOT = (*honeycomb.AT, 730, 290)  # the filter's photo and soot load; the cabin's light and a rear door
PICTURE_SLOT = (*art.SLOT, 746, 298)        # pages' pictures, pills and notices; a rear wheel's pressure
MOVING_SLOT = (*art.MOVING_AT, 674, 356)    # what moves on a page; the other rear wheel's pressure
# the boxes of the cylinders reach the pressures of the front wheels and, on the welcome page, the far doors and the
# boot: their pictures have one size, with the box of the cylinder at CORRECTION_AT in it
CORRECTION_SIZE, CORRECTION_AT, CORRECTION_TOP = (360, 283), (42, 249), 253
NEAR_FRONT, FAR_FRONT, FAR_DOORS, BOOT = 0, 1, 3, 5  # the boxes the welcome page uses
DRIVE_BOXES = {"drive-rear": 4, "drive-front": 2}  # and these, for the lit axles under the car's parts

def fitted(image, slot, at=None):
    x, y = at or slot[:2]
    canvas = Image.new("RGBA", slot[2:])
    canvas.alpha_composite(image, (x - slot[0], y - slot[1]))
    return canvas


# the slot of one of the three models of the big digits, the last digit's first
def big_slot(model):
    width = GLYPHS["big"][0]
    return (SOOT_PERCENT[4] + BIG_END - (model + 1)*width, SOOT_PERCENT[5] - BIG_LINE + 4, *BIG_SIZE)


def correction_slot(box):
    x = injectors.BOXES[box] - parts.CORRECTION[0]//2 - CORRECTION_AT[0]
    return (x, CORRECTION_TOP - CORRECTION_AT[1], *CORRECTION_SIZE)


# the slot of the model that shows each part of the car, and of each wheel's pressure: front left, front right,
# rear left and rear right
CAR_SLOTS = {"cabin": HONEYCOMB_SLOT, "rear-left": HONEYCOMB_SLOT, "bonnet": big_slot(0), "front-left": big_slot(1),
             "turn": big_slot(2), "far": correction_slot(FAR_DOORS), "boot": correction_slot(BOOT)}
PILL_SLOTS = (correction_slot(NEAR_FRONT), correction_slot(FAR_FRONT), MOVING_SLOT, PICTURE_SLOT)


def cropped(image, slot):
    x, y, w, h = slot
    return image.crop((x, y, x + w, y + h))


def png(image):
    stream = io.BytesIO()
    image.save(stream, "PNG", optimize=True)
    return stream.getvalue()


# the pictures of the lit axles: the chosen car's, or blank ones for a car without them
def drivetrain(drawn=True):
    for name, index in car_art.DRIVE.items():
        slot = correction_slot(DRIVE_BOXES[name])
        image = Image.new("RGBA", slot[2:])
        if drawn:
            layer = car_art.layer(name)
            x, y, w, h = layer.getbbox()
            assert slot[0] <= x and slot[1] <= y and w <= slot[0] + slot[2] and h <= slot[1] + slot[3], name
            image = cropped(layer, slot)
        yield index, smaller(png(indexed.quantized(image, indexed.LAYER_COLORS)))


class Panel(SportPanel):
    # factory_flag keeps the head unit's own checkered flag on the toolbar button; the images are drawn in one
    # language, for an engine of four or six cylinders, with its oil pressure's sensor, switch or none, and for one car
    def __init__(self, factory_flag=False, cylinders=4, language="en", car=car_art.CARS[0], oil=art.OIL_SENSOR):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")
        self.factory_flag = factory_flag
        self.cylinders = cylinders
        self.language = language
        self.car = car
        self.oil = oil
        model = self.tree.find(".//imageIdModel[@id='30']")
        if factory_flag:
            model.set("imageId", str(FACTORY_FLAG))
            model.set("preinst", "true")

    def group(self, model, kind, count, fraction, left, baseline):
        width, size = GLYPHS[kind]
        base = BASES[kind]
        for i in range(count):
            at = left + (count-1-i)*width, baseline-size+4
            if model+i in LARGE_CELLS:  # its blank is padded to its size
                glyphs, cell_at, slot = LARGE_CELLS[model+i]
                assert at == cell_at
                self.place(model+i, glyphs + 11, *slot[:2])
            else:
                self.place(model+i, base + 11, *at)
        if fraction:
            self.place(model+count, base+22, left + count*width, baseline-size+4)

    def pad(self, base, images, slot, at=None):
        self.add(base, [fitted(image, slot, at) for image in images])

    # the slot's part of pictures drawn on a whole page
    def cut(self, base, images, slot):
        self.add(base, [cropped(image, slot) for image in images])

    def install(self):
        words.use(self.language)
        car_art.use(self.car)
        tabs = [tab(split)[0] for split in (False, True) for tab in (monitor, statistics)]
        self.add(55000, [fewer_shades(image, 24, 12) for image in tabs])
        self.pad(55010, [honeycomb.photo(), honeycomb.blank()], HONEYCOMB_SLOT)
        self.pad(55020, honeycomb.overlays(), HONEYCOMB_SLOT)
        self.pad(55040, [honeycomb.blank()], HONEYCOMB_SLOT)
        self.pad(55100, parts.digits(*GLYPHS["big"], stroke=2), (0, 0, *BIG_SIZE), FIGURE_AT)
        self.add(55130, parts.digits(*GLYPHS["monitor"]))
        glyphs = [*list(parts.digits(*GLYPHS["monitor"]))[:12], *parts.points(*GLYPHS["monitor"]),
                  parts.plus(*GLYPHS["monitor"])]
        for first, cell_at, slot in LARGE_CELLS.values():
            self.pad(first, glyphs, slot, cell_at)
        if not self.factory_flag:
            self.add(55300, [icons.toolbar()])
        self.install_pages()
        self.install_extras()

    # what the engine, turbo, injection, battery and gearbox pages add
    def install_pages(self):
        self.add(55301, [icons.toolbar_engine(), icons.toolbar_turbo(), icons.toolbar_injector(),
                         icons.toolbar_battery()])
        self.add(55400, [art.backdrop(page, split, self.oil) for page in art.PAGES for split in (False, True)])
        pictures = [art.picture(page, cylinders=self.cylinders, oil=self.oil) for page in art.PAGES]
        self.pad(55410, [art.blank_picture(), *pictures], PICTURE_SLOT)
        self.pad(55420, art.charges(), MOVING_SLOT, art.MOVING_AT)
        self.pad(55440, motion.soot(), MOVING_SLOT, art.MOVING_AT)
        self.pad(55444, motion.burn(), MOVING_SLOT, art.MOVING_AT)
        self.pad(55448, spin_art.spin("engine"), MOVING_SLOT, art.MOVING_AT)
        self.pad(55451, spin_art.spin("turbo"), MOVING_SLOT, art.MOVING_AT)
        self.add(55500, parts.points(*GLYPHS["monitor"]))
        self.add(55510, [parts.plus(*GLYPHS["monitor"])])
        self.add(55511, parts.wide_digits(*GLYPHS["monitor"]))
        self.add(55540, parts.switch_words(*GLYPHS["monitor"]))
        self.pad(55530, parts.points(*GLYPHS["big"], stroke=2), (0, 0, *BIG_SIZE), FIGURE_AT)
        self.pad(55600, parts.correction_marks(), (0, 0, *CORRECTION_SIZE), CORRECTION_AT)
        self.pad(55610, parts.corrections(), (0, 0, *CORRECTION_SIZE), CORRECTION_AT)

    # the welcome page, the fault codes, the last buttons, the state of a regeneration and the notices
    def install_extras(self):
        self.add(55004, [welcome_art.backdrop(False), welcome_art.backdrop(True), welcome_art.split_backdrop(),
                         notices.faults_backdrop(False), notices.faults_backdrop(True)])
        self.add(55305, [icons.toolbar_welcome(), icons.toolbar_faults(), icons.toolbar_gearbox(),
                         icons.toolbar_clear()])
        self.install_car()
        self.install_pills()
        self.pad(55820, [notices.regeneration_pill(state) for state in ("off", "on", "blocked")], PICTURE_SLOT)
        self.add(55830, [indexed.quantized(fitted(image, PICTURE_SLOT), indexed.NOTICE_COLORS)
                         for image in notices.notices()])

    # the parts of the car, each on its model
    def install_car(self):
        for part, (first, names) in car_art.PARTS.items():
            pictures = []
            for name in names:
                image, (x, y, w, h) = car_art.layer(name), CAR_SLOTS[part]
                box = image.getbbox()  # none for the rear doors of a car with two doors
                assert not box or x <= box[0] and y <= box[1] and box[2] <= x + w and box[3] <= y + h, (name, box)
                pictures.append(indexed.quantized(cropped(image, CAR_SLOTS[part]), indexed.LAYER_COLORS))
            self.add(first, pictures)

    # the images that differ from car to car: the two backdrops, which have words, and unless left out the parts.
    # without the filter the words leave its page out; split also draws the split screen's backdrop, without a car
    def car_images(self, parts=True, fitted=True, split=False):
        words.use(self.language)
        car_art.use(self.car)
        drawn = [welcome_art.backdrop(False, fitted), welcome_art.backdrop(True, fitted)]
        self.add(55004, drawn + ([welcome_art.split_backdrop(fitted)] if split else []))
        if parts:
            self.install_car()
        for index, image in self.images.items():
            yield index, self.packed(index, png(image))

    # what differs for an engine without the oil pressure's sensor: the engine page's two backdrops, and with no
    # switch either the gearbox's picture, without its oil temperature
    def sensor_images(self):
        words.use(self.language)
        self.add(55400, [art.backdrop("engine", split, self.oil) for split in (False, True)])
        if self.oil == art.OIL_NONE:
            self.pad(55415, [art.picture("gearbox", oil=self.oil)], PICTURE_SLOT)
        for index, image in self.images.items():
            yield index, self.packed(index, png(image))

    # the pressure at each corner
    def install_pills(self):
        pills = tyre_art.pills()
        for wheel, (slot, at) in enumerate(zip(PILL_SLOTS, tyre_art.PILLS)):
            self.add(56000 + 100*wheel, [indexed.pressure(fitted(pill, slot, at)) for pill in pills])

    def generate(self, target):
        self.install()
        # the description installs the welcome page without any value: the shut car and a dash at each corner
        self.place(32, 55004, 0, 0)
        # placed before the car's parts, so that an open door lies over the front axle
        for box in DRIVE_BOXES.values():
            self.place(61 + box, 55601, *correction_slot(box)[:2])
        self.place(34, 55011, *HONEYCOMB_SLOT[:2])
        self.place(35, car_art.PARTS["rear-left"][0], *HONEYCOMB_SLOT[:2])
        # the other pages' picture, and what moves on every page, lie under the centre value
        self.place(59, 56300, *PICTURE_SLOT[:2])
        self.place(60, 56200, *MOVING_SLOT[:2])
        for i, image in enumerate((car_art.PARTS["bonnet"][0], car_art.PARTS["front-left"][0], 55111)):
            self.place(SOOT_PERCENT[0] + i, image, *big_slot(i)[:2])
        for group in monitor(False)[1]:
            self.group(*group)
        for box in (box for box in range(len(injectors.BOXES)) if box not in DRIVE_BOXES.values()):
            image = {NEAR_FRONT: 56000, FAR_FRONT: 56100}.get(box, 55601)
            self.place(61 + box, image, *correction_slot(box)[:2])
        self.beside_split_screen()
        labels.add(self.tree)
        return self.save(target)

    def indexed(self, index, large):
        if index == 55005:
            return indexed.lit_car(self.images[55005], self.images[55004])
        if index == 55004:
            return indexed.see_through(self.images[index], indexed.CAR_COLORS)
        colors = indexed.LARGE_COLORS if large else indexed.SMALL_COLORS
        return indexed.quantized(self.images[index], colors)

    def packed(self, index, data):
        if len(data) > 500 and self.images[index].mode != "P":  # a tiny one gains nothing
            data = min(data, png(self.indexed(index, len(data) > 6000)), key=len)
        return smaller(data)

    def save(self, target):
        for index, data in super().save(target):
            yield index, self.packed(index, data)

    # the photo and the percentage have no room there, the two columns of cards get narrower
    def beside_split_screen(self):
        self.split = True
        self.place(33, 55006, 0, 0)
        for (model, _, count, fraction, x, _), (_, _, _, _, narrow, _) in zip(monitor(False)[1], monitor(True)[1]):
            self.move(range(model, model + count + fraction), narrow - x, 0)
