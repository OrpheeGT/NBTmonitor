// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the number or name on the car: where it is drawn, that the head unit keeps it, and what is refused
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const { join } = require('node:path');
const test = require('node:test');
const { deflateSync, inflateRawSync } = require('node:zlib');
const { at, CARS, SWITCH_DRAWINGS, IMAGES, PLATE } = require('../core/app');
const { install } = require('../core/install');
const { loadPayload, filesFor } = require('../core/payload');
const plate = require('../core/plate');
const png = require('../core/png');
const { checked, read, written } = require('../core/stamp');
const { status } = require('../core/status');
const { Unit } = require('../core/unit');
const { entries } = require('../core/zip');
const { fakeBuild, FakeUnit } = require('./helpers');

// letters that cover a band of the plate
const mask = Buffer.alloc(plate.WIDTH * plate.HEIGHT);
mask.fill(255, plate.WIDTH * 40, plate.WIDTH * 80);
const number = { text: 'HUCRAFT', mask };

async function setup() {
  const fake = await FakeUnit.create();
  const folder = join(fake.root, 'build');
  await fakeBuild(folder);
  return { fake, unit: new Unit(fake), payload: await loadPayload(folder) };
}
// an entry's picture; unpacking it checks that the archive holds it whole
const pictureOf = (zip, name) => png.decode(inflateRawSync(entries(zip).get(name).data));
const colourAt = (picture, x, y) => picture.palette[picture.pixels[y * picture.width + x]];

test('the number lies on the car of the welcome page, lights off and on, and nowhere else', async () => {
  const { payload } = await setup();
  const plain = filesFor(payload, 4, 'ro', 'f30')[IMAGES];
  const made = filesFor(payload, 4, 'ro', 'f30', number)[IMAGES];
  const { x, y, width, height } = plate.bounds('f30');
  for (const name of ['55004.png', '55005.png']) {
    const [before, after] = [pictureOf(plain, name), pictureOf(made, name)];
    let changed = 0;
    for (let spot = 0; spot < after.pixels.length; spot += 1) {
      const [col, row] = [spot % after.width, Math.floor(spot / after.width)];
      if (String(after.palette[after.pixels[spot]]) === String(before.palette[before.pixels[spot]])) continue;
      assert.ok(col >= x && col < x + width && row >= y && row < y + height, `${name} ${col} ${row}`);
      changed += 1;
    }
    assert.ok(changed > 300, name + ' ' + changed);
    // the middle of the plate is a letter, dark on it
    assert.ok(colourAt(after, x + width / 2 | 0, y + height / 2 | 0).slice(0, 3).every(value => value < 90), name);
  }
  assert.deepEqual(entries(made).get('55100.png').data, entries(plain).get('55100.png').data);
});

test('a number is kept on the head unit until another or none is asked for', async () => {
  const { fake, unit, payload } = await setup();
  const kept = name => fs.readFile(fake.path(at(name)));
  const set = () => status(unit, payload).then(now => [now.plate, now.current]);
  assert.equal((await status(unit, payload)).plate, null);
  await install(unit, payload, undefined, 4, 'en', 'f10', number);
  assert.deepEqual(await kept(IMAGES), filesFor(payload, 4, 'en', 'f10', number)[IMAGES]);
  assert.deepEqual(await set(), ['HUCRAFT', true]);
  await install(unit, payload, undefined, 6, 'ro', 'f15');
  assert.deepEqual(await kept(IMAGES), filesFor(payload, 6, 'ro', 'f15', number)[IMAGES]);
  assert.deepEqual(await set(), ['HUCRAFT', true]);
  await install(unit, payload, undefined, 4, 'en', 'f10', null);
  assert.deepEqual(await kept(IMAGES), payload.files['images-en.zip']);
  assert.equal(String(await kept(PLATE)), '\n');
  assert.deepEqual(await set(), ['', true]);
  // lines this setup did not write are no number
  await fs.writeFile(fake.path(at(PLATE)), 'B1\nnot the letters\n');
  assert.equal((await status(unit, payload)).plate, '');
});

test('the text is cut to what a plate takes, and letters of another size are refused', () => {
  assert.equal(plate.cleaned('  b 123 abc!<>'), '  B 123 AB');
  assert.equal(checked({ text: ' ștefan_ ', mask }).text, 'ȘTEFAN');
  assert.equal(checked(null), null);
  assert.throws(() => checked({ text: 'AB', mask: Buffer.alloc(3) }), /could not be read/);
  assert.throws(() => checked({ text: '!!', mask }), /could not be read/);
  assert.deepEqual(read(written(number)), number);
  assert.equal(read(written(null)), null);
});

test('every car has a place for its number, inside the part of the page the window shows', () => {
  const drawn = [...CARS, ...SWITCH_DRAWINGS];
  assert.deepEqual([...plate.CARS].sort(), [...drawn].sort());
  for (const car of drawn) {
    const { x, y, width, height } = plate.bounds(car);
    assert.ok(x > 424 && y > 14 && x + width < 930 && y + height < 304 && width > 30 && height > 20, car);
  }
});

test('a picture is read back whatever filter its rows were written with', () => {
  const picture = { width: 3, height: 5, palette: [[1, 2, 3, 255]], pixels: Buffer.alloc(15) };
  const made = png.encode(picture);
  const wanted = [5, 9, 12, 7, 200, 3, 1, 90, 255, 4, 4, 8, 60, 61, 62];
  // rows filtered none, left, up, average and nearest, by hand
  const filtered = [0, 5, 9, 12, 1, 7, 193, 59, 2, 250, 146, 252, 3, 4, 213, 135, 4, 56, 1, 1];
  const start = made.indexOf('IDAT') - 4;
  const end = start + 12 + made.readUInt32BE(start);
  const data = deflateSync(Buffer.from(filtered));
  const header = Buffer.alloc(8);
  header.writeUInt32BE(data.length, 0);
  header.write('IDAT', 4, 'latin1');
  const forged = Buffer.concat([made.subarray(0, start), header, data, Buffer.alloc(4), made.subarray(end)]);
  assert.deepEqual([...png.decode(forged).pixels], wanted);
});
