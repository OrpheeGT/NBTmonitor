# SPDX-License-Identifier: GPL-3.0-only
# pictures as palette images, which take a third of the space: the database has a size limit
from PIL import Image, ImageChops, ImageStat

from shapes import fewer_shades

# few colors keep each of the many pressure pictures small
PRESSURE_COLORS = 10
# the large pictures, the car of the welcome page keeping more colors than the rest
LARGE_COLORS, CAR_COLORS, LAYER_COLORS, BEAM_SHADES = 96, 96, 48, 32
SMALL_COLORS = 64  # digits and marks look the same with them
HEADLIGHTS = 600  # the head beams and their lamps are left of this


def quantized(image, colors):
    return image.quantize(colors, Image.Quantize.FASTOCTREE)


# further colors after the first count of them; own holds indices into those, laid where the mask says
def beside(small, count, own, colors, at, mask=None):
    first = small.getpalette("RGBA")[:4*count]
    first += [0]*(4*count - len(first))
    small.paste(Image.frombytes("P", own.size, bytes(index + count for index in own.tobytes())), at, mask)
    small.putpalette(first + colors, "RGBA")
    return small


def pressure(image):
    return quantized(fewer_shades(image, 48, 32), PRESSURE_COLORS)


# the head beams fade over the empty page, where a common palette draws rings: each opacity gets a color
def lit_car(image, unlit):
    shade = image.getchannel("A").point(lambda a: round(a*(BEAM_SHADES - 1)/255))
    empty = unlit.getchannel("A").point(lambda a: 0 if a else 255)
    empty.paste(0, (HEADLIGHTS, 0, image.width, image.height))  # the tail lamps keep the common colors
    colors = []
    for level in range(BEAM_SHADES):
        where = ImageChops.multiply(empty, shade.point([255 if value == level else 0 for value in range(256)]))
        mean = ImageStat.Stat(image, where).mean if where.getbbox() else (0, 0, 0, 0)
        colors += [round(value) for value in mean]
    return beside(quantized(image, CAR_COLORS), CAR_COLORS, shade, colors, (0, 0), empty)
