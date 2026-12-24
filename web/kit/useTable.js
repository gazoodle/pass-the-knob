// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import { useSyncExternalStore } from 'react';
import { connect } from '../table.js';

// `?mock=<name>` in a page's address shows one of the page's made-up states and connects to
// nothing, so that every state of a page can be looked at, and photographed, without a knob
// or anyone to play. With `&stranger` the state is shown to a phone with no seat.
const asked = new URLSearchParams(location.search);
const mock = asked.get('mock');

let state = null; // What the knob last said. Nothing until it has.
let knob = null; // What the page can do (web/table.js).
const watchers = new Set();
const watch = watcher => (watchers.add(watcher), () => watchers.delete(watcher));

// In a made-up state everything the page does is taken and goes nowhere, and the games the
// knob has kept are the state's own `records`.
const pretend = new Proxy({}, { get: (_, did) => async () => (did === 'records' ? state.records ?? { from: 0, games: [], more: false } : true) });

// A page's place at the table and what its game last told its seat, as one object that
// changes whenever the knob says anything (web/table.js says what is in it), and what the
// page can do, which is what connect() there returns. `page` is the game's name, or '' for
// the console's. `mocks` is the page's made-up states by name. The state is nothing until the
// knob has spoken.
// What the knob last said, whatever the page has made of it: for the page's shell, which
// shows the table before the game has spoken (Page.jsx).
export const useHeard = () => useSyncExternalStore(watch, () => state);

export function useTable(page, mocks = {}) {
  if (!knob) {
    if (mock) {
      state = mocks[mock] ?? null;
      if (state && asked.has('stranger')) state = { ...state, you: -1, name: '' };
      knob = pretend;
      if (!state) console.warn(`This page has no made-up state called ${mock}. It has: ${Object.keys(mocks).join(', ')}`);
    } else {
      knob = connect(page, next => {
        state = next;
        watchers.forEach(watcher => watcher());
      });
    }
  }
  return [useSyncExternalStore(watch, () => state), knob];
}
