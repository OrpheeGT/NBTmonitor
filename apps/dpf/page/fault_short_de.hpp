// SPDX-License-Identifier: GPL-3.0-only
// the engine's fault codes by name, the few the app itself knows, sorted by code (de)
#ifndef APPS_DPF_PAGE_FAULT_SHORT_DE_HPP
#define APPS_DPF_PAGE_FAULT_SHORT_DE_HPP
#include "apps/dpf/page/fault_list.hpp"

namespace dpf_page {
static const FaultName short_names_de[] = {
    {0x240400, "AGR: zu wenig Luft"}, {0x240500, "AGR: zu viel Luft"}, {0x244800, "DPF: begrenzte Restlaufstrecke"},
    {0x244900, "DPF: maximale Laufleistung erreicht"}, {0x244A00, "ND-Turbo: Ladedruck zu niedrig"},
    {0x244B00, "ND-Turbo: Ladedruck zu hoch"}, {0x244C00, "Ladedruck zu niedrig"}, {0x244D00, "Ladedruck zu hoch"},
    {0x245000, "DPF: Aschevolumen über Maximum"}, {0x245300, "DPF-Sensorschlauch ab/undicht"},
    {0x245400, "DPF: Differenzdruck zu niedrig"}, {0x245500, "DPF: Druck nach Regen. niedrig"},
    {0x245600, "DPF: Beladungsregen. aktiviert"}, {0x245700, "DPF stark beladen, Gegendruck"},
    {0x245800, "DPF: Gegendruck über Maximum"}, {0x245B00, "DPF: Regeneration dauerte zu lange"},
    {0x245C00, "DPF verstopft: Widerstand hoch"}, {0x245D00, "DPF fehlt oder defekt"},
    {0x245E00, "DPF-Ruß: Modelle abweichend, hoch"}, {0x245F00, "DPF-Ruß: Modelle abweich., niedrig"},
    {0x246000, "DPF: berechnete Rußmasse zu hoch"}, {0x246100, "Druck nach Turbine unplausibel"},
    {0x246200, "Abgastemp. vor Kat zu hoch"}, {0x246300, "Zu heiß vor Kat bei Regeneration"},
    {0x246400, "Temp. vor Kat unplausibel"}, {0x246500, "Abgastemp. vor DPF zu hoch"},
    {0x246600, "Zu heiß vor DPF bei Regeneration"}, {0x246700, "Temp. vor DPF unplausibel"},
    {0x246800, "DPF noch regenerierbar"}, {0x246900, "DPF nicht mehr regenerierbar"},
    {0x246A00, "DPF: Regenerationen zu häufig"}, {0x246F00, "Raildruckventil-Wert unplausibel"},
    {0x247000, "Raildruck unter Minimum"}, {0x247100, "Raildruck über Maximum"}, {0x247500, "Raildruck zu niedrig"},
    {0x247700, "Raildruck zu hoch"}, {0x247900, "Raildruck unter Minimum"}, {0x247A00, "Raildruck über Maximum"},
    {0x248500, "Raildruck zu niedrig"}, {0x24BB00, "Injektor 1: Korrektur zu hoch"},
    {0x24BC00, "Injektor 5: Korrektur zu hoch"}, {0x24BD00, "Injektor 3: Korrektur zu hoch"},
    {0x24BE00, "Injektor 6: Korrektur zu hoch"}, {0x24BF00, "Injektor 2: Korrektur zu hoch"},
    {0x24C000, "Injektor 4: Korrektur zu hoch"}, {0x24C100, "Injektor 1: Korrektur zu niedrig"},
    {0x24C200, "Injektor 5: Korrektur zu niedrig"}, {0x24C300, "Injektor 3: Korrektur zu niedrig"},
    {0x24C400, "Injektor 6: Korrektur zu niedrig"}, {0x24C500, "Injektor 2: Korrektur zu niedrig"},
    {0x24C600, "Injektor 4: Korrektur zu niedrig"}, {0x24CE00, "Luftmassenmesser zeigt zu viel"},
    {0x24CF00, "Luftmassenmesser zeigt zu wenig"}, {0x250100, "Mengenventil: Unterbrechung"},
    {0x250500, "Raildruckventil: Unterbrechung"}, {0x251300, "Drosselklappe: Unterbrechung"},
    {0x253400, "Drallklappen: Position falsch"}, {0x253600, "Drallklappen: Position falsch"},
    {0x255200, "Kühlmitteltemp.: Wert zu hoch"}, {0x255300, "Kühlmitteltemp.: Wert zu niedrig"},
    {0x255400, "Kühlmittelsensor: Unterbr./Schluss"}, {0x255500, "Kühlmittelsensor: Masseschluss"},
    {0x255B00, "AGR-Ventil: Position falsch"}, {0x255C00, "AGR-Ventil: Position falsch"},
    {0x255D00, "AGR-Ventil: Unterbrechung"}, {0x259E00, "Kraftstoffsensor: Unterbr./Schluss"},
    {0x25C600, "DPF-Sensorschläuche vertauscht"}, {0x25CB00, "Öldrucksensor: Plusschluss"},
    {0x25CC00, "Öldrucksensor: Masseschluss"}, {0x25DA00, "DPF-Drucksensor: Plusschluss"},
    {0x25E200, "DPF-Drucksensor: offen/Masse"}, {0x25EC00, "DPF-Druckschläuche ab/verstopft"},
    {0x267800, "Injektor 1: elektrischer Fehler"}, {0x267A00, "Injektor 3: elektrischer Fehler"},
    {0x267C00, "Injektor 2: elektrischer Fehler"}, {0x267D00, "Injektor 4: elektrischer Fehler"},
    {0x26F400, "NOx-Reduktion: Wirkung zu gering"}, {0x272000, "AdBlue: kein Neustart nach Restweg"},
    {0x272900, "Kühlmittel bleibt kalt (Thermostat)"}, {0x272A00, "Kühlmitteltemp. immer zu hoch"},
    {0x273B00, "Nockenwellensensor: falsches Signal"}, {0x273C00, "Nockenwellensensor: kein Signal"},
    {0x273E00, "Kurbelwellensensor: falsches Signal"}, {0x273F00, "Kurbelwellensensor: kein Signal"},
    {0x27F000, "Ladeluftschlauch ab"}, {0x27F100, "Ladeluftschlauch ab"},
    {0x29EA00, "Ladeluftkühler: Wirkung zu gering"}, {0x29EB00, "AGR-Kühler oder Bypass defekt"},
    {0x2B7300, "Ölpumpe: Druck zu hoch (mech.)"}, {0x2B7400, "Ölpumpe: Druck zu niedrig (mech.)"},
    {0x2C4E00, "NOx-Systemfehl. oder AdBlue schlecht"}, {0x2C9000, "Mengenventil klemmt offen"},
    {0x2D0500, "Glühkerze 1: Unterbrechung"}, {0x2D0600, "Glühkerze 2: Unterbrechung"},
    {0x2D0700, "Glühkerze 3: Unterbrechung"}, {0x2D0800, "Glühkerze 4: Unterbrechung"},
    {0x2D0900, "Glühkerze 5: Unterbrechung"}, {0x2D0A00, "Glühkerze 6: Unterbrechung"},
    {0x2D1700, "Glühkerze 1: Masseschluss"}, {0x2D1800, "Glühkerze 2: Masseschluss"},
    {0x2D1900, "Glühkerze 3: Masseschluss"}, {0x2D1A00, "Glühkerze 4: Masseschluss"},
    {0x2D1B00, "Glühkerze 5: Masseschluss"}, {0x2D1C00, "Glühkerze 6: Masseschluss"},
    {0x2E4100, "Glührelais: Unterbrechung"}, {0x2F5300, "AdBlue-Qualität schlecht"},
    {0x338C00, "SCR-Kat: Wirkung zu gering"}
};
}
#endif
