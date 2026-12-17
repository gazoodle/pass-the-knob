// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Made-up states of How Much of a Knob?'s page, each shown by `?mock=<name>`
// (web/kit/useTable.js), with the worst table (web/kit/worst.js) and the longest behaviour a
// pack takes. They are what the page is looked at with.
import { worst } from '../../../../web/kit/worst.js';

const none = { board: [], final: false, evening: [] };
// Twelve at the table. The two longest names score and guess.
const game = { ...worst, page: 'howmuch', leaderboard: none, turn: 4, turns: 12, score: 5, most: 24, rater: 8, guesser: 9 };
const big = { you: -1, display: true };
// A behaviour of 80 characters.
const behaviour = 'Starts the second layer of chocolates before the first is finished, every time ok';

const states = {
  waiting: { ...game, phase: 'waiting', turn: 0, turns: 0, score: 0, most: 0, rater: undefined, guesser: undefined },
  spin: { ...game, phase: 'spin', turn: 0, turns: 0, score: 0, most: 0, rater: undefined, guesser: undefined },
  reading: { ...game, phase: 'reading', behaviour },
  rating: { ...game, phase: 'rating', behaviour },
  handing: { ...game, phase: 'handing', behaviour },
  guessing: { ...game, phase: 'guessing', behaviour },
  short: { ...game, phase: 'guessing', behaviour: 'Hums' },
  bullseye: { ...game, phase: 'reveal', turn: 5, score: 7, behaviour, secret: 10, guess: 10, points: 2 },
  oneout: { ...game, phase: 'reveal', turn: 5, score: 6, behaviour, secret: 0, guess: 1, points: 1 },
  adrift: { ...game, phase: 'reveal', turn: 5, behaviour, secret: 0, guess: 10, points: 0 },
  summary: { ...game, phase: 'summary', turn: 12, score: 9, best: 14, beaten: false },
  best: { ...game, phase: 'summary', turn: 12, score: 24, best: 24, beaten: true },
  nobest: { ...game, phase: 'summary', turn: 12, score: 0, best: 0, beaten: false },
};

export const mocks = { ...states, ...Object.fromEntries(Object.entries(states).map(([name, state]) => [`big${name}`, { ...state, ...big }])) };
