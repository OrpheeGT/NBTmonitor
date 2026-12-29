// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// a pretend head unit in a temporary folder that runs the installer's commands with a real shell, and a pretend build
const { spawn } = require('node:child_process');
const { createHash } = require('node:crypto');
const fs = require('node:fs/promises');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { crc32, deflateRawSync } = require('node:zlib');
const { BUILT, FRAMEWORK, FRAMEWORK_FOLDER, LIBRARY } = require('../core/app');
const { encode } = require('../core/png');

// a 32-bit x86 library that offers and needs the given names
function elf(offers = [], needs = []) {
  const names = [Buffer.alloc(1)];
  const symbols = [Buffer.alloc(16)];
  let at = 1;
  for (const [section, list] of [[1, offers], [0, needs]]) {
    for (const name of list) {
      const symbol = Buffer.alloc(16);
      symbol.writeUInt32LE(at, 0);
      symbol[12] = 0x12;
      symbol.writeUInt16LE(section, 14);
      symbols.push(symbol);
      names.push(Buffer.from(name + '\0'));
      at += name.length + 1;
    }
  }
  const table = Buffer.concat(symbols);
  const strings = Buffer.concat(names);
  const header = Buffer.alloc(52);
  header.write('\x7fELF\x01\x01\x01', 'latin1');
  header.writeUInt32LE(52 + table.length + strings.length, 32);
  header.writeUInt16LE(40, 46);
  header.writeUInt16LE(3, 48);
  const sections = Buffer.alloc(120);
  [[11, 52, table.length, 2], [3, 52 + table.length, strings.length, 0]].forEach((values, index) => {
    [4, 16, 20, 24].forEach((field, n) => sections.writeUInt32LE(values[n], 40 * (index + 1) + field));
  });
  return Buffer.concat([header, table, strings, sections]);
}

// an archive of the given entries, written the way the build writes one
function zip(files) {
  const parts = [];
  const list = [];
  let offset = 0;
  for (const [name, text] of Object.entries(files)) {
    const data = deflateRawSync(text);
    const local = Buffer.alloc(30);
    local.writeUInt32LE(0x04034b50, 0);
    local.writeUInt16LE(20, 4);
    local.writeUInt16LE(8, 8);
    local.writeUInt32LE(crc32(text), 14);
    local.writeUInt32LE(data.length, 18);
    local.writeUInt32LE(Buffer.byteLength(text), 22);
    local.writeUInt16LE(name.length, 26);
    const central = Buffer.alloc(46);
    central.writeUInt32LE(0x02014b50, 0);
    central.writeUInt16LE(20, 4);
    local.copy(central, 6, 4, 28);
    central.writeUInt32LE(offset, 42);
    parts.push(local, Buffer.from(name), data);
    list.push(central, Buffer.from(name));
    offset += local.length + name.length + data.length;
  }
  const directory = Buffer.concat(list);
  const end = Buffer.alloc(22);
  end.writeUInt32LE(0x06054b50, 0);
  end.writeUInt16LE(list.length / 2, 8);
  end.writeUInt16LE(list.length / 2, 10);
  end.writeUInt32LE(directory.length, 12);
  end.writeUInt32LE(offset, 16);
  return Buffer.concat([...parts, directory, end]);
}

// a palette picture of the welcome page's size, all of it in one colour that tells whose it is
function picture(made) {
  const colour = [...createHash('sha256').update(made).digest().subarray(0, 3), 255];
  return encode({ width: 1024, height: 374, palette: [colour], pixels: Buffer.alloc(1024 * 374) });
}

// the images of a language hold a car and something else, a car's pack holds its own car and one part more, a pack
// for a car without its filter only the car. the car is two pictures, with its lights off and on
function images(name, stamp) {
  const made = `${name} of build ${stamp}\n`.repeat(40);
  const car = { '55004.png': picture(made), '55005.png': picture('lit ' + made) };
  if (name.startsWith('nofilter-')) return zip(car);
  if (name.startsWith('n57-')) return zip({ '55400.png': made, '55401.png': 'split ' + made, '55415.png': made });
  if (name.startsWith('n47-')) return zip({ '55400.png': made, '55401.png': 'split ' + made });
  if (name.startsWith('car-')) return zip({ ...car, '55920.png': made });
  return zip({ ...car, '55006.png': picture('split ' + made), '55100.png': 'digits ' + made });
}

// the check of NBTxDrive as a script that says what it found about the car, nothing for an empty verdict
function carCheck(verdict, stamp) {
  const said = verdict ? `echo 'XDRIVE STATUS ${verdict}'\n` : '';
  return Buffer.from(`#!/bin/sh\n# build ${stamp}\n${said}`);
}

// the panel of the xDrive switch: a small picture of one colour of its own
function panel() {
  return encode({ width: 40, height: 20, palette: [[1, 2, 3, 255]], pixels: Buffer.alloc(40 * 20) });
}

// the page's description with three buttons of its toolbar, the second one for the filter's page
function description(stamp) {
  const buttons = [21, 22, 23].map(action => `          <button action="${action}" imageModel="9"/>\n`);
  return Buffer.from(`<toolbarComponents>\n${buttons.join('')}</toolbarComponents>\n<!-- ${stamp} -->\n`);
}

async function fakeBuild(folder, { stamp = 'one', verdict = 'Verified' } = {}) {
  await fs.mkdir(folder, { recursive: true });
  const sums = {};
  for (const name of [...BUILT, 'symbols.txt']) {
    let data = Buffer.from(`${name} of build ${stamp}\n`.repeat(40));
    if (/^(images|car|nofilter|n57|n47)-.*\.zip$/.test(name)) data = images(name, stamp);
    if (name === 'Dpf.xml') data = description(stamp);
    if (name === 'nbt_xdrive_check') data = carCheck(verdict, stamp);
    if (/^xdrive-[a-z]{2}\.zip$/.test(name)) {
      data = zip({ '55050.png': `button of build ${stamp}`, '55980.png': 'blank', '55981.png': 'blank' });
    }
    if (name.startsWith('drive-')) data = zip({ '55980.png': 'drivetrain', '55981.png': 'drivetrain' });
    if (name.startsWith('xdrive-panel-')) data = panel();
    if (name === LIBRARY) data = elf(['pluginAppInfo'], ['app_call', 'core_call', 'memcpy']);
    if (name === 'symbols.txt') data = Buffer.from('libAppFramework.A.so app_call\n' +
      'libCoreFramework.A.so core_call\nlibc.so.3 memcpy\n');
    await fs.writeFile(join(folder, name), data);
    sums[name] = createHash('sha256').update(data).digest('hex');
  }
  const list = { version: '1.0.0', built: '2000-01-01T00:00:00Z', files: sums };
  await fs.writeFile(join(folder, 'payload.json'), JSON.stringify(list));
}

const PREFIXES = ['/var/opt/hmi', '/fs/ram3', FRAMEWORK_FOLDER.slice(0, -1)];

class FakeUnit {
  constructor(root) {
    this.root = root;
    this.commands = [];
    this.localAddress = '169.254.1.1';
    this.failAfter = Infinity;
  }

  static async create(exports = [['app_call'], ['core_call']]) {
    const unit = new FakeUnit(await fs.mkdtemp(join(tmpdir(), 'unit-')));
    await fs.mkdir(unit.path('/var/opt/hmi/data/rw/Plugins'), { recursive: true });
    await fs.mkdir(unit.path('/fs/ram3'), { recursive: true });
    await fs.mkdir(unit.path(FRAMEWORK_FOLDER), { recursive: true });
    for (const [index, name] of FRAMEWORK.entries()) {
      await fs.writeFile(unit.path(FRAMEWORK_FOLDER + name), elf(exports[index]));
    }
    return unit;
  }

  path(path) {
    return this.root + path;
  }

  // a restart empties the RAM disk
  async restart() {
    await fs.rm(this.path('/fs/ram3'), { recursive: true, force: true });
    await fs.mkdir(this.path('/fs/ram3'), { recursive: true });
  }

  run(command, { input = Buffer.alloc(0) } = {}) {
    this.commands.push(command);
    if (this.commands.length > this.failAfter) {
      return Promise.reject(Object.assign(new Error('the cable was pulled'), { lost: true }));
    }
    let local = command;
    for (const prefix of PREFIXES) local = local.replaceAll("'" + prefix, "'" + this.root + prefix);
    return new Promise((resolve, reject) => {
      const shell = spawn('sh', ['-c', local]);
      const out = [];
      const err = [];
      shell.stdout.on('data', chunk => out.push(chunk));
      shell.stderr.on('data', chunk => err.push(chunk));
      shell.on('error', reject);
      shell.on('close', code => resolve({ code, out: Buffer.concat(out), err: Buffer.concat(err) }));
      shell.stdin.on('error', () => {});
      shell.stdin.end(input);
    });
  }

  close() {}
}

module.exports = { elf, zip, fakeBuild, FakeUnit };
