// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// one image archive laid over another: the chosen car's pictures over those of its language
const { UserError } = require('./errors');

const CENTRAL_BYTES = 46;
const END_BYTES = 22;

// an archive as the build writes it: no comment, each size in its header
function entries(zip) {
  const end = zip.length - END_BYTES;
  if (end < 0 || zip.readUInt32LE(end) !== 0x06054b50) throw new UserError('An image archive of the build is damaged.');
  const found = new Map();
  let at = zip.readUInt32LE(end + 16);
  for (let left = zip.readUInt16LE(end + 10); left > 0; left -= 1) {
    const length = zip.readUInt16LE(at + 28);
    const name = zip.toString('latin1', at + CENTRAL_BYTES, at + CENTRAL_BYTES + length);
    const local = zip.readUInt32LE(at + 42);
    const start = local + 30 + zip.readUInt16LE(local + 26) + zip.readUInt16LE(local + 28);
    const data = zip.subarray(start, start + zip.readUInt32LE(at + 20));
    found.set(name, { record: zip.subarray(at, at + CENTRAL_BYTES), data });
    at += CENTRAL_BYTES + length + zip.readUInt16LE(at + 30) + zip.readUInt16LE(at + 32);
  }
  return found;
}

// the entries as they are, still packed, under new headers without extra fields
function archive(found) {
  const files = [];
  const list = [];
  let offset = 0;
  for (const [name, { record, data }] of found) {
    const word = Buffer.from(name, 'latin1');
    const local = Buffer.alloc(30);
    local.writeUInt32LE(0x04034b50, 0);
    record.copy(local, 4, 6, 28);
    local.writeUInt16LE(word.length, 26);
    const central = Buffer.from(record);
    central.writeUInt32LE(0, 30); // no extra field and no comment
    central.writeUInt32LE(offset, 42);
    files.push(local, word, data);
    list.push(central, word);
    offset += local.length + word.length + data.length;
  }
  const directory = Buffer.concat(list);
  const end = Buffer.alloc(END_BYTES);
  end.writeUInt32LE(0x06054b50, 0);
  end.writeUInt16LE(found.size, 8);
  end.writeUInt16LE(found.size, 10);
  end.writeUInt32LE(directory.length, 12);
  end.writeUInt32LE(offset, 16);
  return Buffer.concat([...files, directory, end]);
}

// base with the files of over in place of its own of the same name
function laidOver(base, over) {
  return archive(new Map([...entries(base), ...entries(over)]));
}

module.exports = { laidOver, entries };
