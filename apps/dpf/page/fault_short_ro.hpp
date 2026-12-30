// SPDX-License-Identifier: GPL-3.0-only
// the engine's fault codes by name, the few the app itself knows, sorted by code (ro)
#ifndef APPS_DPF_PAGE_FAULT_SHORT_RO_HPP
#define APPS_DPF_PAGE_FAULT_SHORT_RO_HPP
#include "apps/dpf/page/fault_list.hpp"

namespace dpf_page {
static const FaultName short_names_ro[] = {
    {0x240400, "EGR: prea puţin aer"}, {0x240500, "EGR: prea mult aer"}, {0x244800, "DPF: autonomie rămasă limitată"},
    {0x244900, "DPF: peste kilometrajul maxim"}, {0x244A00, "Turbo joasă pres.: presiune mică"},
    {0x244B00, "Turbo joasă pres.: presiune mare"}, {0x244C00, "Presiune turbo prea mică"},
    {0x244D00, "Presiune turbo prea mare"}, {0x245000, "DPF: cenuşă peste maxim"},
    {0x245300, "Furtun senzor DPF desprins/fisurat"}, {0x245400, "DPF: diferenţă de presiune mică"},
    {0x245500, "DPF: presiune mică după regenerare"}, {0x245600, "DPF: regenerare de sarcină activată"},
    {0x245700, "DPF foarte încărcat, contrapresiune"}, {0x245800, "DPF: contrapresiune peste maxim"},
    {0x245B00, "DPF: regenerare prea lungă"}, {0x245C00, "DPF înfundat: curgere blocată"},
    {0x245D00, "DPF lipsă sau stricat (debit mic)"}, {0x245E00, "DPF funingine: modele diferă, mare"},
    {0x245F00, "DPF funingine: modele diferă, mic"}, {0x246000, "DPF: funingine calculată prea multă"},
    {0x246100, "Contrapresiune după turbină greşită"}, {0x246200, "Temp. înainte de kat prea mare"},
    {0x246300, "Prea cald înainte de kat la regen."}, {0x246400, "Temp. înainte de kat neplauzibilă"},
    {0x246500, "Temp. înainte de DPF prea mare"}, {0x246600, "Prea cald înainte DPF la regenerare"},
    {0x246700, "Temp. înainte de DPF neplauzibilă"}, {0x246800, "DPF încă se poate regenera"},
    {0x246900, "DPF nu se mai poate regenera"}, {0x246A00, "DPF: regenerări prea dese"},
    {0x246F00, "Reglaj supapă rampă neplauzibil"}, {0x247000, "Presiune rampă sub minim"},
    {0x247100, "Presiune rampă peste maxim"}, {0x247500, "Presiune rampă prea mică"},
    {0x247700, "Presiune rampă prea mare"}, {0x247900, "Presiune rampă sub minim"},
    {0x247A00, "Presiune rampă peste maxim"}, {0x248500, "Presiune rampă prea mică"},
    {0x24BB00, "Injector 1: corecţie prea mare"}, {0x24BC00, "Injector 5: corecţie prea mare"},
    {0x24BD00, "Injector 3: corecţie prea mare"}, {0x24BE00, "Injector 6: corecţie prea mare"},
    {0x24BF00, "Injector 2: corecţie prea mare"}, {0x24C000, "Injector 4: corecţie prea mare"},
    {0x24C100, "Injector 1: corecţie prea mică"}, {0x24C200, "Injector 5: corecţie prea mică"},
    {0x24C300, "Injector 3: corecţie prea mică"}, {0x24C400, "Injector 6: corecţie prea mică"},
    {0x24C500, "Injector 2: corecţie prea mică"}, {0x24C600, "Injector 4: corecţie prea mică"},
    {0x24CE00, "Debitmetru aer: citeşte prea mult"}, {0x24CF00, "Debitmetru aer: citeşte prea puţin"},
    {0x250100, "Supapă dozare motorină: întreruptă"}, {0x250500, "Supapă presiune rampă: întreruptă"},
    {0x251300, "Clapetă acceleraţie: întreruptă"}, {0x253400, "Clapete admisie: poziţie greşită"},
    {0x253600, "Clapete admisie: poziţie greşită"}, {0x255200, "Senzor temp. antigel: valoare mare"},
    {0x255300, "Senzor temp. antigel: valoare mică"}, {0x255400, "Senzor temp. antigel: întrerupt/scurt"},
    {0x255500, "Senzor temp. antigel: scurt la masă"}, {0x255B00, "Supapă EGR: poziţie greşită"},
    {0x255C00, "Supapă EGR: poziţie greşită"}, {0x255D00, "Supapă EGR: circuit întrerupt"},
    {0x259E00, "Senzor temp. motorină: întrerupt/scurt"}, {0x25C600, "Furtunuri senzor DPF inversate"},
    {0x25CB00, "Senzor presiune ulei: scurt la plus"}, {0x25CC00, "Senzor presiune ulei: scurt la masă"},
    {0x25DA00, "Senzor presiune DPF: scurt la plus"}, {0x25E200, "Senzor presiune DPF: întrerupt/masă"},
    {0x25EC00, "Furtunuri DPF desprinse/înfundate"}, {0x267800, "Injector 1: defect electric"},
    {0x267A00, "Injector 3: defect electric"}, {0x267C00, "Injector 2: defect electric"},
    {0x267D00, "Injector 4: defect electric"}, {0x26F400, "Reducere NOx: randament prea mic"},
    {0x272000, "AdBlue: nu porneşte după autonomie"}, {0x272900, "Antigel rămâne rece (termostat\?)"},
    {0x272A00, "Temp. antigel mereu prea mare"}, {0x273B00, "Senzor ax cu came: semnal greşit"},
    {0x273C00, "Senzor ax cu came: fără semnal"}, {0x273E00, "Senzor vibrochen: semnal greşit"},
    {0x273F00, "Senzor vibrochen: fără semnal"}, {0x27F000, "Furtun de turbo desprins"},
    {0x27F100, "Furtun de turbo desprins"}, {0x29EA00, "Intercooler: randament prea mic"},
    {0x29EB00, "Răcitor EGR sau clapeta lui defecte"}, {0x2B7300, "Pompă ulei: presiune mare (mec.)"},
    {0x2B7400, "Pompă ulei: presiune mică (mec.)"}, {0x2C4E00, "Defect sistem NOx sau AdBlue prost"},
    {0x2C9000, "Supapă dozare blocată deschis"}, {0x2D0500, "Bujie 1: circuit întrerupt"},
    {0x2D0600, "Bujie 2: circuit întrerupt"}, {0x2D0700, "Bujie 3: circuit întrerupt"},
    {0x2D0800, "Bujie 4: circuit întrerupt"}, {0x2D0900, "Bujie 5: circuit întrerupt"},
    {0x2D0A00, "Bujie 6: circuit întrerupt"}, {0x2D1700, "Bujie 1: scurt la masă"},
    {0x2D1800, "Bujie 2: scurt la masă"}, {0x2D1900, "Bujie 3: scurt la masă"}, {0x2D1A00, "Bujie 4: scurt la masă"},
    {0x2D1B00, "Bujie 5: scurt la masă"}, {0x2D1C00, "Bujie 6: scurt la masă"},
    {0x2E4100, "Releu bujii: circuit întrerupt"}, {0x2F5300, "AdBlue de calitate slabă"},
    {0x338C00, "Catalizator SCR: randament mic"}
};
}
#endif
