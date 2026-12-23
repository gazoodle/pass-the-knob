// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Made-up states of Safecracker's page, each shown by `?mock=<name>` (web/kit/useTable.js),
// with the worst table (web/kit/worst.js). They are what the page is looked at with.
import { worst } from '../../../../web/kit/worst.js';

const none = { board: [], final: false, evening: [] };
// Twelve at the table, with the longest name at the dial.
const game = { ...worst, page: 'safecracker', leaderboard: none, solo: false, safe: 2, safes: 3, holder: 8, turn: 14, turns: 36 };
const big = { you: -1, display: true };
const points = [20, 10, 10, 130, 0, 10, 10, 10, 30, 10, 10, 10];
const board = points.map((has, who) => ({ who, name: worst.table[who], points: has })).sort((one, other) => other.points - one.points);
const scored = { ...none, board };

const states = {
  spin: { ...worst, page: 'safecracker', leaderboard: none, phase: 'spin' },
  ready: { ...game, phase: 'ready' },
  cracking: { ...game, phase: 'cracking', countdown: { starts: 0, left: 17000, total: 25000 } },
  passing: { ...game, phase: 'passing' },
  opened: { ...game, phase: 'opened', opener: 8, leaderboard: scored },
  alarm: { ...game, phase: 'alarm' },
  empty: { ...game, phase: 'accusing', found: true },
  gone: { ...game, phase: 'accusing', found: false },
  caught: { ...game, phase: 'verdict', thief: 8, accused: 8, caught: true, leaderboard: scored },
  away: { ...game, phase: 'verdict', thief: 3, accused: 8, caught: false, leaderboard: scored },
  over: { ...game, phase: 'over', leaderboard: { ...scored, final: true } },
  alone: { ...worst, page: 'safecracker', leaderboard: none, phase: 'cracking', solo: true, safe: 1, safes: 3, holder: 0, turn: 2, turns: 6, countdown: { starts: 0, left: 9000, total: 25000 } },
};

export const mocks = { ...states, ...Object.fromEntries(Object.entries(states).map(([name, state]) => [`big${name}`, { ...state, ...big }])) };
