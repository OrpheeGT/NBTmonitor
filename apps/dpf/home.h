// SPDX-License-Identifier: GPL-3.0-only
// the install folder on the head unit, the diagnostic program in it and the table of identifiers it reads
#ifndef APPS_DPF_HOME_H
#define APPS_DPF_HOME_H
#define DPF_HOME "/var/opt/hmi/data/rw/Plugins/Dpf"
#define DPF_PROGRAM DPF_HOME "/nbt_dpf"
#define DPF_TABLE DPF_HOME "/dids.cfg"
#ifndef DPF_CYLINDERS
#define DPF_CYLINDERS DPF_HOME "/cylinders"  // written by the installer
#endif
#ifndef DPF_ANIMATIONS
#define DPF_ANIMATIONS DPF_HOME "/animations"  // OPTION > Settings > Animations
#endif
#ifndef DPF_LANGUAGE
#define DPF_LANGUAGE DPF_HOME "/language"  // OPTION > Settings > Language
#endif
#ifndef DPF_PACKS
#define DPF_PACKS DPF_HOME  // the images and texts of each language, and the ones in use
#endif
#endif
