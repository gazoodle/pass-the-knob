// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

// Each burst gives the pause before it and its length (ms), pitches (Hz),
// roughness and optional changes in volume, breath and wetness.
export const farts = [
  [[0, 680, [78, 113, 94, 69, 51, 35], 0.33, { breath: 0.03 }]], // The Usual
  // Squeaky Chair
  [
    [0, 370, [109, 181, 320, 959, 1240, 1360, 1294, 1120, 880], 0.05, { level: [0.3, 0.78, 0.52, 0.12] }],
    [115, 116, [975, 1610, 1350], 0.07, { level: [0.6, 0.25] }],
  ],
  [[0, 1410, [54, 40, 42, 36, 30, 26, 16, 8], 0.48, { level: [0.6, 1, 0.84, 0.18] }]], // Loose Floorboard
  // Three-Point Turn
  [
    [0, 95, [99, 66], 0.45, { level: [0.42] }],
    [80, 90, [91, 78], 0.35, { level: [0.68] }],
    [68, 340, [90, 105, 62, 32], 0.4],
  ],
  [[0, 570, [59, 77, 81, 87, 157, 538, 967], 0.11, { level: [0.35, 0.52, 0.9, 0.62] }]], // Was That Me?
  // False Start
  [
    [0, 125, [83, 58], 0.52, { level: [0.28] }],
    [460, 840, [126, 77, 91, 74, 51, 28], 0.33],
  ],
  [[0, 1280, [1030, 1025, 930, 970, 848, 738, 710, 520, 264, 148, 114, 83, 51, 24], 0.09, { level: [0.24, 0.74, 1, 0.5, 0.07], breath: 0.06 }]], // Slow Puncture
  [[0, 620, [91, 127, 101, 71, 56, 44], 0.85, { wet: 1, breath: 0.07 }]], // The Puddle
  // The Afterthought
  [
    [0, 810, [89, 127, 95, 70, 61, 43], 0.37],
    [410, 170, [1120, 1480, 1520, 960], 0.08, { level: [0.65, 0.27] }],
  ],
  // Double Agent
  [
    [0, 189, [114, 148, 125], 0.1],
    [148, 500, [185, 139, 119, 111, 101], 0.085, { level: [0.65, 0.45, 0.1] }],
  ],
  // Gravy Boat
  [
    [0, 730, [28, 53, 38, 63, 42, 22, 15], 0.72, { wet: 0.69, level: [0.54, 1, 0.53, 0.95] }],
    [180, 240, [48, 34, 23], 0.8, { wet: 1 }],
  ],
  [[0, 325, [165, 121, 65, 39], 0.62, { breath: 0.26, level: [0.9, 0.5, 0.08] }]], // Air Biscuit
  // Dodgy Starter
  [
    [0, 70, [93, 58], 0.65],
    [89, 72, [75, 62], 0.64],
    [126, 78, [61, 55], 0.75],
    [170, 117, [49, 33], 0.85, { wet: 0.7 }],
  ],
  [[0, 690, [151, 115, 85, 57, 37, 22, 12], 0.54, { breath: 0.095 }]], // The Last Bus
  // The Last Word
  [
    [0, 234, [74, 117, 148, 159], 0.1],
    [166, 243, [310, 675, 690, 735, 668], 0.065],
    [245, 390, [103, 98, 87, 34], 0.4, { wet: 0.74 }],
  ],
  // Standing Ovation
  [
    [0, 370, [93, 117, 76, 49], 0.35, { level: [0.32, 0.47, 0.1] }],
    [210, 2390, [46, 62, 67, 79, 90, 82, 110, 113, 125, 114, 94, 86, 71], 0.25, { level: [0.22, 0.94, 0.48, 1, 0.72] }],
    [35, 1760, [75, 107, 160, 197, 288, 466, 573, 586, 953, 1094, 363, 111], 0.07, { level: [0.73, 0.98, 0.35, 0.81, 0.24] }],
    [70, 1200, [111, 69, 74, 46, 38, 26, 18], 0.62, { wet: 0.69, level: [0.96, 0.54, 0.93, 0.08] }],
    [610, 1810, [132, 114, 123, 112, 90, 82, 59, 41, 26, 14], 0.34, { level: [1, 0.86, 0.99, 0.46, 0.08] }],
    [480, 185, [1240, 1250, 1510, 1380], 0.04, { level: [0.54, 0.36] }],
  ],
];

// A fixed sample rate keeps the tone and filter settings the same on every
// phone. Web Audio resamples the finished clip to the speaker's rate.
const rate = 24000;
const perMs = rate / 1000;
const wobble = () => 2 * Math.random() - 1;

// Move smoothly between the points in a pitch or volume contour.
function contour(points, t) {
  const x = t * (points.length - 1);
  const k = Math.floor(x);
  return points[k] + (x - k) * ((points[k + 1] ?? points[k]) - points[k]);
}

// Small pockets of air pop at different pitches. A bubble rises in
// pitch as it shrinks, then dies away over a few milliseconds.
function bubbles(data, wet) {
  for (let i = 0; i < data.length; i += Math.floor((9 + 7 * wobble()) * perMs / wet)) {
    const step = (960 + 770 * wobble()) * 2 * Math.PI / rate;
    const n = Math.floor((14 + 10 * wobble()) * perMs);
    const size = wet * (0.41 + 0.32 * wobble());
    for (let j = 0; j < n && i + j < data.length; j++) {
      const t = j / n;
      data[i + j] += size * (1 - t) ** 3 * Math.sin(step * j * (1 + 0.43 * t));
    }
  }
}

function burst(clip, pitch, hz, rough, { level = [1, 0.92, 0.57], breath = 0, wet = 0 } = {}) {
  const length = clip.length;
  if (wet) bubbles(clip, wet);
  // A flutter is a series of little puffs of air. Each one opens
  // differently, then rings briefly as the air escapes.
  const release = Math.min(length * 0.42, 2500);
  let phase = 1, step, width, strength, ring;
  let whistlePhase = 0;
  let wind = 0, low = 0, air = 0, body = 0, velocity = 0;
  for (let i = 0; i < length; i++) {
    const t = i / length;
    const freq = pitch * contour(hz, t);
    const squeak = Math.min(1, Math.max(0, (freq - 225) / 310));
    if (phase >= 1) {
      phase -= 1;
      const base = freq / (1 + squeak * 5);
      step = base * (1 + (rough + squeak * 0.17) * 0.65 * wobble()) / rate;
      width = Math.min(0.54, step * (89 + 34 * wobble()) * (1 - 0.48 * rough));
      strength = 1 + rough * 0.78 * wobble();
      ring = 0.085 + step * 7 + 0.064 * rough * wobble();
    }
    const u = phase / width;
    const puff = u < 1 ? 4 * u * (1 - u) * strength : 0;
    // Pinching the air off adds a high, wavering squeal above the flutter.
    let whistle = 0;
    if (squeak) {
      whistlePhase += freq * 2 * Math.PI / rate * (1 + 0.032 * Math.sin(i * 0.004) + 0.05 * puff);
      whistle = squeak * (0.31 + 0.24 * puff) * (Math.sin(whistlePhase) + 0.32 * Math.sin(2 * whistlePhase));
    }
    phase += step;

    // Mix in turbulent air, remove the low rumble and let the flutter
    // excite a damped resonance that comes through small phone speakers.
    const hiss = wobble() * (breath + 0.019 + 0.03 * rough + puff * (0.25 + 0.66 * rough));
    wind += (0.22 + 0.52 * breath) * (hiss - wind);
    air += 0.29 * (puff * (1 - 0.85 * breath) + wind - air);
    low += 0.028 * (air - low);
    velocity += ring * (air - body - 0.44 * velocity);
    body += ring * velocity;
    const flutter = 0.94 * (air - low) + 0.92 * velocity;
    const sound = flutter * (1 - 0.28 * wet) * (1 - 0.72 * squeak) + whistle + clip[i];
    const envelope = Math.min(1, i / 135, (length - 1 - i) / release) * contour(level, t);
    clip[i] = 0.74 * Math.tanh(sound * 1.6) * envelope;
  }
}

export function playFart(audio, bursts) {
  const duration = bursts.reduce((n, [gap, ms]) => n + gap + ms, 0);
  const buffer = audio.createBuffer(1, duration * perMs, rate);
  const data = buffer.getChannelData(0);
  let offset = 0;
  const pitch = 1 + 0.07 * wobble();
  for (const [gap, ms, hz, rough, options] of bursts) {
    offset += gap * perMs;
    const length = ms * perMs;
    burst(data.subarray(offset, offset + length), pitch, hz, rough, options);
    offset += length;
  }

  const source = audio.createBufferSource();
  source.buffer = buffer;
  source.connect(audio.destination);
  source.start();
  return source;
}
