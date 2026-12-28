// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// a car without its particulate filter: what it gets on the head unit, and that the choice is kept
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const test = require('node:test');
const { at, FILTER, IMAGES, NOFILTER_PACKS } = require('../core/app');
const { install } = require('../core/install');
const { loadPayload } = require('../core/payload');
const { status } = require('../core/status');
const { Unit } = require('../core/unit');
const { entries } = require('../core/zip');
const { fakeBuild, FakeUnit } = require('./helpers');

async function setup() {
  const fake = await FakeUnit.create();
  const folder = join(fake.root, 'build');
  await fakeBuild(folder);
  const kept = name => fs.readFile(fake.path(at(name)));
  const picture = async name => entries(await kept(IMAGES)).get(name).data;
  return { fake, unit: new Unit(fake), payload: await loadPayload(folder), kept, picture };
}

test('without the filter there is no button for its page and no word of it, until it is said otherwise', async () => {
  const { fake, unit, payload, kept, picture } = await setup();
  const own = (pack, name) => entries(payload.files[pack]).get(name).data;
  const state = async () => status(unit, payload).then(now => [now.fitted, now.current]);
  assert.equal((await status(unit, payload)).fitted, null);
  await install(unit, payload);
  assert.equal(String(await kept(FILTER)), '1\n');
  assert.deepEqual(await kept('Dpf.xml'), payload.files['Dpf.xml']);
  assert.deepEqual(await state(), [true, true]);

  await install(unit, payload, undefined, 4, 'de', 'f30', null, false);
  assert.equal(String(await kept(FILTER)), '0\n');
  const described = String(await kept('Dpf.xml'));
  // neither the page's button nor the one that tries the popup
  assert.deepEqual([...described.matchAll(/action="(\d+)"/g)].map(found => found[1]), ['21', '23']);
  assert.deepEqual(await picture('55004.png'), own('nofilter-f30-de.zip', '55004.png'));
  assert.deepEqual(await picture('55100.png'), own('images-de.zip', '55100.png'));
  assert.deepEqual(await picture('55920.png'), own('car-f30-de.zip', '55920.png'));
  for (const name of NOFILTER_PACKS) await assert.rejects(fs.access(fake.path(at(name))), name);
  assert.deepEqual(await state(), [false, true]);

  await install(unit, payload);
  assert.equal(String(await kept(FILTER)), '0\n');
  assert.deepEqual(await picture('55005.png'), own('nofilter-f30-de.zip', '55005.png'));
  assert.doesNotMatch(String(await kept('Dpf.xml')), /action="22"/);

  await install(unit, payload, undefined, 4, 'ro', 'f10', null, false);
  assert.deepEqual(await picture('55004.png'), own('nofilter-ro.zip', '55004.png'));

  await install(unit, payload, undefined, 4, 'ro', 'f10', null, true);
  assert.equal(String(await kept(FILTER)), '1\n');
  assert.deepEqual(await kept('Dpf.xml'), payload.files['Dpf.xml']);
  assert.deepEqual(await kept(IMAGES), payload.files['images-ro.zip']);
});
