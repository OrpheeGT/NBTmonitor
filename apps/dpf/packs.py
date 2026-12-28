# SPDX-License-Identifier: GPL-3.0-only
# the images and texts of the build: each language's, and what the installer lays over them for what was picked
import shutil
from zipfile import ZipFile, ZIP_DEFLATED

from layout import Panel
import car_art
import words
from idrive_page import build_images, IMAGE_LIMIT_BYTES, LANGUAGES

NAME = "Dpf"


# the size of the images with others laid over them, as the installer writes that archive
def merged_bytes(images, *laid):
    sizes = {}
    for path in (images, *laid):
        with ZipFile(path) as archive:
            sizes.update((entry.filename, entry.compress_size) for entry in archive.infolist())
    return 22 + sum(76 + 2*len(name) + size for name, size in sizes.items())


# one of the packs laid over the images of a language, which the page must still take with it
def lay(stage, language, name, images):
    with ZipFile(stage / name, "w", ZIP_DEFLATED) as archive:
        for index, data in sorted(images.items()):
            archive.writestr(f"{index}.png", data)
    size = max(merged_bytes(stage / f"images-{language}{tail}.zip", stage / name) for tail in ("", "-6"))
    print(f"{name}: images with it {size:,} bytes")
    if size >= IMAGE_LIMIT_BYTES:
        raise ValueError(f"The images with {name} exceed {IMAGE_LIMIT_BYTES:,} bytes")


# what differs for every other car than the one in the images, in each language
def car_packs(args, stage):
    for car in car_art.CARS[1:]:
        parts = {}
        for language in words.LANGUAGES:
            own = dict(Panel(args.factory_flag, 4, language, car).car_images(not parts))
            parts = parts or {index: data for index, data in own.items() if index >= 55900}
            lay(stage, language, f"car-{car}-{language}.zip", {**parts, **own})


# the welcome pictures for a car without its particulate filter. the first car's also hold the split screen's
def filterless_packs(args, stage):
    for car in car_art.CARS:
        first = car == car_art.CARS[0]
        for language in words.LANGUAGES:
            own = dict(Panel(args.factory_flag, 4, language, car).car_images(False, False, first))
            name = f"nofilter-{language}.zip" if first else f"nofilter-{car}-{language}.zip"
            lay(stage, language, name, own)


# an N57 has no oil pressure sensor: its own engine and gearbox pages, laid over the six-cylinder images
def n57_packs(args, stage):
    for language in words.LANGUAGES:
        panel = Panel(args.factory_flag, 6, language, sensor=False)
        lay(stage, language, f"n57-{language}.zip", dict(panel.sensor_images()))


# images and texts for each language, the images once more for six cylinders, the other cars, the N57's engine
# page and the pictures without the filter. the installer puts on the head unit what was picked in the setup
def packs(args, stage):
    drawn = stage / "drawn"
    for language in words.LANGUAGES:
        for cylinders, tail in ((4, ""), (6, "-6")):
            drawn.mkdir()
            panel = Panel(args.factory_flag, cylinders, language)
            build_images(drawn / f"{NAME}_ALL_Images.zip", panel.generate(drawn / f"{NAME}.xml"))
            (drawn / f"{NAME}_ALL_Images.zip").replace(stage / f"images-{language}{tail}.zip")
            (drawn / f"{NAME}.xml").replace(stage / f"{NAME}.xml")  # the same from every set
            shutil.rmtree(drawn)
        with ZipFile(stage / f"texts-{language}.zip", "w", ZIP_DEFLATED) as texts:
            for unit in LANGUAGES:  # whatever the head unit is set to, it gets the app's language
                texts.writestr(unit + ".txt", f"100000={unit}\n" + words.menu_lines(language))
    car_packs(args, stage)
    filterless_packs(args, stage)
    n57_packs(args, stage)
    shutil.copyfile(stage / "images-en.zip", stage / f"{NAME}_ALL_Images.zip")
    shutil.copyfile(stage / "texts-en.zip", stage / f"{NAME}_ALL_Texts.zip")
