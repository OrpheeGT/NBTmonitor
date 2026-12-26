# SPDX-License-Identifier: GPL-3.0-only
# the words drawn into the images: English as the drawing code writes them, the other languages from their tables
from draw import font
import words_de
import words_fr
import words_ro

LANGUAGES = ("en", "ro", "fr", "de")
TABLES = {"ro": words_ro.WORDS, "fr": words_fr.WORDS, "de": words_de.WORDS}
# the head unit's own menus, in its font: Welcome, Animations, On, Off, Settings, Language, Reboot, its Yes, and
# the line under the languages
MENUS = {"en": ("Welcome", "Animations", "On", "Off", "Settings", "Language", "Reboot", "Yes, reboot",
                "Reboot after choosing"),
         "ro": ("Bun venit", "Animaţii", "Pornite", "Oprite", "Setări", "Limbă", "Reboot", "Da, reboot",
                "După alegere: Reboot"),
         "fr": ("Accueil", "Animations", "Activées", "Désactivées", "Paramètres", "Langue", "Reboot", "Oui, reboot",
                "Après le choix : Reboot"),
         "de": ("Willkommen", "Animationen", "An", "Aus", "Einstellungen", "Sprache", "Reboot", "Ja, reboot",
                "Nach der Wahl: Reboot")}
NAMES = ("Română", "English", "Français", "Deutsch")  # in the order of the radio buttons
current = ["en"]


# the lines of a texts archive for the description's text ids
def menu_lines(language):
    welcome, animations, on, off, settings, chosen, reboot, yes, after = MENUS[language]
    rows = [(1, "NBTmonitor"), (2, welcome), (90, animations), (91, on), (92, off), (93, settings), (94, chosen),
            *enumerate(NAMES, 95), (99, reboot), (100, yes), (101, after)]
    return "".join(f"{number}={text}\n" for number, text in rows)


def use(language):
    assert language in LANGUAGES, language
    current[0] = language


# a word without a translation stops the build
def of(english):
    return english if current[0] == "en" else TABLES[current[0]][english]


# the size at which the words fit the room: the one asked for, or the next smaller one that does
def fit(words, size, room, weight="Medium"):
    while size > 12 and font(size, weight).getlength(words) > room:
        size -= 1
    assert font(size, weight).getlength(words) <= room, (words, size, room)
    return size
