# SPDX-License-Identifier: GPL-3.0-only
# the car of the welcome page, an x-ray drawing of an F10: layers of light that lie over one another on the page
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent / "renders"
PAGE = (1024, 374)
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


def layer(name):
    return Image.open(HERE / f"car-{name}.png").convert("RGBA")
