# SPDX-License-Identifier: GPL-3.0-only
# the car of the welcome page, an x-ray drawing: layers of light that lie over one another on the page
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent / "renders/cars"
# the cars the setup offers, by chassis code. the first is the one in each language's images; the others' own
# images are packed apart, and the setup puts the chosen ones over them
CARS = ("f10", "f11", "f15", "f20", "f21", "f22", "f23", "f25", "f30", "f31", "f32", "f34", "f36", "m3", "m4")
PAGE = (1024, 374)
# these cars have a second drawing for the xDrive switch, in a folder of its own: the car with no axle lit, and the
# driven axles as layers over it, the rear one and then the front one
DRIVE_CARS = ("f10",)
SWITCHED = tuple(car + "-xdrive" for car in DRIVE_CARS)
DRIVE = {"drive-rear": 55981, "drive-front": 55980}
STEPS = 3  # of a swing, from shut to wide open
# a door that faces the driver: closed, closed under the cabin's light, then the steps of its swing
NEAR_DOOR = ("0", "0-lit", *(str(step) for step in range(1, STEPS + 1)))
# the first image id of each part and its renders in the order the page counts them
PARTS = {
    "cabin": (55900, ["cabin"]),
    "front-left": (55910, [f"front-left-{name}" for name in NEAR_DOOR]),
    "rear-left": (55920, [f"rear-left-{name}" for name in NEAR_DOOR]),
    "bonnet": (55930, [f"bonnet-{step}" for step in range(STEPS + 1)]),
    # both far doors on one picture: the steps of the front right, then of the rear right one
    "far": (55940, [f"far-{front}{rear}" for front in range(STEPS + 1) for rear in range(STEPS + 1) if front or rear]),
    "boot": (55960, [*(f"boot-{step}" for step in range(1, STEPS + 1)), "boot-lit"]),
    # the indicators; an open driver's door takes its mirror with it
    "turn": (55970, [f"turn-{name}" for name in ("left", "right", "both", "left-open", "both-open")]),
}


chosen = CARS[0]


def use(car):
    global chosen
    assert car in CARS + SWITCHED, car
    chosen = car


def layer(name):
    return Image.open(HERE / chosen / f"car-{name}.png").convert("RGBA")
