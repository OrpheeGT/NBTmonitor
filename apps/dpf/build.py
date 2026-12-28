# SPDX-License-Identifier: GPL-3.0-only
# build the DPF page and its two QNX programs
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
OUT = ROOT / "build/dpf"
NAME = "Dpf"
sys.path.insert(0, str(ROOT / "tools/build"))
sys.path.insert(0, str(ROOT / "platform/sport-page/panel"))
sys.path.insert(0, str(HERE / "panel"))
from layout import Panel
import car_art
import fault_texts
import words
import qnx_toolchain as qnx
from idrive_page import build_images, build_library, write_symbols, IMAGE_LIMIT_BYTES, LANGUAGES

PROGRAMS = ("nbt_sport", "nbt_dpf")
# your own lists of fault code names, if you have them: fault-texts.tsv in English, the others named after it
def fault_lists():
    found = {}
    for language in fault_texts.LANGUAGES:
        path = ROOT / "local" / ("fault-texts.tsv" if language == "en" else f"fault-texts-{language}.tsv")
        if path.is_file():
            found[language] = path
    return found


def page(args, stage):
    shared = ROOT / "platform/sport-page"
    files = ("page.cpp", "visit.cpp", "subscriptions.cpp", "tick.cpp", "settings.cpp")
    sources = [HERE / "page/entry.cpp", *(shared / f for f in files)]
    library = stage / f"lib{NAME}.so"
    flags, include, lists = [], stage / "include", fault_lists()
    if lists:
        table = include / "apps/dpf/page/fault_texts.inc"
        table.parent.mkdir(parents=True)
        for language, (count, cut) in fault_texts.write(lists, table).items():
            print(f"Fault texts: {count} engine codes from local/{lists[language].name}, {cut} of them cut with ...")
        flags = ["-I", include, "-DDPF_FAULT_TEXTS"]
    else:
        print("Fault texts: no local/fault-texts*.tsv, only the short built-in names")
    nm, providers = build_library(args, library, sources, flags)
    shutil.rmtree(include, ignore_errors=True)  # in the library now: not a file of the head unit
    write_symbols(library, nm, providers, stage / "symbols.txt")
    packs(args, stage)
    shutil.copyfile(HERE / f"page/{NAME}.manifest", stage / f"{NAME}.manifest")


# the size of the images with a car's own put over them, as the installer writes that archive
def merged_bytes(images, car):
    sizes = {}
    for path in (images, car):
        with ZipFile(path) as archive:
            sizes.update((entry.filename, entry.compress_size) for entry in archive.infolist())
    return 22 + sum(76 + 2*len(name) + size for name, size in sizes.items())


# what differs for every other car than the one in the images, in each language
def car_packs(args, stage):
    for car in car_art.CARS[1:]:
        parts = {}
        for language in words.LANGUAGES:
            own = dict(Panel(args.factory_flag, 4, language, car).car_images(not parts))
            parts = parts or {index: data for index, data in own.items() if index >= 55900}
            pack = stage / f"car-{car}-{language}.zip"
            with ZipFile(pack, "w", ZIP_DEFLATED) as archive:
                for index, data in sorted({**parts, **own}.items()):
                    archive.writestr(f"{index}.png", data)
            size = max(merged_bytes(stage / f"images-{language}{tail}.zip", pack) for tail in ("", "-6"))
            print(f"{pack.name}: images with this car {size:,} bytes")
            if size >= IMAGE_LIMIT_BYTES:
                raise ValueError(f"The images with {pack.name} exceed {IMAGE_LIMIT_BYTES:,} bytes")


# images and texts for each language, the images once more with six injectors, and the other cars. the installer
# puts those of one car, one number of cylinders and one language on the head unit, picked in the setup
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
    shutil.copyfile(stage / "images-en.zip", stage / f"{NAME}_ALL_Images.zip")
    shutil.copyfile(stage / "texts-en.zip", stage / f"{NAME}_ALL_Texts.zip")


def dpf_program(binary):
    most = ROOT / "platform/most-dsi"
    reader = HERE / "reader"
    sources = [reader / "main.cpp", reader / "transport.cpp", most / "dsi_client.cpp", most / "most/client.cpp"]
    command = [qnx.tool("qcc"), *qnx.CXX_FLAGS, "-I" + most.as_posix(), "-I" + ROOT.as_posix(),
               *(path.as_posix() for path in sources), "-o", binary.as_posix(), "-lm", "-lsocket"]
    subprocess.run(command, cwd=binary.parent, check=True)


def package(stage, folder):
    payload = folder / "payload"
    payload.mkdir(exist_ok=True)
    with ZipFile(folder / f"{NAME}.zip", "w") as archive:
        for path in sorted(stage.iterdir()):
            if path.name != "symbols.txt" and not path.name.endswith("-6.zip") and path.name[:4] != "car-":
                info = ZipInfo(f"{NAME}/" + path.name)
                info.create_system = 3
                info.external_attr = (0o100755 if path.name in PROGRAMS else 0o100644) << 16
                archive.writestr(info, path.read_bytes(), compress_type=ZIP_DEFLATED)
            path.replace(payload / path.name)


def main():
    parser = argparse.ArgumentParser()
    source = parser.add_mutually_exclusive_group()
    source.add_argument("--hu", type=Path, help="root of the extracted NBT filesystem")
    source.add_argument("--fw", type=Path, default=ROOT / "local/hmi-libs", help="two Classic framework libraries")
    parser.add_argument("--factory-flag", action="store_true", help="keep the head unit's own flag on the toolbar button")
    args = parser.parse_args()
    args.sdp = qnx.sdp_root()
    args.fw = (args.hu / "opt/hmi/lib" if args.hu else args.fw).resolve()
    qnx.use_toolchain()
    folder = OUT / "page"
    folder.mkdir(exist_ok=True, parents=True)
    os.environ["TMP"] = os.environ["TEMP"] = str(folder)
    reader = [ROOT / "platform/sport-reader/build.py", "--files", HERE / "reader/files.cpp", "--out", OUT / "reader"]
    subprocess.run([sys.executable, "-B", *reader], cwd=ROOT, check=True)
    with tempfile.TemporaryDirectory(dir=folder) as temp:
        stage = Path(temp)
        page(args, stage)
        shutil.copyfile(OUT / "reader/nbt_sport", stage / "nbt_sport")
        dpf_program(stage / "nbt_dpf")
        shutil.copyfile(HERE / "dids.cfg", stage / "dids.cfg")
        package(stage, folder)
    print(folder / f"{NAME}.zip")


if __name__ == "__main__":
    main()
