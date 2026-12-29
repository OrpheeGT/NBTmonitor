# SPDX-License-Identifier: GPL-3.0-only
# checks of the welcome page, the fault codes, the notices and the text components
import io

from PIL import Image

import car_art
import layout
import split_screen

PRESSURES = 52  # the pictures of each wheel's pressure
CAR = [first + i for first, names in car_art.PARTS.values() for i in range(len(names))]
EXTRAS = [*range(55004, 55009), *range(55305, 55309), *range(55820, 55823), *range(55830, 55832), *CAR,
          *(56000 + 100*wheel + i for wheel in range(4) for i in range(PRESSURES))]
FULL, HALF, PICTURE = (1024, 374), (690, 374), layout.PICTURE_SLOT[2:]
# the models of the toolbar buttons and their images: welcome, filter, four pages, gearbox, fault codes
BUTTONS = ((95, 55305), (30, 55300), (97, 55301), (98, 55302), (99, 55303), (93, 55304), (94, 55307), (92, 55306))


def check_extras(images):
    assert [images[i].size for i in range(55004, 55009)] == [FULL, FULL, HALF, FULL, HALF]
    assert images[55004].tobytes() != images[55005].tobytes()
    assert all(images[i].size == (52, 40) and images[i].getbbox() for i in range(55305, 55309))
    check_car(images)
    assert all(images[i].size == PICTURE and images[i].getbbox() for i in (*range(55820, 55823), *range(55830, 55832)))


# the car's parts and the pressures have the size of the slot of their model, and each picture differs
def check_car(images):
    assert len(CAR) == len(set(CAR)) == 39
    for part, (first, names) in car_art.PARTS.items():
        states = [images[first + i] for i in range(len(names))]
        assert all(image.size == layout.CAR_SLOTS[part][2:] and image.getbbox() for image in states), part
        assert len({image.tobytes() for image in states}) == len(names), part
    for wheel, slot in enumerate(layout.PILL_SLOTS):
        states = [images[56000 + 100*wheel + i] for i in range(PRESSURES)]
        assert all(image.size == slot[2:] and image.getbbox() for image in states), wheel
        assert len({image.tobytes() for image in states}) == PRESSURES, wheel


# without the filter the welcome page's words change and nothing else: the car stays as it is beside them
def check_unfitted(make_panel):
    words = dict(make_panel().car_images(False, True, True))
    without = dict(make_panel().car_images(False, False, True))
    assert sorted(words) == sorted(without) == [55004, 55005, 55006]
    for index in words:
        drawn = [Image.open(io.BytesIO(found[index])).convert("RGBA") for found in (words, without)]
        assert drawn[0].size == drawn[1].size and drawn[0].tobytes() != drawn[1].tobytes(), index
    assert len(without[55004]) < len(words[55004])


# every car of the setup has all of its drawings, each inside the slot of its part; a car with two doors has
# nothing to draw at the rear ones
def check_cars():
    for car in car_art.CARS + car_art.SWITCHED:
        car_art.use(car)
        for name in car_art.DRIVE if car in car_art.SWITCHED else ():
            x, y, width, height = layout.correction_slot(layout.DRIVE_BOXES[name])
            box = car_art.layer(name).getbbox()
            assert x <= box[0] and y <= box[1] and box[2] <= x + width and box[3] <= y + height, (car, name)
        for part, (_, names) in car_art.PARTS.items():
            x, y, width, height = layout.CAR_SLOTS[part]
            for name in names:
                box = car_art.layer(name).getbbox()
                assert box or car in ("f21", "f22", "f23", "f32", "m4"), (car, name)
                right, bottom = x + width, y + height
                assert not box or x <= box[0] and y <= box[1] and box[2] <= right and box[3] <= bottom, (car, name)
    car_art.use(car_art.CARS[0])


# the buttons take their icons from their own models, and each text has a model and a place on the full screen
def check_buttons(tree, models, flag):
    for model, image in BUTTONS:
        assert models.pop(model) == (56892 if flag and model == 30 else image), model
    state = tree.find(".//toolbarHmiState")
    buttons = [(int(b.get("action")), int(b.get("imageModel"))) for b in state.findall("toolbarComponents/button")]
    assert buttons == [(21 + i, model) for i, (model, _) in enumerate(BUTTONS)]
    labels = state.findall("components/label")
    assert [int(label.get("model")) for label in labels] == sorted(int(label.get("model")) for label in labels)
    assert {int(label.get("model")) for label in labels} == set(range(200, 225))
    for label in labels:
        assert tree.find(f".//raDataModel[@id='{label.get('model')}']") is not None
        size = {p.get("id"): p.get("value") for p in label.iter("property")}
        x, y, width, height = (int(size[key]) for key in ("20", "21", "9", "10"))
        assert 0 <= x <= 1024 - width + 16 and 8 <= y <= 382 - height, label.get("model")
        beside = [int(a.get("value")) for a in label.iter("assignment") if a.get("conditionValue") == "1"]
        # the fault table is hidden beside the split screen, the other figures move with their page
        if int(label.get("model")) < 209:
            assert beside == [split_screen.HIDDEN]
        else:
            assert len(beside) <= 1 and (not beside or beside[0] + width <= split_screen.WIDTH + 16)
