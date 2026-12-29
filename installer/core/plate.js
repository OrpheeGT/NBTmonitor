// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the plate with a person's number or name on the car of the welcome page. the window draws its preview with this
// file too, so that what it shows is what goes on the head unit
{
  // where a number belongs on each car's front, on the welcome page: top left, top right, bottom right, bottom left
  const HOLDERS = {
    f10: [[450.4, 199.4], [483.3, 216.4], [484.2, 228.9], [450.8, 211.1]],
    'f10-xdrive': [[466.2, 211.1], [501.9, 229.9], [502.4, 242.2], [467.1, 222.7]],
    f11: [[478.4, 229.0], [512.1, 243.0], [513.0, 254.6], [479.1, 239.2]],
    f15: [[478.6, 230.0], [514.7, 244.2], [515.5, 255.3], [479.4, 240.8]],
    f20: [[485.6, 230.0], [516.2, 245.2], [516.5, 256.4], [485.9, 240.2]],
    f21: [[487.4, 231.9], [521.6, 248.3], [522.4, 258.9], [487.6, 242.3]],
    f22: [[468.0, 231.9], [509.1, 249.6], [509.7, 262.0], [468.6, 244.3]],
    f23: [[468.9, 231.6], [508.4, 250.0], [509.1, 262.6], [469.3, 244.8]],
    f25: [[481.6, 230.6], [515.1, 244.9], [515.6, 255.6], [481.9, 240.6]],
    f30: [[473.3, 232.0], [510.6, 249.0], [511.3, 260.6], [473.4, 241.0]],
    f31: [[476.4, 230.4], [510.7, 246.6], [511.2, 258.9], [476.7, 241.4]],
    f32: [[461.0, 229.7], [502.5, 246.8], [502.5, 260.3], [461.4, 242.3]],
    f34: [[481.8, 236.5], [512.9, 253.7], [513.7, 263.7], [482.5, 246.5]],
    f36: [[486.7, 237.4], [523.0, 253.4], [522.8, 265.3], [487.3, 248.1]],
    m3: [[473.0, 231.0], [508.0, 246.5], [508.0, 257.0], [473.0, 241.5]],
    m4: [[478.0, 231.2], [512.5, 245.5], [512.5, 256.5], [478.0, 242.2]],
  };
  // the flat plate before it is laid on a car
  const WIDTH = 440;
  const HEIGHT = 120;
  const LONGEST = 10;
  // a plate lies a little over its frame, across and down
  const GROWN = [1.06, 1.08];
  const ROUND = 16;
  const EDGE = 7;
  const STRIP = 41;
  const SAMPLES = 6;
  const RIM = [40, 72, 84];
  const BLUE = [24, 74, 168];
  const LEFT = [236, 242, 245];
  const RIGHT = [196, 214, 222];
  const INK = [8, 16, 24];

  const KEPT_OUT = /[^A-Z0-9ĂÂÎȘȚÄÖÜÉÈÀÇ .-]/g;

  const cleaned = text => String(text).toUpperCase().replace(KEPT_OUT, '').slice(0, LONGEST);

  // how far inside the rounded outline a point is, negative outside
  const depth = (x, y) => {
    const across = Math.max(ROUND - x, x - (WIDTH - ROUND), 0);
    const down = Math.max(ROUND - y, y - (HEIGHT - ROUND), 0);
    if (across && down) return ROUND - Math.hypot(across, down);
    return Math.min(x, WIDTH - x, y, HEIGHT - y);
  };

  // the colour at a point of the flat plate, with this much of it covered by a letter
  const colour = (x, y, ink) => {
    if (depth(x, y) < EDGE) return RIM;
    if (x < STRIP) return BLUE;
    return LEFT.map((value, n) => {
      const ground = value + (RIGHT[n] - value) * x / WIDTH;
      return ground + (INK[n] - ground) * ink;
    });
  };

  // the flat plate, RGBA; the mask says how much of each pixel the letters cover
  const face = mask => {
    const data = new Uint8ClampedArray(WIDTH * HEIGHT * 4);
    for (let at = 0; at < WIDTH * HEIGHT; at += 1) {
      const [x, y] = [at % WIDTH + 0.5, Math.floor(at / WIDTH) + 0.5];
      const inside = Math.max(0, Math.min(1, depth(x, y) + 0.5));
      data.set([...colour(x, y, mask[at] / 255), 247 * inside], at * 4);
    }
    return data;
  };

  const corners = car => {
    const frame = HOLDERS[car];
    const middle = [0, 1].map(axis => frame.reduce((sum, point) => sum + point[axis], 0) / 4);
    return frame.map(point => point.map((value, axis) => middle[axis] + (value - middle[axis]) * GROWN[axis]));
  };

  // the whole pixels of the page that the plate of a car reaches
  const bounds = car => {
    const [across, down] = [0, 1].map(axis => corners(car).map(point => point[axis]));
    const x = Math.floor(Math.min(...across));
    const y = Math.floor(Math.min(...down));
    return { x, y, width: Math.ceil(Math.max(...across)) - x, height: Math.ceil(Math.max(...down)) - y };
  };

  // the unknowns of linear equations, each row its factors and then its value
  const solved = rows => {
    for (let col = 0; col < rows.length; col += 1) {
      let best = col;
      for (let row = col + 1; row < rows.length; row += 1) {
        if (Math.abs(rows[row][col]) > Math.abs(rows[best][col])) best = row;
      }
      [rows[col], rows[best]] = [rows[best], rows[col]];
      for (let row = 0; row < rows.length; row += 1) {
        const factor = row === col ? 0 : rows[row][col] / rows[col][col];
        rows[row] = rows[row].map((value, n) => value - factor * rows[col][n]);
      }
    }
    return rows.map((row, n) => row[rows.length] / row[n]);
  };

  // takes a point of the page to the point of the flat plate that lies there, seen in perspective
  const flattening = car => {
    const flat = [[0, 0], [WIDTH, 0], [WIDTH, HEIGHT], [0, HEIGHT]];
    const rows = corners(car).flatMap(([x, y], n) => {
      const [u, v] = flat[n];
      return [[x, y, 1, 0, 0, 0, -u * x, -u * y, u], [0, 0, 0, x, y, 1, -v * x, -v * y, v]];
    });
    const [a, b, c, d, e, f, g, h] = solved(rows);
    return (x, y) => {
      const w = g * x + h * y + 1;
      return [(a * x + b * y + c) / w, (d * x + e * y + f) / w];
    };
  };

  // one pixel of the laid plate: the average of what lies under a grid of points in it
  const sampled = (plate, back, left, top, size) => {
    const sum = [0, 0, 0, 0];
    for (let n = 0; n < SAMPLES * SAMPLES; n += 1) {
      const across = (n % SAMPLES + 0.5) / SAMPLES;
      const down = (Math.floor(n / SAMPLES) + 0.5) / SAMPLES;
      const [u, v] = back(left + across * size, top + down * size);
      if (u < 0 || v < 0 || u >= WIDTH || v >= HEIGHT) continue;
      const at = (Math.floor(v) * WIDTH + Math.floor(u)) * 4;
      for (let channel = 0; channel < 3; channel += 1) sum[channel] += plate[at + channel] * plate[at + 3];
      sum[3] += plate[at + 3];
    }
    if (!sum[3]) return [0, 0, 0, 0];
    return [sum[0] / sum[3], sum[1] / sum[3], sum[2] / sum[3], sum[3] / (SAMPLES * SAMPLES)];
  };

  // the plate as it lies on a car: RGBA of its bounds, with `scale` pixels to each of the page
  const laid = (plate, car, scale) => {
    const { x, y, width, height } = bounds(car);
    const back = flattening(car);
    const data = new Uint8ClampedArray(width * scale * height * scale * 4);
    for (let n = 0; n < data.length / 4; n += 1) {
      const [col, row] = [n % (width * scale), Math.floor(n / (width * scale))];
      data.set(sampled(plate, back, x + col / scale, y + row / scale, 1 / scale), n * 4);
    }
    return data;
  };

  const api = { WIDTH, HEIGHT, LONGEST, CARS: Object.keys(HOLDERS), cleaned, face, bounds, laid };
  if (typeof module === 'object') module.exports = api;
  else window.numberPlate = api;
}
