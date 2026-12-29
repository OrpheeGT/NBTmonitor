# SPDX-License-Identifier: GPL-3.0-only
# the pressure at each corner of the car drawn as pictures: a pill, green while the tyre is good and red when low
from PIL import Image, ImageDraw

from draw import font
from shapes import Pen, outlined

PILL = (91, 29)
# where the pill of the front left, front right, rear left and rear right wheel stands on the page: the front wheels
# in the left column and the rear ones in the right one, the far side of the car above
PILLS = ((311, 214), (311, 56), (927, 214), (927, 56))
GOOD, LOW, NONE = (48, 232, 128), (255, 72, 60), (107, 116, 128)
FILL, UNIT = (16, 22, 32), (170, 176, 186)
# tenths of a bar with a picture of their own: every low one, and every one that need not be low
LOW_VALUES, VALUES = range(10, 36), range(18, 41)


# the words of a wheel's pictures in the order the page counts them, and their colour
def words():
    yield "--", NONE
    yield "<1.0", LOW
    for tenths in LOW_VALUES:
        yield f"{tenths // 10}.{tenths % 10}", LOW
    for tenths in VALUES:
        yield f"{tenths // 10}.{tenths % 10}", GOOD
    yield ">4.0", GOOD


def pill(text, colour):
    shape = Pen(*PILL)
    shape.draw.rounded_rectangle([0, 0, PILL[0]*4 - 1, PILL[1]*4 - 1], 32, FILL)
    image = shape.result()
    image.alpha_composite(outlined(*PILL, 8, colour, 2))
    draw = ImageDraw.Draw(image)
    figures = "#ffffff" if colour == NONE else colour
    draw.text((50, 21), text, figures, font=font(20, "Bold"), anchor="rs")  # clear of the frame above and below
    draw.text((54, 21), "bar", UNIT, font=font(14), anchor="ls")
    return image


def pills():
    return [pill(text, colour) for text, colour in words()]
