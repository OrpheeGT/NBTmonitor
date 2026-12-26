# SPDX-License-Identifier: GPL-3.0-only
# the names of fault codes from lists of your own, shortened to one row each, as tables for the page library
# a list is a text file with tabs between unit, code and text; none is part of this repository
import re

from fault_words import SHORTER
import labels
from preview import head_unit_font

LANGUAGES = ("ro", "en", "fr", "de")  # in the order of the page's radio buttons
ENGINE = "12"         # the unit whose codes the page reads
PREFIX = "000000   "  # the code before a name
SPARE = 14            # the head unit's letters are not exactly the ones measured here
BYTES = 70            # a row of the page holds 79 bytes: the code, then the name
KEPT = 10             # letters of a part's name that a cut leaves at least
TRAILING = " ,:;.-/(&"  # not left standing before ...

def engine_codes(source):
    """code -> text of the engine's rows; the first row of a code counts"""
    found = {}
    for number, line in enumerate(source.read_text(encoding="utf-8-sig").splitlines(), 1):
        if not line.strip() or line.startswith("#"):
            continue
        cells = [cell.strip() for cell in line.split("\t")]
        if len(cells) != 3 or not re.fullmatch("[0-9A-Fa-f]{6}", cells[1]):
            raise SystemExit(f"{source.name}, line {number}: not unit, code and text with tabs between them")
        if cells[0] == ENGINE and cells[2]:
            found.setdefault(int(cells[1], 16), " ".join(cells[2].split()))
    return found


def replaced(text, long, short):
    """text with every whole-word long written short, and with its capital where it had one"""
    inside = long.startswith("~")  # ~long also ends a longer word
    long = long.lstrip("~")
    left = r"(?<![^\W\d_])" if long[0].isalpha() and not inside else ""
    right = r"(?![^\W\d_])" if long[-1].isalpha() else ""

    def as_written(found):
        return short[:1].upper() + short[1:] if found.group()[0].isupper() else short

    out = re.sub(left + re.escape(long) + right, as_written, text, flags=re.I)
    return re.sub(r"(?<!\.)\.\.(?!\.)", ".", out)


def abbreviated(text, fits, language):
    for long, short in SHORTER[language]:
        if fits(text):
            break
        text = replaced(text, long, short)
    return text


def ended(text, fits):
    """as many whole words as fit before ..."""
    words = text.split(" ")
    while len(words) > 1 and not fits(" ".join(words).rstrip(TRAILING) + "..."):
        words.pop()
    cut = " ".join(words).rstrip(TRAILING)
    while cut and not fits(cut + "..."):
        cut = cut[:-1]
    return cut + "..."


def cut_to_fit(text, fits):
    """what happened, after the last colon, stays whole: the part's name before it gives way, by words and then by
    letters. only what is too long even beside the shortest name is cut at its end"""
    part, colon, event = text.rpartition(": ")
    if not colon:
        return ended(text, fits)
    words = part.split(" ")
    names = [" ".join(words[:count]) for count in range(len(words) - 1, 0, -1)]
    names += [part[:length] for length in range(len(part) - 1, KEPT - 1, -1)]
    for name in (name.rstrip(TRAILING) for name in names):
        if len(name) >= KEPT and fits(name + "...: " + event):
            return name + "...: " + event
    name = part if len(part) <= KEPT else part[:KEPT].rstrip(TRAILING) + "..."
    return ended(name + ": " + event, fits)


def one_row(text, fits, language="en"):
    """the name as one row holds it: abbreviated, then without its remarks in brackets, and cut as a last resort"""
    if fits(text):
        return text
    short = abbreviated(text, fits, language)
    if not fits(short):
        short = abbreviated(re.sub(r"\s*\([^()]*\)", "", text), fits, language)
    if not fits(short):
        short = re.sub(r"^DDE( interne?)?: ", "", short)
        # a message's long name goes after what happened to it, so that the cut takes the name
        short = re.sub(r"^CAN (\S+): (.+)$", r"CAN: \2 (\1)", short)
    short = short[:1].upper() + short[1:]
    return short if fits(short) else cut_to_fit(short, fits)


def fitting():
    """says whether a name fits the row of the fault table beside its code"""
    face = head_unit_font()
    width = next(width for _, _, width in labels.COLUMNS)
    room = width - labels.INSET - face.getlength(PREFIX) - SPARE
    return lambda words: len(words.encode("utf-8")) <= BYTES and face.getlength(words) <= room


def quoted(text):
    return '"%s"' % text.replace("\\", "\\\\").replace('"', '\\"').replace("?", "\\?")


def table(language, source, fits):
    """the C table of one list, sorted by code; with how many codes it has and how many are cut"""
    rows, cut = [], 0
    for code, text in sorted(engine_codes(source).items()):
        name = one_row(text, fits, language)
        cut += "..." in name and "..." not in text
        rows.append("    {0x%06X, %s},\n" % (code, quoted(name)))
    if not rows:
        raise SystemExit(f"{source.name} has no codes of the engine (unit {ENGINE})")
    head = f"static const FaultName fault_texts_{language}[] = {{\n"
    return head + "".join(rows) + "};\n", (len(rows), cut)


def write(sources, target):
    """writes what the page library includes, from {language: list}; says each one's codes and cuts"""
    fits = fitting()
    tables, lists, counts = [], [], {}
    for language in LANGUAGES:
        if language not in sources:
            lists.append("{0, 0}")
            continue
        text, counts[language] = table(language, sources[language], fits)
        tables.append(text)
        lists.append(f"{{fault_texts_{language}, {counts[language][0]}}}")
    head = "// written by fault_texts.py from the lists in local/\n"
    every = "static const FaultList fault_lists[] = {" + ", ".join(lists) + "};\n"
    target.write_text(head + "".join(tables) + every, encoding="utf-8")
    return counts
