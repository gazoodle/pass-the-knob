// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Made-up states of Shove Off's page, each shown by `?mock=<name>` (web/kit/useTable.js),
// with the worst table (web/kit/worst.js). They are what the page is looked at with.
import { worst } from '../../../../web/kit/worst.js';

const none = { board: [], final: false, evening: [] };
const game = { ...worst, page: 'shoveoff', leaderboard: none, levels: 40, reached: 40, size: 5 };
const big = { you: -1, display: true };

// The first level, and the last, which is the busiest: every kind of piece and four gates.
const first = { ...game, phase: 'playing', level: 1, moves: 0, par: 1, undo: false, picked: 0, held: false, pieces: [[0, 1, 2, 1, 1]], gates: [[1, 2, 1, 0]] };
const last = {
  ...game,
  phase: 'playing',
  level: 40,
  moves: 11,
  par: 14,
  undo: true,
  picked: 3,
  held: true,
  pieces: [[5, 4, 0, 1, 1], [5, 4, 1, 1, 1], [5, 0, 2, 1, 1], [0, 0, 1, 3, 1], [1, 2, 2, 1, 3], [2, 0, 0, 3, 1], [3, 3, 3, 1, 1], [0, 1, 3, 1, 2], [4, 4, 2, 1, 2]],
  gates: [[1, 3, 2, 0], [2, 0, 2, 1], [3, 1, 2, 2], [0, 0, 1, 3]],
};
const done = { ...last, phase: 'done', moves: 17, undo: false, picked: -1, held: false, pieces: last.pieces.map(([kind, ...rest]) => [kind < 4 ? -1 : kind, ...rest]) };

const states = {
  ready: { ...first, phase: 'ready', gate: { what: 'Start', everyone: false, knob: true, waiting: [], warned: false, back: false } },
  first,
  last,
  // One piece has gone, and one move was taken.
  moved: { ...last, moves: 1, pieces: last.pieces.map((piece, which) => (which === 6 ? [-1, 3, 3, 1, 1] : piece)) },
  done: { ...done, level: 12 },
  best: { ...done, level: 12, moves: 14 },
  finished: done,
  biglast: { ...last, ...big },
  bigdone: { ...done, ...big },
};

export const mocks = states;
