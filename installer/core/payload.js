// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the files of one build, checked against the list the build wrote next to them
const { createHash } = require('node:crypto');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const { BUILT, CYLINDERS, IMAGES, TEXTS, PACKS, LANGUAGES, LANGUAGE, CAR, CARS, CAR_PACKS, PLATE,
  LIBRARY } = require('./app');
const { symbolsOf } = require('./elf');
const { UserError } = require('./errors');
const { stamped, written } = require('./stamp');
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

// what goes on the head unit for an engine of four or six cylinders, in one language, with one car, and with a
// number or name on it or none
function filesFor(payload, cylinders, language, car, plate = null) {
  const six = cylinders === 6;
  const used = LANGUAGES.includes(language) ? language : 'en';
  const chosen = CARS.includes(car) ? car : CARS[0];
  const files = { ...payload.files, [CYLINDERS]: Buffer.from(six ? '6\n' : '4\n') };
  files[LANGUAGE] = Buffer.from(used + '\n');
  files[CAR] = Buffer.from(chosen + '\n');
  const images = files[`images-${used}${six ? '-6' : ''}.zip`];
  const drawn = chosen === CARS[0] ? images : laidOver(images, files[`car-${chosen}-${used}.zip`]);
  files[IMAGES] = plate ? stamped(drawn, chosen, plate.mask) : drawn;
  files[PLATE] = written(plate);
  files[TEXTS] = files[`texts-${used}.zip`];
  for (const name of [...PACKS, ...LANGUAGES.map(code => `images-${code}-6.zip`), ...CAR_PACKS]) delete files[name];
  return files;
}

module.exports = { loadPayload, filesFor };
