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
#ifndef DPF_OIL_SENSOR
#define DPF_OIL_SENSOR DPF_HOME "/oil-sensor"  // 0 for an N57, 2 for an N47's switch
#endif
#ifndef DPF_ANIMATIONS
#define DPF_ANIMATIONS DPF_HOME "/animations"  // OPTION > Settings > Animations
#endif
#ifndef DPF_ALERT
#define DPF_ALERT DPF_HOME "/regeneration-alert"  // OPTION > Settings > Regeneration alert
#endif
#ifndef DPF_READY
#define DPF_READY DPF_HOME "/quick-return"  // OPTION > Settings > Quick return
#endif
#ifndef DPF_LANGUAGE
#define DPF_LANGUAGE DPF_HOME "/language"  // picked in the setup on the PC
#endif
#ifndef DPF_CLEARED
#define DPF_CLEARED DPF_HOME "/cleared-faults"  // the codes that the last clearing took away
#endif
#ifndef DPF_FILTER
#define DPF_FILTER DPF_HOME "/filter"  // 0 when the setup was told there is none
#endif
#ifndef DPF_XDRIVE
#define DPF_XDRIVE DPF_HOME "/xdrive"  // 1 when the setup put the xDrive switch on
#endif
// the two programs of NBTxDrive, third_party/nbtxdrive
#define DPF_XDRIVE_CHECK DPF_HOME "/nbt_xdrive_check"
#define DPF_XDRIVE_SWITCH DPF_HOME "/nbt_xdrive_switch"
#endif
