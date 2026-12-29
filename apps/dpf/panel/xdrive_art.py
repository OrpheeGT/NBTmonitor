# SPDX-License-Identifier: GPL-3.0-only
# the xDrive switch of the welcome page: its big ON and OFF button, and what the setup draws over the words of the
# backdrop on a car that has the switch: the name, and what has to be so before the button switches
import io

from PIL import Image, ImageDraw

from draw import font, WHITE
from parts import AMBER
from png_pack import smaller
from shapes import Pen, K
import welcome_art

# the button's images, one for each state in the page's order of states
FIRST = 55050
STATES = ("unknown", "on", "off", "busy")
# a digit cell of the monitor page shows the button: its place as a cell, its component from left and top with its
# width and height, and where the button stands in it
BUTTON_CELL_AT = (82, 42)
BUTTON_SLOT = (26, 42, 248, 92)
AT = (26, 54)
SIZE = (248, 80)
# the part of a backdrop, from its top left corner, that the setup replaces: the words, above the maker's line
PANEL = (416, 301)
MIDDLE = 150  # of the name, the button and the list
EDGE, LIT, LIST = (150, 158, 170), (196, 30, 44), (201, 209, 220)
# in each language the heading and what the switch asks for
WORDS = {
    "en": ("Requirements", "Car stopped", "Gearbox in P", "Engine running", "Press HU twice"),
    "ro": ("Cerințe", "Mașina oprită", "Cutia în P", "Motorul pornit", "Apasă HU de două ori"),
    "fr": ("Conditions", "Voiture à l'arrêt", "Boîte en P", "Moteur en marche", "Touche HU deux fois"),
    "de": ("Voraussetzungen", "Auto steht", "Getriebe in P", "Motor läuft", "HU-Taste zweimal")}
# another cell holds the line under the requirements: its place, its component, and the middle of its words
LINE_CELL_AT = (82, 210)
LINE_SLOT = (26, 210, 248, 80)
LINE_MIDDLE = 274
LINE_FIRST = 55200
# what that line can say, in the order of the page's XLine
LINES = {
    "en": ("Checking...", "Switching...", "HU button: check", "Press HU again", "Stop the car first", "Put it in P",
           "Start the engine", "Car not ready", "Readings missing", "Already off", "Neutral, clutch up",
           "Car not supported", "No answer", "Not confirmed"),
    "ro": ("Se verifică...", "Se comută...", "Tasta HU: verifică", "Apasă iar HU", "Oprește mașina", "Pune în P",
           "Pornește motorul", "Mașina nu e gata", "Date incomplete", "Era deja oprit", "Pune în punct mort",
           "Mașină incompatibilă", "Niciun răspuns", "Neconfirmat"),
    "fr": ("Vérification...", "Commutation...", "Touche HU : vérifier", "Appuyez encore", "Arrêtez la voiture",
           "Passez en P", "Démarrez le moteur", "Voiture pas prête", "Données absentes", "Déjà désactivé",
           "Point mort, embrayage", "Voiture incompatible", "Pas de réponse", "Non confirmé"),
    "de": ("Wird geprüft...", "Schaltet um...", "HU-Taste: prüfen", "HU noch einmal", "Auto anhalten",
           "In P schalten", "Motor starten", "Auto nicht bereit", "Daten fehlen", "Schon aus", "Leerlauf, Kupplung",
           "Nicht unterstützt", "Keine Antwort", "Nicht bestätigt")}


# the half of what the car is in is lit, neither while that is not known
def button(state):
    w, h = SIZE
    pen = Pen(w, h, EDGE, 2)
    if state in ("on", "off"):
        left = 6 if state == "on" else w//2 + 2
        box = [(left, 6), (left + w//2 - 8, h - 6)]
        pen.draw.rounded_rectangle(pen.scaled(box), (h//2 - 6)*K, LIT)
    pen.rounded(((1, 1), (w - 1, h - 1)), h//2 - 1)
    image = pen.result()
    draw = ImageDraw.Draw(image)
    if state == "busy":
        for x in (w//2 - 30, w//2, w//2 + 30):
            draw.ellipse([x - 8, h//2 - 8, x + 8, h//2 + 8], AMBER)
        return image
    for text, x, active in (("ON", w//4 + 2, state == "on"), ("OFF", 3*w//4 - 2, state == "off")):
        draw.text((x, h//2), text, WHITE if active else EDGE, font=font(38, "Bold"), anchor="mm")
    return image


def packed(image):
    stream = io.BytesIO()
    image.quantize(64, Image.Quantize.FASTOCTREE).save(stream, "PNG", optimize=True)
    return smaller(stream.getvalue())


# the images of the button, each as large as its component, in the order of their image ids
def button_images():
    for index, state in enumerate(STATES, FIRST):
        canvas = Image.new("RGBA", BUTTON_SLOT[2:])
        canvas.alpha_composite(button(state), (AT[0] - BUTTON_SLOT[0], AT[1] - BUTTON_SLOT[1]))
        yield index, packed(canvas)


# the pictures of what the line under the requirements says, in the order of their image ids
def line_images(language):
    face = font(24, "Bold")
    for index, words in enumerate(LINES[language], LINE_FIRST):
        assert face.getlength(words) <= LINE_SLOT[2], words
        canvas = Image.new("RGBA", LINE_SLOT[2:])
        at = MIDDLE - LINE_SLOT[0], LINE_MIDDLE - LINE_SLOT[1]
        ImageDraw.Draw(canvas).text(at, words, AMBER, font=face, anchor="mm")
        yield index, packed(canvas)


# the name of the switch over its button, and under it what has to be so
def panel(language):
    heading, *needs = WORDS[language]
    image = Image.new("RGBA", PANEL)
    welcome_art.write(image, MIDDLE, 42, "xDrive", 46, WHITE, "Bold", anchor="ms")
    welcome_art.write(image, MIDDLE, 163, heading, 24, AMBER, "Bold", anchor="ms")
    left = MIDDLE - round(max(font(20).getlength(need) for need in needs))//2 - 7
    for row, need in enumerate(needs):
        baseline = 185 + 20*row
        ImageDraw.Draw(image).ellipse([left, baseline - 10, left + 6, baseline - 4], LIT)
        welcome_art.write(image, left + 14, baseline, need, 20, LIST)
    return image


# as the setup reads it: eight bits to a pixel, with the colours' own transparency
def panel_png(language):
    stream = io.BytesIO()
    panel(language).quantize(32, Image.Quantize.FASTOCTREE).save(stream, "PNG", bits=8)
    return stream.getvalue()
