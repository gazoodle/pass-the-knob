// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Made-up states of the page, each shown by `?mock=<name>` (web/kit/useTable.js), with the
// worst table (web/kit/worst.js). They are what the page is looked at with.
import { worst } from '../../../../web/kit/worst.js';
import { encode } from './sketch.js';

const none = { board: [], final: false, evening: [] };
const drawers = [0, 1, 2, 3, 4, 7, 8, 9, 10, 11];
const game = { ...worst, page: 'bodies', leaderboard: none, round: 2, theme: 'animal', ink: 4500, drawers };
const big = { you: -1, display: true };

// Invented drawings: a face, a body that runs past the fold, a pair of legs, and a scribble
// that uses all the ink there is.
const ring = (x, y, r) => Array.from({ length: 25 }, (_, step) => [Math.round(x + r * Math.cos(step / 4)), Math.round(y + r * Math.sin(step / 4))]);
const head = encode([{ c: 0, points: ring(256, 170, 130) }, { c: 4, points: ring(200, 140, 18) }, { c: 4, points: ring(310, 140, 18) }, { c: 1, points: [[200, 230], [256, 260], [310, 230]] },
  { c: 0, points: [[220, 300], [220, 383]] }, { c: 0, points: [[290, 300], [290, 383]] }, { e: 20, x: 256, y: 40, s: 14 }]);
const body = encode([{ c: 3, points: [[220, 0], [120, 120], [140, 383]] }, { c: 3, points: [[290, 0], [400, 120], [370, 383]] }, { c: 2, points: ring(256, 200, 60) }, { e: 25, x: 256, y: 200, s: 8 }]);
const legs = encode([{ c: 5, points: [[140, 0], [120, 300], [40, 330]] }, { c: 5, points: [[370, 0], [390, 300], [480, 330]] }, { e: 47, x: 80, y: 340, s: 6 }]);
const scribble = encode([{ c: 6, points: Array.from({ length: 1498 }, (_, step) => [(step * 37) % 512, (step * 91) % 384]) }]);
const creature = (id, shown = 3) => ({ id, number: (id % 100) + 1, by: [8, 9, 3], parts: [head, body, legs].slice(0, shown) });
const wall = [{ seat: 9, sketch: scribble }, { seat: 0, sketch: head }, { seat: 8, sketch: legs }, { seat: 3, sketch: body }, { seat: 7, sketch: head }, { seat: 11, sketch: legs }];
const creatures = drawers.map((seat, paper) => ({ id: 200 + paper, head: seat }));

const states = {
  waiting: { ...game, phase: 'waiting', round: 0, drawers: [], wall: [] },
  lobby: { ...game, phase: 'lobby', round: 0, drawers: [], wall, wipe: true },
  ready: { ...game, phase: 'ready', part: 0 },
  head: { ...game, phase: 'drawing', part: 0, in: [], draw: true },
  body: { ...game, phase: 'drawing', part: 1, in: [0, 1], draw: true, above: head },
  legs: { ...game, phase: 'drawing', part: 2, in: [0, 1], draw: true, above: body },
  waitingfor: { ...game, phase: 'drawing', part: 1, in: [0, 1, 2, 8], wall },
  unrolling: { ...game, phase: 'reveal', of: 10, unrolled: false, creature: creature(204, 2) },
  unrolled: { ...game, phase: 'reveal', of: 10, unrolled: true, creature: creature(204) },
  voting: { ...game, phase: 'voting', creatures, voted: [], own: 6 },
  voted: { ...game, phase: 'voting', creatures, voted: [0, 1, 8, 11], mine: 4, own: 6 },
  result: { ...game, phase: 'result', creatures: creatures.map((each, paper) => ({ ...each, votes: paper === 4 ? 5 : 1 })), winners: [4], best: creature(204), end: true },
  nobody: { ...game, phase: 'result', creatures: creatures.map(each => ({ ...each, votes: 0 })), winners: [] },
  over: { ...game, phase: 'over' },
};
// The vote is looked at with one creature this page was shown whole and the rest not: the
// page keeps any it is told as `best`.
states.voting.best = states.voted.best = creature(204);

export const mocks = { ...states, ...Object.fromEntries(Object.entries(states).map(([name, state]) => [`big${name}`, { ...state, ...big, draw: undefined, own: undefined, end: undefined, wipe: undefined }])) };
