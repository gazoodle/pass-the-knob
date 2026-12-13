// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
import { connect } from './table.js';

const scene = document.querySelector('#scene');
const title = document.querySelector('#title');
const text = document.querySelector('#text');
const display = document.querySelector('#display');
const command = document.querySelector('#command');
const words = document.querySelector('#words');
let rendered = '';
let pending = 0;

function load(url) {
  const image = new Image();
  image.src = url;
  return image.decode().then(() => image);
}

function position(image, layer) {
  const units = value => `${value / 3.6}%`;
  image.style.left = units(layer.x);
  image.style.top = units(layer.y);
  image.style.width = units(layer.width);
  image.style.height = units(layer.height);
  const bottom = Math.max(0, layer.y + layer.height - layer.clip);
  if (bottom) image.style.clipPath = `inset(0 0 ${100 * bottom / layer.height}% 0)`;
  return image;
}

async function show(state) {
  display.hidden = false;
  display.textContent = state.display ? 'Stop being the big screen' : 'Use as the big screen';
  display.onclick = () => table.display(!state.display);
  // A phone types what it has a seat for: a command to the game, or else a name to sit down with.
  seated = state.you >= 0;
  command.hidden = state.display;
  words.placeholder = seated ? 'Type a command' : 'Your name, to type commands';
  command.querySelector('button').textContent = seated ? 'Send' : 'Sit down';
  if (typeof state.scene !== 'string') return;
  const view = JSON.stringify([state.scene, state.title, state.text, state.dark, state.layers]);
  if (view === rendered) return;
  rendered = view;
  const request = ++pending;
  title.textContent = state.title;
  // The game breaks its lines for a terminal. Only a blank line is a real break.
  text.textContent = state.text.trim().split(/\n\s*\n/).map(part => part.replace(/\s+/g, ' ')).join('\n\n');
  scene.replaceChildren();
  if (!state.scene || state.dark) return;

  try {
    const background = load(`scenes/${encodeURIComponent(state.scene)}.webp`);
    const sprites = state.layers.map(async layer =>
      position(await load(`sprites/${encodeURIComponent(layer.id)}.webp`), layer));
    const pictures = await Promise.all([background, ...sprites]);
    if (request === pending) scene.replaceChildren(...pictures);
  } catch {
    // The command output stays visible if a picture cannot be loaded.
  }
}

let seated = false;
const table = connect('colossal-cave', show);
command.onsubmit = event => {
  event.preventDefault();
  const typed = words.value.trim();
  if (!typed) return;
  if (seated) table.say(typed);
  else table.join(typed);
  words.value = '';
};
