// SPDX-License-Identifier: GPL-3.0-only
// the engine's fault codes by name, the few the app itself knows, sorted by code (fr)
#ifndef APPS_DPF_PAGE_FAULT_SHORT_FR_HPP
#define APPS_DPF_PAGE_FAULT_SHORT_FR_HPP
#include "apps/dpf/page/fault_list.hpp"

namespace dpf_page {
static const FaultName short_names_fr[] = {
    {0x240400, "EGR: trop peu d'air"}, {0x240500, "EGR: trop d'air"}, {0x244800, "FAP: distance restante limitée"},
    {0x244900, "FAP: kilométrage maxi dépassé"}, {0x244A00, "Turbo BP: pression trop basse"},
    {0x244B00, "Turbo BP: pression trop haute"}, {0x244C00, "Pression turbo trop basse"},
    {0x244D00, "Pression turbo trop haute"}, {0x245000, "FAP: cendres au-dessus du max."},
    {0x245300, "Durite capteur FAP ôtée ou fuyante"}, {0x245400, "FAP: écart de pression trop faible"},
    {0x245500, "FAP: pression basse après régén."}, {0x245600, "FAP: régén. de charge activée"},
    {0x245700, "FAP très chargé, contre-pression"}, {0x245800, "FAP: contre-pression excessive"},
    {0x245B00, "FAP: régénération trop longue"}, {0x245C00, "FAP bouché: passage trop faible"},
    {0x245D00, "FAP absent ou HS (débit faible)"}, {0x245E00, "FAP suie: modèles écartés, haut"},
    {0x245F00, "FAP suie: modèles écartés, bas"}, {0x246000, "FAP: masse de suie trop haute"},
    {0x246100, "Contre-pression turbine incohérente"}, {0x246200, "Temp. avant cata trop haute"},
    {0x246300, "Trop chaud avant cata en régén."}, {0x246400, "Temp. avant cata incohérente"},
    {0x246500, "Temp. avant FAP trop haute"}, {0x246600, "Trop chaud avant FAP en régén."},
    {0x246700, "Temp. avant FAP incohérente"}, {0x246800, "FAP encore régénérable"},
    {0x246900, "FAP non régénérable"}, {0x246A00, "FAP: régénérations trop fréquentes"},
    {0x246F00, "Réglage régulateur rampe incohérent"}, {0x247000, "Pression rampe sous le minimum"},
    {0x247100, "Pression rampe au-dessus du max."}, {0x247500, "Pression de rampe trop basse"},
    {0x247700, "Pression de rampe trop haute"}, {0x247900, "Pression rampe sous le minimum"},
    {0x247A00, "Pression rampe au-dessus du max."}, {0x248500, "Pression de rampe trop basse"},
    {0x24BB00, "Injecteur 1: correction trop forte"}, {0x24BC00, "Injecteur 5: correction trop forte"},
    {0x24BD00, "Injecteur 3: correction trop forte"}, {0x24BE00, "Injecteur 6: correction trop forte"},
    {0x24BF00, "Injecteur 2: correction trop forte"}, {0x24C000, "Injecteur 4: correction trop forte"},
    {0x24C100, "Injecteur 1: correction trop faible"}, {0x24C200, "Injecteur 5: correction trop faible"},
    {0x24C300, "Injecteur 3: correction trop faible"}, {0x24C400, "Injecteur 6: correction trop faible"},
    {0x24C500, "Injecteur 2: correction trop faible"}, {0x24C600, "Injecteur 4: correction trop faible"},
    {0x24CE00, "Débitmètre: mesure trop haute"}, {0x24CF00, "Débitmètre: mesure trop basse"},
    {0x250100, "Vanne de débit: circuit ouvert"}, {0x250500, "Régulateur rampe: circuit ouvert"},
    {0x251300, "Papillon: circuit ouvert"}, {0x253400, "Volets d'admission: mal placés"},
    {0x253600, "Volets d'admission: mal placés"}, {0x255200, "Capteur temp. d'eau: trop haut"},
    {0x255300, "Capteur temp. d'eau: trop bas"}, {0x255400, "Capteur temp. d'eau: ouvert/c-c"},
    {0x255500, "Capteur temp. d'eau: c-c masse"}, {0x255B00, "Vanne EGR: position incorrecte"},
    {0x255C00, "Vanne EGR: position incorrecte"}, {0x255D00, "Vanne EGR: circuit ouvert"},
    {0x259E00, "Capteur temp. gasoil: ouvert/c-c"}, {0x25C600, "Durites capteur FAP inversées"},
    {0x25CB00, "Capteur pression huile: c-c au +"}, {0x25CC00, "Capteur pression huile: c-c masse"},
    {0x25DA00, "Capteur pression FAP: c-c au +"}, {0x25E200, "Capteur pression FAP: ouvert/masse"},
    {0x25EC00, "Durites FAP ôtées ou bouchées"}, {0x267800, "Injecteur 1: défaut électrique"},
    {0x267A00, "Injecteur 3: défaut électrique"}, {0x267C00, "Injecteur 2: défaut électrique"},
    {0x267D00, "Injecteur 4: défaut électrique"}, {0x26F400, "Réduction NOx: efficacité faible"},
    {0x272000, "AdBlue: pas de redémarrage après"}, {0x272900, "Eau reste froide (thermostat \?)"},
    {0x272A00, "Temp. d'eau toujours trop haute"}, {0x273B00, "Capteur AAC: signal erroné"},
    {0x273C00, "Capteur AAC: pas de signal"}, {0x273E00, "Capteur vilebrequin: signal faux"},
    {0x273F00, "Capteur vilebrequin: aucun signal"}, {0x27F000, "Durite de suralim. débranchée"},
    {0x27F100, "Durite de suralim. débranchée"}, {0x29EA00, "Intercooler: efficacité faible"},
    {0x29EB00, "Refroidisseur EGR ou volet HS"}, {0x2B7300, "Pompe à huile: pression haute"},
    {0x2B7400, "Pompe à huile: pression basse"}, {0x2C4E00, "Défaut NOx ou AdBlue mauvais"},
    {0x2C9000, "Vanne de débit bloquée ouverte"}, {0x2D0500, "Bougie 1: circuit ouvert"},
    {0x2D0600, "Bougie 2: circuit ouvert"}, {0x2D0700, "Bougie 3: circuit ouvert"},
    {0x2D0800, "Bougie 4: circuit ouvert"}, {0x2D0900, "Bougie 5: circuit ouvert"},
    {0x2D0A00, "Bougie 6: circuit ouvert"}, {0x2D1700, "Bougie 1: court-circuit masse"},
    {0x2D1800, "Bougie 2: court-circuit masse"}, {0x2D1900, "Bougie 3: court-circuit masse"},
    {0x2D1A00, "Bougie 4: court-circuit masse"}, {0x2D1B00, "Bougie 5: court-circuit masse"},
    {0x2D1C00, "Bougie 6: court-circuit masse"}, {0x2E4100, "Relais de bougies: circuit ouvert"},
    {0x2F5300, "AdBlue de mauvaise qualité"}, {0x338C00, "Catalyseur SCR: efficacité faible"}
};
}
#endif
