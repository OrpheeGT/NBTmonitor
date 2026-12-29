// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the xDrive switch: only on a car its check knows, with its programs, its line and its pictures
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const test = require('node:test');
const { at, IMAGES, XDRIVE, XDRIVE_PROGRAMS } = require('../core/app');
const { install } = require('../core/install');
const { loadPayload } = require('../core/payload');
const { decode } = require('../core/png');
const { status } = require('../core/status');
const { Unit } = require('../core/unit');
const { entries } = require('../core/zip');
const { fakeBuild, FakeUnit } = require('./helpers');
const { inflateRawSync } = require('node:zlib');

async function setup(build) {
  const fake = await FakeUnit.create();
  const folder = join(fake.root, 'build');
  await fakeBuild(folder, build);
  return { fake, unit: new Unit(fake), payload: await loadPayload(folder) };
}
const there = path => fs.access(path).then(() => true, () => false);
const plain = (unit, payload, xdrive) =>
  install(unit, payload, undefined, 4, 'en', 'f10', null, true, 'sensor', xdrive);

// the colour of a backdrop's pixel on the head unit
async function colourAt(fake, name, x, y) {
  const images = entries(await fs.readFile(fake.path(at(IMAGES))));
  const picture = decode(inflateRawSync(images.get(name).data));
  return picture.palette[picture.pixels[y * picture.width + x]];
}

test('the switch is put on with its programs, its button and the panel over the words', async () => {
  const { fake, unit, payload } = await setup();
  await plain(unit, payload, true);
  for (const name of XDRIVE_PROGRAMS) {
    assert.equal((await fs.stat(fake.path(at(name)))).mode & 0o777, 0o755, name);
  }
  assert.equal(String(await fs.readFile(fake.path(at(XDRIVE)))), '1\n');
  assert.ok(entries(await fs.readFile(fake.path(at(IMAGES)))).has('55050.png'));
  for (const name of ['55004.png', '55005.png', '55006.png']) {
    assert.deepEqual(await colourAt(fake, name, 39, 19), [1, 2, 3, 255], name);
    assert.deepEqual(await colourAt(fake, name, 447, 47), [0, 0, 0, 0], name);  // the rest of the headline
    assert.notDeepEqual(await colourAt(fake, name, 448, 47), [0, 0, 0, 0], name);
  }
  assert.deepEqual(await status(unit, payload).then(now => [now.xdrive, now.current]), [true, true]);
  assert.equal(await there(fake.path('/fs/ram3/nbtmonitor-xdrive/' + XDRIVE_PROGRAMS[0])), false);
});

const picture = async (fake, name) => String(inflateRawSync(entries(await fs.readFile(fake.path(at(IMAGES))))
  .get(name).data));

test('the axles go on a car that has a drawing of them, and blank pictures on the others', async () => {
  for (const [car, shown] of [['f10', 'drivetrain'], ['f30', 'blank']]) {
    const { fake, unit, payload } = await setup();
    await install(unit, payload, undefined, 4, 'en', car, null, true, true, true);
    for (const name of ['55980.png', '55981.png']) assert.equal(await picture(fake, name), shown, car);
  }
});

test('an update keeps the switch, and leaving it out takes its programs away', async () => {
  const { fake, unit, payload } = await setup();
  await plain(unit, payload, true);
  await plain(unit, payload, undefined);
  assert.deepEqual(await status(unit, payload).then(now => [now.xdrive, now.current]), [true, true]);
  await plain(unit, payload, false);
  for (const name of XDRIVE_PROGRAMS) assert.equal(await there(fake.path(at(name))), false, name);
  assert.equal(String(await fs.readFile(fake.path(at(XDRIVE)))), '0\n');
  assert.equal(entries(await fs.readFile(fake.path(at(IMAGES)))).has('55050.png'), false);
  assert.deepEqual(await status(unit, payload).then(now => [now.xdrive, now.current]), [false, true]);
});

test('a car the check does not know gets nothing, and without the switch it installs', async () => {
  for (const [verdict, said] of [['Diagnostic only', /did not pass .*Diagnostic only/], ['', /could not reach/]]) {
    const { unit, payload } = await setup({ verdict });
    await assert.rejects(plain(unit, payload, true), said);
    assert.equal((await status(unit, payload)).state, 'none');
    await plain(unit, payload, false);
    assert.equal((await status(unit, payload)).state, 'waiting');
  }
});
