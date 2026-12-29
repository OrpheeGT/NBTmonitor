# SPDX-License-Identifier: GPL-3.0-only
# every language draws the same images within iDrive's limit, and only those with words differ from the English ones
from pathlib import Path
import sys
import tempfile
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build"), str(Path(__file__).parent)]
from idrive_page import build_images
from layout import Panel
import words

# the welcome and fault code backdrops, the DPF cards and tabs, the soot load, the pages, the pill and notices
WORDED = (*range(55000, 55010), *range(55020, 55031), *range(55400, 55416), *range(55542, 55545), *range(55820, 55832))


def drawn(folder, language):
    target = folder / language
    target.mkdir()
    build_images(target / "Dpf_ALL_Images.zip", Panel(False, 4, language).generate(target / "Dpf.xml"))
    with ZipFile(target / "Dpf_ALL_Images.zip") as images:
        return (target / "Dpf.xml").read_bytes(), {name: images.read(name) for name in images.namelist()}


def main():
    keys = [set(table) for table in words.TABLES.values()]
    assert all(found == keys[0] for found in keys)
    assert set(words.TABLES) | {"en"} == set(words.LANGUAGES)
    with tempfile.TemporaryDirectory() as temp:
        folder = Path(temp)
        description, english = drawn(folder, "en")
        for language in words.TABLES:
            xml, images = drawn(folder, language)
            assert xml == description and sorted(images) == sorted(english)
            changed = {int(name.split(".")[0]) for name in images if images[name] != english[name]}
            assert changed and changed <= set(WORDED), (language, sorted(changed - set(WORDED)))
    print("images of", len(words.LANGUAGES), "languages verified")


if __name__ == "__main__":
    main()
