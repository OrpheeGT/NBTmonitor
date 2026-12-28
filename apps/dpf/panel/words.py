# SPDX-License-Identifier: GPL-3.0-only
# the words drawn into the images: English as the drawing code writes them, the other languages from their tables
from draw import font
import words_de
import words_fr
import words_ro

LANGUAGES = ("en", "ro", "fr", "de")
TABLES = {"ro": words_ro.WORDS, "fr": words_fr.WORDS, "de": words_de.WORDS}
# the head unit's own menus, in its font: Welcome, Animations, On, Off, Settings, Reboot, its Yes and the popup's test
MENUS = {"en": ("Welcome", "Animations", "On", "Off", "Settings", "Reboot", "Yes, reboot",
               "Test notification"),
         "ro": ("Bun venit", "Animaţii", "Pornite", "Oprite", "Setări", "Reboot", "Da, reboot",
               "Test notificare"),
         "fr": ("Accueil", "Animations", "Activées", "Désactivées", "Paramètres", "Reboot", "Oui, reboot",
               "Tester l'alerte"),
         "de": ("Willkommen", "Animationen", "An", "Aus", "Einstellungen", "Reboot", "Ja, reboot",
               "Meldung testen")}
current = ["en"]


# the lines of a texts archive for the description's text ids
def menu_lines(language):
    welcome, animations, on, off, settings, reboot, yes, test = MENUS[language]
    rows = [(1, "NBTmonitor"), (2, welcome), (90, animations), (91, on), (92, off), (93, settings), (99, reboot),
            (100, yes), (101, test)]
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
