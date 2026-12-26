// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// what NBTmonitor puts on the head unit, and where

const FOLDER = '/var/opt/hmi/data/rw/Plugins/Dpf';
const at = name => FOLDER + '/' + name;

const LIBRARY = 'libDpf.so';
const MANIFEST = 'Dpf.manifest';
// the engine's cylinders, picked in the setup: a line for the page, and the images drawn for that many
const CYLINDERS = 'cylinders';
// the images and texts in use: a copy of one language's, which OPTION > Settings > Language changes in the car
const IMAGES = 'Dpf_ALL_Images.zip';
const TEXTS = 'Dpf_ALL_Texts.zip';
const LANGUAGES = ['ro', 'en', 'fr', 'de'];
const PACKS = LANGUAGES.flatMap(code => [`images-${code}.zip`, `texts-${code}.zip`]);
// the manifest comes last: without it iDrive does not load the folder
const FILES = [LIBRARY, 'Dpf.xml', TEXTS, IMAGES, 'nbt_sport', 'nbt_dpf', 'dids.cfg', CYLINDERS, ...PACKS, MANIFEST];
// in the build the images for six cylinders have names of their own: they go on the head unit as those for four
const BUILT = [LIBRARY, 'Dpf.xml', 'nbt_sport', 'nbt_dpf', 'dids.cfg', ...PACKS,
  ...LANGUAGES.map(code => `images-${code}-6.zip`), MANIFEST];
const PROGRAMS = [LIBRARY, 'nbt_sport', 'nbt_dpf'];
// marks written by the startup guard of the page
const FLAGS = ['armed', 'attempt', 'disabled', 'proven', 'displayed', 'active'];
// what the page keeps itself: the choices of OPTION > Settings
const LANGUAGE = 'language';
const SETTINGS = ['animations', LANGUAGE];
const EVERY_FILE = [...FILES, ...FLAGS, ...SETTINGS].flatMap(name => [name, name + '.tmp']);

const PAGE_LOG = '/fs/ram3/dpf-page.log';
const LOGS = [PAGE_LOG, '/fs/ram3/dpf-reader.log'];
const FRAMEWORK = ['libAppFramework.A.so', 'libCoreFramework.A.so'];
const FRAMEWORK_FOLDER = '/opt/hmi/lib/';

// a removal that was asked for is finished once a restart has cleared the second mark
const REMOVAL_ASKED = '/var/opt/hmi/data/rw/.nbtmonitor-remove';
const REMOVAL_WAITS = '/fs/ram3/.nbtmonitor-remove';

module.exports = { FOLDER, at, LIBRARY, MANIFEST, FILES, BUILT, CYLINDERS, IMAGES, TEXTS, LANGUAGES, LANGUAGE, PROGRAMS,
  FLAGS, EVERY_FILE, PAGE_LOG, LOGS, FRAMEWORK, FRAMEWORK_FOLDER, REMOVAL_ASKED, REMOVAL_WAITS };
