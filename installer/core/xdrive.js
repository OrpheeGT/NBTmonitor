// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the xDrive switch on the head unit: the car checked first, and its button and panel put on the images
const { XDRIVE_PROGRAMS } = require('./app');
const { UserError } = require('./errors');
const png = require('./png');
const { laidOver, rewritten } = require('./zip');

// the welcome page's backdrops: lamps off, lamps on, split screen
const BACKDROPS = ['55004.png', '55005.png', '55006.png'];
// the most iDrive takes of one archive of images
const LIMIT = 900_000;
// the backdrops' headline reaches past the panel, above the car
const HEADLINE = { width: 448, height: 48 };
const CLEAR = [0, 0, 0, 0];
const CHECK_FOLDER = '/fs/ram3/nbtmonitor-xdrive';
const LIBRARIES = 'LD_LIBRARY_PATH=/opt/sys/lib:/lib:/usr/lib';

// NBTxDrive's own check, which only reads: the switch goes on a car it knows and on no other
async function checkCar(unit, program) {
  const name = XDRIVE_PROGRAMS[0];
  await unit.run(`mkdir -p '${CHECK_FOLDER}'`);
  await unit.write(`${CHECK_FOLDER}/${name}`, program, '0755');
  const { out } = await unit.session.run(`cd '${CHECK_FOLDER}' && ${LIBRARIES} ./${name}`, { seconds: 60 });
  await unit.remove(`${CHECK_FOLDER}/${name}`);
  const status = /^XDRIVE STATUS ([^\r\n]+)/m.exec(out.toString('latin1'))?.[1];
  if (status === 'Verified') return;
  const why = status ? `This car did not pass the xDrive check (${status}).` :
    'The xDrive check could not reach the car. Is the ignition on?';
  throw new UserError(why + ' Nothing was copied. Untick xDrive to install without the switch.');
}

// a backdrop with the panel in place of its words, in the colours that are still seen
function pasted(data, panel) {
  const picture = png.decode(data);
  const palette = [];
  const known = new Map();
  const colour = value => {
    const key = value.join();
    if (!known.has(key)) known.set(key, palette.push(value) - 1);
    return known.get(key);
  };
  const pixels = Buffer.alloc(picture.pixels.length);
  for (let at = 0; at < pixels.length; at += 1) {
    const x = at % picture.width;
    const y = Math.floor(at / picture.width);
    if (x < panel.width && y < panel.height) pixels[at] = colour(panel.palette[panel.pixels[y * panel.width + x]]);
    else if (x < HEADLINE.width && y < HEADLINE.height) pixels[at] = colour(CLEAR);
    else pixels[at] = colour(picture.palette[picture.pixels[at]]);
  }
  if (palette.length > 256) throw new UserError('A picture with the xDrive switch has too many colours.');
  return png.encode({ width: picture.width, height: picture.height, palette, pixels });
}

// the images with the switch's pictures among them and its panel over the words of the backdrops, in one language.
// a car with a drawing of its front axle gets it in place of the blank picture
function switched(images, files, language, car) {
  const panel = png.decode(files[`xdrive-panel-${language}.png`]);
  let laid = laidOver(images, files[`xdrive-${language}.zip`]);
  if (files[`drive-${car}.zip`]) laid = laidOver(laid, files[`drive-${car}.zip`]);
  const made = rewritten(laid, BACKDROPS, data => pasted(data, panel));
  if (made.length >= LIMIT) throw new UserError('The images with the xDrive switch are too large for the head unit.');
  return made;
}

module.exports = { checkCar, switched };
