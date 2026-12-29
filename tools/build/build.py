# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 HUCraft
# build NBTmonitor and put its files where the installer takes them from: build/payload/
# usage: python tools/build/build.py [--hmi-libs local/hmi-libs] [--factory-flag]
import argparse
from datetime import datetime, timezone
from hashlib import sha256
import json
from pathlib import Path
import shutil
import subprocess
import sys

REPOSITORY = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPOSITORY / "apps" / "dpf" / "panel"))
from car_art import CARS, SWITCHED

PAYLOAD = REPOSITORY / "build" / "payload"
LANGUAGES = ("ro", "en", "fr", "de")
# the images of each language for four and for six cylinders, and its texts
PACKS = tuple(name % language for language in LANGUAGES
              for name in ("images-%s.zip", "images-%s-6.zip", "texts-%s.zip"))
# the other drawings' own images in each language; the first car's is in the images themselves
DRAWINGS = (*CARS[1:], *SWITCHED)
CAR_PACKS = tuple("car-%s-%s.zip" % (car, language) for car in DRAWINGS for language in LANGUAGES)
# the engine page of an engine without an oil pressure sensor (N57, N47), laid over its cylinders' images
ENGINE_PACKS = tuple("%s-%s.zip" % (engine, language) for engine in ("n57", "n47") for language in LANGUAGES)
# the welcome pictures for a car without its particulate filter, the first car's under no name of a car
NOFILTER_PACKS = tuple("nofilter-%s%s.zip" % (car and car + "-", language)
                       for car in ("", *DRAWINGS) for language in LANGUAGES)
# the English images and texts again, under the names the page loads them by
ENGLISH = ("Dpf_ALL_Texts.zip", "Dpf_ALL_Images.zip")
# the xDrive switch: the programs of NBTxDrive, its pill and what is drawn over the backdrops' words
XDRIVE = ("nbt_xdrive_check", "nbt_xdrive_switch", "drive-f10.zip",
          *("xdrive-%s.zip" % language for language in LANGUAGES),
          *("xdrive-panel-%s.png" % language for language in LANGUAGES))
FILES = ("libDpf.so", "Dpf.xml", "nbt_sport", "nbt_dpf", "dids.cfg", "Dpf.manifest", "symbols.txt",
         *ENGLISH, *PACKS, *CAR_PACKS, *NOFILTER_PACKS, *ENGINE_PACKS, *XDRIVE)
# the sizes above which iDrive leaves a page out
LIMITS = {"Dpf.xml": 100000, **{name: 900000 for name in ("Dpf_ALL_Images.zip", *PACKS) if "mages" in name}}


def collect(built):
    """Copies the built files and writes the list the installer checks them against."""
    shutil.rmtree(PAYLOAD, ignore_errors=True)
    PAYLOAD.mkdir(parents=True)
    sums = {}
    for name in FILES:
        data = (built / name).read_bytes()
        if not data or len(data) >= LIMITS.get(name, len(data) + 1):
            raise SystemExit("%s is empty or too large for iDrive: %d bytes" % (name, len(data)))
        (PAYLOAD / name).write_bytes(data)
        sums[name] = sha256(data).hexdigest()
    version = json.loads((REPOSITORY / "package.json").read_text(encoding="utf-8"))["version"]
    built_at = datetime.now(timezone.utc).isoformat(timespec="seconds")
    listing = {"version": version, "built": built_at, "files": sums}
    (PAYLOAD / "payload.json").write_text(json.dumps(listing, indent=2) + "\n", encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description="Build NBTmonitor for the installer.")
    parser.add_argument("--hmi-libs", type=Path, default=REPOSITORY / "local" / "hmi-libs",
                        help="folder with libAppFramework.A.so and libCoreFramework.A.so from the head unit")
    parser.add_argument("--factory-flag", action="store_true",
                        help="keep the head unit's own flag on the toolbar button")
    args = parser.parse_args()
    command = [sys.executable, "-B", str(REPOSITORY / "apps" / "dpf" / "build.py"), "--fw", str(args.hmi_libs)]
    subprocess.run(command + (["--factory-flag"] if args.factory_flag else []), cwd=REPOSITORY, check=True)
    collect(REPOSITORY / "build" / "dpf" / "page" / "payload")
    print("Done: %s\nNow start the installer with: npm start" % PAYLOAD)


if __name__ == "__main__":
    main()
