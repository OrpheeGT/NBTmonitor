// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// what a car without its particulate filter gets: no button for the filter's page, none to try its popup
// and no word of it
const { CARS } = require('./app');
const { UserError } = require('./errors');
const { laidOver } = require('./zip');

// the toolbar button of the filter's page and the settings button that tries the regeneration popup, each on a
// line of its own in the description
const BUTTONS = [/^[ \t]*<button action="22"[^>]*\/>\r?\n/m, /^[ \t]*<button [^>]*action="955"[^>]*\/>\r?\n/m];

function withoutButton(description) {
  let text = description.toString('utf8');
  for (const button of BUTTONS) {
    if (!button.test(text)) throw new UserError('The page description has no button for the DPF page.');
    text = text.replace(button, '');
  }
  return Buffer.from(text);
}

// the images with the welcome pictures of this car and language that do not name the filter
function withoutWords(files, images, language, car) {
  const plain = laidOver(images, files[`nofilter-${language}.zip`]);
  return car === CARS[0] ? plain : laidOver(plain, files[`nofilter-${car}-${language}.zip`]);
}

module.exports = { withoutButton, withoutWords };
