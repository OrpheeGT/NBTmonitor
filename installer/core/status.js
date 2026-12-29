// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// what is on the head unit now, and its logs
const fs = require('node:fs/promises');
const { join, posix } = require('node:path');
const { at, CYLINDERS, SENSOR, OIL, FILES, FLAGS, LANGUAGES, LANGUAGE, CAR, CARS, PLATE, FILTER, LIBRARY, MANIFEST, LOGS,
  XDRIVE, XDRIVE_PROGRAMS, REMOVAL_ASKED } = require('./app');
const { UserError } = require('./errors');
const folder = require('./folder');
const { filesFor } = require('./payload');
const { read } = require('./stamp');

function describe({ there, manifest, library, flags, removing }) {
  if (removing && !manifest) return 'removing';
  if (!there || (!manifest && !library)) return 'none';
  if (!manifest || !library || !flags.armed) return flags.disabled ? 'blocked' : 'incomplete';
  if (flags.disabled) return 'blocked';
  if (flags.proven) return 'working';
  return flags.attempt ? 'trial' : 'waiting';
}

// current: whether the head unit has exactly the files of this build, or null when that cannot be said
// cylinders, oil, language, car, plate, fitted, xdrive: what the head unit is set up for, null if it does not say
async function status(unit, payload) {
  const removing = await unit.exists(REMOVAL_ASKED);
  const there = await folder.present(unit);
  const flags = {};
  for (const name of FLAGS) flags[name] = there && await unit.exists(at(name));
  const manifest = there && await unit.is('-f', at(MANIFEST));
  const library = there && await unit.is('-f', at(LIBRARY));
  const kept = there ? await unit.text(at(CYLINDERS)) : null;
  const cylinders = kept === null ? null : kept.toString('latin1').startsWith('6') ? 6 : 4;
  const told = there ? await folder.chosen(unit, SENSOR) : null;
  const oil = there ? Object.keys(OIL).find(kind => OIL[kind] === told) ?? 'sensor' : null;
  const word = there ? await folder.chosen(unit, LANGUAGE) : null;
  const language = LANGUAGES.includes(word) ? word : null;
  const code = there ? await folder.chosen(unit, CAR) : null;
  const car = CARS.includes(code) ? code : null;
  const plate = there ? read(await unit.text(at(PLATE))) : null;
  const fitted = there ? await folder.chosen(unit, FILTER) !== '0' : null;
  const xdrive = there ? await folder.chosen(unit, XDRIVE) === '1' : null;
  let current = null;
  if (manifest && payload) {
    const files = filesFor(payload, cylinders, language, car, plate, fitted, oil, xdrive);
    current = true;
    for (const name of xdrive ? [...FILES, ...XDRIVE_PROGRAMS] : FILES) {
      current = current && await unit.holds(at(name), files[name]);
    }
  }
  const state = describe({ there, manifest, library, flags, removing });
  return { state, current, cylinders, oil, language, car, plate: there ? plate?.text ?? '' : null, fitted, xdrive,
    flags };
}

async function saveLogs(unit, target) {
  const saved = [];
  for (const path of LOGS) {
    const data = await unit.text(path);
    if (data === null) continue;
    await fs.mkdir(target, { recursive: true });
    const file = join(target, posix.basename(path));
    await fs.writeFile(file, data);
    saved.push(file);
  }
  if (!saved.length) {
    throw new UserError('The head unit has no logs yet. Open NBTmonitor in the car and try again.');
  }
  return saved;
}

module.exports = { status, saveLogs, describe };
