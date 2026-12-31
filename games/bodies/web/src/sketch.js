// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A sketch: what someone drew, as the text the knob keeps and passes on (../../game.h says
// the format, and reads the lines out of it for the dial). Here it is a list of items, each
// a line, { c, points: [[x, y]…] }, or an emoji, { e, x, y, s }, on a panel 512 by 384.
export const WIDTH = 512;
export const HEIGHT = 384;
// The strip at the bottom of a part, which is all that whoever draws the next part sees.
export const STRIP = 46;

const ALPHABET = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_';

// The inks, which ../../main.cpp has too, for the dial. A sketch names one by its place
// here, and an emoji by its place below, so both lists only ever grow at the end.
export const INKS = ['#1c1a14', '#d6362b', '#f08a1c', '#2e9e4f', '#2b6fd6', '#8a3fc0', '#e85aa0', '#7a4a21'];
export const EMOJI = [
  '😀', '😂', '😍', '😎', '🤪', '😱', '😈', '👻', '👽', '🤖', '💩', '👀', '👄', '👃', '👂', '🦷',
  '👅', '💪', '🦵', '🦶', '👑', '🎩', '🎀', '👓', '💋', '❤️', '🔥', '⭐', '🌈', '💨', '💦', '🍆',
  '🍑', '🌭', '🍺', '🎉', '🐔', '🐙', '🦄', '🐷', '🐸', '🦖', '🕷️', '🦋', '🌵', '🎈', '⚡', '🧦',
];

// How tall an emoji of size `s`, 0 to 63, is on the panel.
export const sized = s => 24 + s * 6;

const point = (x, y) => {
  const both = (x << 9) | y;
  return ALPHABET[both >> 12] + ALPHABET[(both >> 6) & 63] + ALPHABET[both & 63];
};

export const encode = items =>
  items.map(item => (item.e === undefined ? item.c + item.points.map(([x, y]) => point(x, y)).join('') : 'E' + ALPHABET[item.e] + point(item.x, item.y) + ALPHABET[item.s])).join('.');

// What a sketch says, with anything that isn't one left out: it came from another phone.
export function decode(sketch) {
  const items = [];
  for (const item of sketch.split('.')) {
    const digits = [...item.slice(1)].map(letter => ALPHABET.indexOf(letter));
    if (digits.includes(-1)) continue;
    const at = from => [(digits[from] << 3) | (digits[from + 1] >> 3), Math.min(((digits[from + 1] & 7) << 6) | digits[from + 2], HEIGHT - 1)];
    if (item[0] === 'E' && digits.length === 5 && digits[0] < EMOJI.length) {
      const [x, y] = at(1);
      items.push({ e: digits[0], x, y, s: digits[4] });
    } else if (item[0] >= '0' && item[0] <= '7' && digits.length >= 3) {
      const points = [];
      for (let from = 0; from + 3 <= digits.length; from += 3) points.push(at(from));
      items.push({ c: Number(item[0]), points });
    }
  }
  return items;
}
