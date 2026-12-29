// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the files of one build, checked against the list the build wrote next to them
const { createHash } = require('node:crypto');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { BUILT, CYLINDERS, SENSOR, OIL, ENGINE_PACKS, IMAGES, TEXTS, PACKS, LANGUAGES, LANGUAGE, CAR, CARS, CAR_PACKS,
  NOFILTER_PACKS, PLATE, FILTER, XDRIVE, XDRIVE_PROGRAMS, XDRIVE_PACKS, DRIVE_PACKS, DRIVE_CARS, XDRIVE_PANELS,
  LIBRARY } = require('./app');
const { symbolsOf } = require('./elf');
const { UserError } = require('./errors');
const { withoutButton, withoutWords } = require('./filter');
const { stamped, written } = require('./stamp');
const { switched } = require('./xdrive');
const { laidOver } = require('./zip');

const SYMBOLS = 'symbols.txt';
const BUILD_IT = 'Run this first: python tools/build/build.py';

async function read(folder, name) {
  try {
    return await fs.readFile(join(folder, name));
  } catch {
    throw new UserError('A file is missing from the build: ' + name + '. ' + BUILD_IT);
  }
}

// symbols.txt has a line "library symbol" for every name the page library needs
function neededFrom(text) {
  const rows = text.toString('latin1').split(/\r?\n/).filter(Boolean).map(line => line.trim().split(/\s+/));
  return new Map(rows.map(([library, symbol]) => [symbol, library]));
}

async function loadPayload(folder) {
  let list;
  try {
    list = JSON.parse((await read(folder, 'payload.json')).toString('utf8'));
  } catch (error) {
    if (error instanceof UserError) throw error;
    throw new UserError('The list of the build is damaged. ' + BUILD_IT);
  }
  const files = {};
  for (const name of [...BUILT, SYMBOLS]) {
    files[name] = await read(folder, name);
    if (createHash('sha256').update(files[name]).digest('hex') !== list.files?.[name]) {
      throw new UserError('The file ' + name + ' is not the one from the build. ' + BUILD_IT);
    }
  }
  const needs = neededFrom(files[SYMBOLS]);
  delete files[SYMBOLS];
  const library = symbolsOf(files[LIBRARY]);
  if (!library.offers.has('pluginAppInfo') || library.needs.size !== needs.size ||
      [...library.needs].some(name => !needs.has(name))) {
    throw new UserError('The page library does not match its list of symbols. ' + BUILD_IT);
  }
  return { files, needs, version: list.version, built: list.built };
}

// what goes on the head unit for an engine (its cylinders and what tells its oil pressure), in one language, with one
// car, with a number or name on it or none, with the page of the particulate filter unless the car has none, and with
// the xDrive switch if it was picked
function filesFor(payload, cylinders, language, car, plate = null, fitted = true, oil = 'sensor', xdrive = false) {
  const six = cylinders === 6;
  const used = LANGUAGES.includes(language) ? language : 'en';
  const chosen = CARS.includes(car) ? car : CARS[0];
  const files = { ...payload.files, [CYLINDERS]: Buffer.from(six ? '6\n' : '4\n') };
  files[SENSOR] = Buffer.from(OIL[oil] + '\n');
  files[LANGUAGE] = Buffer.from(used + '\n');
  files[CAR] = Buffer.from(chosen + '\n');
  const images = files[`images-${used}${six ? '-6' : ''}.zip`];
  // with the switch, a car that has a second drawing for it is shown by that one
  const shown = xdrive && DRIVE_CARS.includes(chosen) ? `${chosen}-xdrive` : chosen;
  let drawn = shown === CARS[0] ? images : laidOver(images, files[`car-${shown}-${used}.zip`]);
  if (oil !== 'sensor') drawn = laidOver(drawn, files[`${oil === 'none' ? 'n57' : 'n47'}-${used}.zip`]);
  if (!fitted) {
    drawn = withoutWords(files, drawn, used, shown);
    files['Dpf.xml'] = withoutButton(files['Dpf.xml']);
  }
  if (xdrive) drawn = switched(drawn, files, used, chosen);
  files[XDRIVE] = Buffer.from(xdrive ? '1\n' : '0\n');
  files[IMAGES] = plate ? stamped(drawn, shown, plate.mask) : drawn;
  files[PLATE] = written(plate);
  files[FILTER] = Buffer.from(fitted ? '1\n' : '0\n');
  files[TEXTS] = files[`texts-${used}.zip`];
  const sixes = LANGUAGES.map(code => `images-${code}-6.zip`);
  const packs = [...PACKS, ...sixes, ...CAR_PACKS, ...NOFILTER_PACKS, ...ENGINE_PACKS, ...XDRIVE_PACKS,
    ...DRIVE_PACKS, ...XDRIVE_PANELS, ...(xdrive ? [] : XDRIVE_PROGRAMS)];
  for (const name of packs) delete files[name];
  return files;
}

module.exports = { loadPayload, filesFor };
