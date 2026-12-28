// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the number or name on the car: typed here, shown on the stage and beside it, and sent with the install
const field = $('number');
const wantsNumber = () => document.querySelector('[name="numbered"]:checked').value === 'yes';
const typed = () => numberPlate.cleaned(field.value).trim();
// pixels of the preview to each of the welcome page's
const FINE = 4;

// the letters drawn with the pages' own font, as large as the plate takes them: how much of each pixel they cover
function letters(text) {
  const canvas = document.createElement('canvas');
  const { WIDTH, HEIGHT } = numberPlate;
  canvas.width = WIDTH;
  canvas.height = HEIGHT;
  const draw = canvas.getContext('2d', { willReadFrequently: true });
  let size = 122;
  do {
    draw.font = `700 ${size}px Saira`;
    size -= 2;
  } while (draw.measureText(text).width > WIDTH - 84);
  const { actualBoundingBoxAscent: up, actualBoundingBoxDescent: down } = draw.measureText(text);
  draw.textAlign = 'center';
  draw.fillStyle = '#fff';
  draw.fillText(text, (46 + WIDTH) / 2, (HEIGHT + up - down) / 2);
  const pixels = draw.getImageData(0, 0, WIDTH, HEIGHT).data;
  return Uint8Array.from({ length: WIDTH * HEIGHT }, (_, n) => pixels[4 * n + 3]);
}

function paint(canvas, data, width, height) {
  canvas.width = width;
  canvas.height = height;
  canvas.getContext('2d').putImageData(new ImageData(data, width, height), 0, 0);
}

// the plate is laid on the car's drawing by the same code that lays it on the images of the head unit
function showNumber() {
  const text = wantsNumber() ? typed() : '';
  field.disabled = !wantsNumber();
  $('car-plate').hidden = $('car-plate-large').hidden = !text;
  if (!text) return;
  const flat = numberPlate.face(letters(text));
  paint($('car-plate-large'), flat, numberPlate.WIDTH, numberPlate.HEIGHT);
  const car = chosenCar();
  const { x, y, width, height } = numberPlate.bounds(car);
  paint($('car-plate'), numberPlate.laid(flat, car, FINE), width * FINE, height * FINE);
  Object.assign($('car-plate').style, { left: `${x / 10.24}%`, top: `${y / 3.74}%`, width: `${width / 10.24}%`,
    height: `${height / 3.74}%` });
}

// what goes with the install: nothing without a number, and undefined while one is asked for but not typed
function chosenNumber() {
  if (!wantsNumber()) return null;
  const text = typed();
  return text ? { text, mask: letters(text) } : undefined;
}

// what the head unit has: a plate of no characters is none, and what was typed stays
function pickNumber(text) {
  document.querySelector(`[name="numbered"][value="${text ? 'yes' : 'no'}"]`).checked = true;
  if (text) field.value = text;
  showNumber();
}

field.addEventListener('input', () => {
  const clean = numberPlate.cleaned(field.value);
  if (clean !== field.value) field.value = clean;
  say('');
  showNumber();
});
$('numbered').addEventListener('change', () => {
  say('');
  showNumber();
  if (wantsNumber()) field.focus();
});
document.addEventListener('car', showNumber);
document.fonts.load('700 100px Saira').then(showNumber);
showNumber();
