// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Made-up states of Hot Potato's page, each shown by `?mock=<name>` (web/kit/useTable.js),
// with the worst table (web/kit/worst.js). They are what the page is looked at with.
import { worst } from '../../../../web/kit/worst.js';

const none = { board: [], final: false, evening: [] };
// Twelve at the table, with the longest name holding the knob and every number of lives.
const lives = [3, 3, 2, 3, 1, 3, 3, 2, 1, 3, 3, 2];
const game = { ...worst, page: 'hotpotato', leaderboard: none, solo: false, holder: 8, lives };
const big = { you: -1, display: true };
const spent = lives.map((left, seat) => (seat === 8 ? 0 : left));
const board = spent.map((points, who) => ({ who, name: worst.table[who], points })).sort((one, other) => other.points - one.points);

const states = {
  spin: { ...worst, page: 'hotpotato', leaderboard: none, phase: 'spin', solo: false },
  ready: { ...game, phase: 'ready' },
  task: { ...game, phase: 'task', task: 'Tap 8 times' },
  swap: { ...game, phase: 'swap' },
  bang: { ...game, phase: 'bang', lives: lives.map((left, seat) => (seat === 8 ? 0 : left)) },
  hurt: { ...game, phase: 'bang', holder: 2 },
  over: { ...game, phase: 'over', lives: spent, leaderboard: { ...none, board, final: true } },
  alone: { ...worst, page: 'hotpotato', leaderboard: none, phase: 'ready', solo: true },
  alonetask: { ...worst, page: 'hotpotato', leaderboard: none, phase: 'task', solo: true, countdown: { starts: 0, left: 21000, total: 30000 } },
  alonebest: { ...worst, page: 'hotpotato', leaderboard: none, phase: 'over', solo: true, done: 14, best: 14, beaten: true },
  aloneover: { ...worst, page: 'hotpotato', leaderboard: none, phase: 'over', solo: true, done: 3, best: 14, beaten: false },
};

export const mocks = { ...states, ...Object.fromEntries(Object.entries(states).map(([name, state]) => [`big${name}`, { ...state, ...big }])) };
