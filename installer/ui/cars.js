// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the car of the welcome page: the codes pick it, the arrows step through them, the stage shows its drawing
const cars = all('[name="car"]');
const chosenCar = () => cars.find(car => car.checked).value;
// the drawing the head unit gets: with the xDrive switch the F10 has one of its own
const drawing = () => chosenCar() === 'f10' && $('xdrive').checked ? 'f10-xdrive' : chosenCar();

// the drawings are those the build puts in the car: the body, and over it the doors and the bonnet, shut
function showCar() {
  const car = cars.find(one => one.checked);
  const { series, name } = car.dataset;
  const drawn = `../../apps/dpf/panel/renders/cars/${drawing()}/car-`;
  $('car-picture').src = drawn + 'body.png';
  for (const part of all('[data-part]')) part.src = `${drawn}${part.dataset.part}-0.png`;
  $('car-picture').alt = `${series} ${name}`;
  $('car-series').textContent = series;
  $('car-name').textContent = name;
  $('car-code').textContent = car.nextElementSibling.textContent;
  document.dispatchEvent(new Event('car'));
}

function pickCar(code) {
  cars.find(car => car.value === code).checked = true;
  showCar();
}

function stepCar(by) {
  const at = cars.findIndex(car => car.checked);
  pickCar(cars[(at + by + cars.length) % cars.length].value);
}

$('car').addEventListener('change', showCar);
$('xdrive').addEventListener('change', showCar);
$('car-back').addEventListener('click', () => stepCar(-1));
$('car-next').addEventListener('click', () => stepCar(1));
showCar();
