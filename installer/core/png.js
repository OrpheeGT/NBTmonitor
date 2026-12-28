// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the palette pictures as the build writes the car's: 8 bits to a pixel, not interlaced
const { crc32, deflateSync, inflateSync } = require('node:zlib');
const { UserError } = require('./errors');

const SIGNATURE = Buffer.from('89504e470d0a1a0a', 'hex');
const unknown = () => new UserError('A picture of the build is not one the setup can draw on.');

function chunks(png) {
  const found = new Map();
  for (let at = SIGNATURE.length; at + 12 <= png.length;) {
    const size = png.readUInt32BE(at);
    const kind = png.toString('latin1', at + 4, at + 8);
    found.set(kind, [...(found.get(kind) ?? []), png.subarray(at + 8, at + 8 + size)]);
    at += 12 + size;
  }
  return found;
}

// what a row's filter expects of a pixel, from those to its left, above and above left
function predicted(filter, left, up, corner) {
  if (filter < 3) return [0, left, up][filter];
  if (filter === 3) return (left + up) >> 1;
  const base = left + up - corner;
  const [a, b, c] = [left, up, corner].map(value => Math.abs(base - value));
  if (a <= b && a <= c) return left;
  return b <= c ? up : corner;
}

// each row starts with the filter it was written with, undone here
function unfiltered(raw, width, height) {
  const pixels = Buffer.alloc(width * height);
  for (let y = 0; y < height; y += 1) {
    const filter = raw[y * (width + 1)];
    if (filter > 4) throw unknown();
    for (let x = 0; x < width; x += 1) {
      const at = y * width + x;
      const left = x ? pixels[at - 1] : 0;
      const up = y ? pixels[at - width] : 0;
      const corner = x && y ? pixels[at - width - 1] : 0;
      pixels[at] = raw[y * (width + 1) + x + 1] + predicted(filter, left, up, corner);
    }
  }
  return pixels;
}

// the size, the colours as [red, green, blue, alpha] and the colour of each pixel
function decode(png) {
  const found = chunks(png);
  const head = found.get('IHDR')?.[0];
  if (!head || head[8] !== 8 || head[9] !== 3 || head[12] !== 0 || !found.has('PLTE')) throw unknown();
  const [width, height] = [head.readUInt32BE(0), head.readUInt32BE(4)];
  const raw = inflateSync(Buffer.concat(found.get('IDAT') ?? []));
  if (raw.length !== (width + 1) * height) throw unknown();
  const colours = found.get('PLTE')[0];
  const alphas = found.get('tRNS')?.[0] ?? Buffer.alloc(0);
  const palette = Array.from({ length: colours.length / 3 },
    (_, n) => [...colours.subarray(3 * n, 3 * n + 3), alphas[n] ?? 255]);
  return { width, height, palette, pixels: unfiltered(raw, width, height) };
}

function chunk(kind, data) {
  const made = Buffer.alloc(12 + data.length);
  made.writeUInt32BE(data.length, 0);
  made.write(kind, 4, 'latin1');
  data.copy(made, 8);
  made.writeUInt32BE(crc32(made.subarray(4, 8 + data.length)), 8 + data.length);
  return made;
}

function encode({ width, height, palette, pixels }) {
  const head = Buffer.alloc(13);
  head.writeUInt32BE(width, 0);
  head.writeUInt32BE(height, 4);
  head.set([8, 3], 8);
  const raw = Buffer.alloc((width + 1) * height);
  for (let y = 0; y < height; y += 1) pixels.copy(raw, y * (width + 1) + 1, y * width, (y + 1) * width);
  return Buffer.concat([SIGNATURE, chunk('IHDR', head),
    chunk('PLTE', Buffer.from(palette.flatMap(colour => colour.slice(0, 3)))),
    chunk('tRNS', Buffer.from(palette.map(colour => colour[3]))),
    chunk('IDAT', deflateSync(raw, { level: 9 })), chunk('IEND', Buffer.alloc(0))]);
}

module.exports = { decode, encode };
