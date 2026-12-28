// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the plate on the car in the images that go on the head unit, and the lines that keep it there
const { deflateRawSync, inflateRawSync } = require('node:zlib');
const { UserError } = require('./errors');
const plate = require('./plate');
const png = require('./png');
const { rewritten } = require('./zip');

// the welcome page's car with its lights off and on. no part that moves lies over the number
const BACKDROPS = ['55004.png', '55005.png'];
// the most iDrive takes of one archive of images, and the colours a plate adds to a picture's palette
const LIMIT = 900_000;
const COLOURS = 64;

// what was asked for, checked: nothing, or the text and the letters as the window drew them
function checked(input) {
  if (!input) return null;
  const text = plate.cleaned(input.text ?? '').trim();
  const mask = Buffer.from(input.mask ?? []);
  if (!text || mask.length !== plate.WIDTH * plate.HEIGHT) {
    throw new UserError('The number or name could not be read.');
  }
  return { text, mask };
}

const written = kept => Buffer.from(kept ? `${kept.text}\n${deflateRawSync(kept.mask).toString('base64')}\n` : '\n');

// what a head unit keeps: nothing when it has no plate or the lines are not ones this setup wrote
function read(data) {
  const [text, packed] = (data?.toString('utf8') ?? '').split('\n');
  if (!text || !packed) return null;
  try {
    const mask = inflateRawSync(Buffer.from(packed, 'base64'), { maxOutputLength: plate.WIDTH * plate.HEIGHT });
    return checked({ text, mask });
  } catch {
    return null;
  }
}

// one colour over another, both [red, green, blue, alpha]
function over(top, ground) {
  const front = top[3] / 255;
  const back = ground[3] / 255 * (1 - front);
  const alpha = front + back;
  return [...[0, 1, 2].map(n => Math.round((top[n] * front + ground[n] * back) / alpha)), Math.round(alpha * 255)];
}

// the channel in which the colours of a box differ most, and by how much
function spread(box) {
  const ranges = [0, 1, 2, 3].map(channel => {
    const values = box.map(one => one.colour[channel]);
    return Math.max(...values) - Math.min(...values);
  });
  const range = Math.max(...ranges);
  return { range, channel: ranges.indexOf(range) };
}

// at most `count` colours that stand for all of these, and which of them stands for each
function reduced(colours, count) {
  const boxes = [colours.map((colour, at) => ({ colour, at }))];
  while (boxes.length < count) {
    const spreads = boxes.map(spread);
    const widest = spreads.reduce((best, one, n) => one.range > spreads[best].range ? n : best, 0);
    const { range, channel } = spreads[widest];
    if (!range) break;
    boxes[widest].sort((a, b) => a.colour[channel] - b.colour[channel]);
    boxes.push(boxes[widest].splice(boxes[widest].length >> 1));
  }
  const index = new Array(colours.length);
  const palette = boxes.map((box, n) => {
    for (const one of box) index[one.at] = n;
    return [0, 1, 2, 3].map(channel => Math.round(box.reduce((sum, one) => sum + one.colour[channel], 0) / box.length));
  });
  return { palette, index };
}

// one picture with the laid plate on it, its colours added to the palette
function pressed(data, layer, { x, y, width, height }) {
  const picture = png.decode(data);
  const spots = [];
  const colours = [];
  for (let n = 0; n < width * height; n += 1) {
    if (!layer[4 * n + 3]) continue;
    const spot = (y + Math.floor(n / width)) * picture.width + x + n % width;
    spots.push(spot);
    colours.push(over(layer.subarray(4 * n, 4 * n + 4), picture.palette[picture.pixels[spot]]));
  }
  const free = picture.palette.length;
  const { palette, index } = reduced(colours, Math.min(COLOURS, 256 - free));
  spots.forEach((spot, n) => { picture.pixels[spot] = free + index[n]; });
  picture.palette.push(...palette);
  return png.encode(picture);
}

// the images with the plate on the car of the welcome page
function stamped(images, car, mask) {
  const layer = plate.laid(plate.face(mask), car, 1);
  const made = rewritten(images, BACKDROPS, data => pressed(data, layer, plate.bounds(car)));
  if (made.length >= LIMIT) throw new UserError('The images with the number are too large for the head unit.');
  return made;
}

module.exports = { checked, written, read, stamped };
