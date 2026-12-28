// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// what NBTmonitor puts on the head unit, and where

const FOLDER = '/var/opt/hmi/data/rw/Plugins/Dpf';
const at = name => FOLDER + '/' + name;

const LIBRARY = 'libDpf.so';
const MANIFEST = 'Dpf.manifest';
// the engine's cylinders, picked in the setup: a line for the page, and the images drawn for that many
const CYLINDERS = 'cylinders';
// the language, picked in the setup: a line for the page, and the images and texts drawn in it
const LANGUAGE = 'language';
const IMAGES = 'Dpf_ALL_Images.zip';
const TEXTS = 'Dpf_ALL_Texts.zip';
const LANGUAGES = ['ro', 'en', 'fr', 'de'];
const PACKS = LANGUAGES.flatMap(code => [`images-${code}.zip`, `texts-${code}.zip`]);
// the manifest comes last: without it iDrive does not load the folder
const FILES = [LIBRARY, 'Dpf.xml', TEXTS, IMAGES, 'nbt_sport', 'nbt_dpf', 'dids.cfg', CYLINDERS, LANGUAGE, MANIFEST];
// the build has each language's images and texts, those for six cylinders under names of their own
const BUILT = [LIBRARY, 'Dpf.xml', 'nbt_sport', 'nbt_dpf', 'dids.cfg', ...PACKS,
  ...LANGUAGES.map(code => `images-${code}-6.zip`), MANIFEST];
const PROGRAMS = [LIBRARY, 'nbt_sport', 'nbt_dpf'];
// marks written by the startup guard of the page
const FLAGS = ['armed', 'attempt', 'disabled', 'proven', 'displayed', 'active'];
// what the page keeps itself: the choice of OPTION > Settings > Animations
const SETTINGS = ['animations'];
// up to version 1.4 every language's images and texts were on the head unit, for a menu in the car
const EVERY_FILE = [...FILES, ...PACKS, ...FLAGS, ...SETTINGS].flatMap(name => [name, name + '.tmp']);

const PAGE_LOG = '/fs/ram3/dpf-page.log';
const LOGS = [PAGE_LOG, '/fs/ram3/dpf-reader.log'];
const FRAMEWORK = ['libAppFramework.A.so', 'libCoreFramework.A.so'];
const FRAMEWORK_FOLDER = '/opt/hmi/lib/';

// a removal that was asked for is finished once a restart has cleared the second mark
const REMOVAL_ASKED = '/var/opt/hmi/data/rw/.nbtmonitor-remove';
const REMOVAL_WAITS = '/fs/ram3/.nbtmonitor-remove';

module.exports = { FOLDER, at, LIBRARY, MANIFEST, FILES, BUILT, CYLINDERS, IMAGES, TEXTS, PACKS, LANGUAGES, LANGUAGE,
  PROGRAMS, FLAGS, EVERY_FILE, PAGE_LOG, LOGS, FRAMEWORK, FRAMEWORK_FOLDER, REMOVAL_ASKED, REMOVAL_WAITS };
