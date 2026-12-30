# SPDX-License-Identifier: GPL-3.0-only
# adds the popups of platform/idrive/notice.hpp and popup.hpp to a page's iDrive description
import xml.etree.ElementTree as ET

LINES = (6, 7, 8)
TITLE, STATE, EVENT, DISMISS, BUTTON_TEXT, BUTTON, LABELS = 9, 11, 12, 13, 14, 15, 16
# title, state, event, dismiss, button text, button, the lines and the first of their labels
NOTICE = (TITLE, STATE, EVENT, DISMISS, BUTTON_TEXT, BUTTON, LINES, LABELS)
WATCH = (973, 970, 971, 972, 974, 975, (976, 977), 978)
# iDrive's code for rank 3, that of its own small messages: under a call (7) and the cameras (101 and more).
# 1 to 13 all mean rank 102, over the side camera
PRIORITY = "16"


# the description with the popups as bytes
def with_notice(root):
    add_popup(root, *NOTICE)
    add_popup(root, *WATCH)
    xml = ET.tostring(root, encoding="unicode").replace(" />", "/>")
    # iDrive drops the last state of a description that does not end with a newline
    return ('<?xml version="1.0" encoding="UTF-8"?>\n' + xml.rstrip() + "\n").encode()


def add_popup(root, title, state, event, dismiss, button_text, button, lines, first_label):
    app = root.find("pluginApp")
    used = {node.get("id") for node in app.iter() if node.tag != "property"}
    ids = [*lines, title, state, event, dismiss, button_text, button, *range(first_label, first_label + len(lines))]
    taken = used & {str(i) for i in ids}
    if taken:
        raise ValueError(f"ids of a popup are taken: {sorted(taken)}")
    models = app.find("models")
    for model in (*lines, title, button_text):
        ET.SubElement(models, "raDataModel", id=str(model))
    ET.SubElement(app.find("actions"), "raAction", id=str(dismiss))
    ET.SubElement(app.find("events"), "popupEvent", id=str(event), priority=PRIORITY, target=str(state))
    popup = ET.SubElement(app.find("hmiStates"), "popupHmiState", id=str(state), textModel=str(title))
    components = ET.SubElement(popup, "components")
    for label, model in enumerate(lines, first_label):
        line = ET.SubElement(components, "label", id=str(label), model=str(model))
        ET.SubElement(ET.SubElement(line, "properties"), "property", id="2", value="false")
    ET.SubElement(components, "button", id=str(button), action=str(dismiss), model=str(button_text))
