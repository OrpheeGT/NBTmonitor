// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the car of the welcome page: the codes pick it, the arrows step through them, the stage shows its drawing
const cars = all('[name="car"]');
const chosenCar = () => cars.find(car => car.checked).value;

// the drawing is the one the build puts in the car, so there is no second copy of it to keep
function showCar() {
  const car = cars.find(one => one.checked);
  const { series, name } = car.dataset;
  $('car-picture').src = `../../apps/dpf/panel/renders/cars/${car.value}/car-body.png`;
  $('car-picture').alt = `${series} ${name}`;
  $('car-series').textContent = series;
  $('car-name').textContent = name;
  $('car-code').textContent = car.nextElementSibling.textContent;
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
$('car-back').addEventListener('click', () => stepCar(-1));
$('car-next').addEventListener('click', () => stepCar(1));
showCar();
