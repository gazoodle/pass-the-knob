// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Made-up states of Well, Somebody Did's page, each shown by `?mock=<name>`
// (web/kit/useTable.js), with the worst table (web/kit/worst.js) and the longest question a
// pack takes. They are what the page is looked at with.
import { worst } from '../../../../web/kit/worst.js';

const none = { board: [], final: false, evening: [] };
const game = { ...worst, page: 'somebody', leaderboard: none, players: 12, asked: 3, questions: 8, score: 4, most: 16 };
const big = { you: -1, display: true };
// A question of 80 characters.
const question = 'answered a quiz question aloud at the television, wrongly, with great confidence';
const most = [0, 1, 2, 3, 5, 6, 7, 9, 10, 11];

const states = {
  waiting: { ...game, phase: 'waiting', players: 0, asked: 0, score: 0, most: 0 },
  lobby: { ...game, phase: 'lobby', players: 0, asked: 0, score: 0, most: 0 },
  asking: { ...game, phase: 'asking', question, in: [0, 4], skip: true },
  answered: { ...game, phase: 'asking', question, in: most, mine: true, closable: true },
  short: { ...game, phase: 'asking', question: 'cried at an advert', in: [], skip: true },
  guessing: { ...game, phase: 'guessing', question, answered: 11 },
  spot: { ...game, phase: 'reveal', asked: 4, score: 6, question, answered: 11, yeses: 7, guess: 7, points: 2 },
  nobody: { ...game, phase: 'reveal', asked: 4, question, answered: 11, yeses: 0, guess: 3, points: 0 },
  summary: { ...game, phase: 'summary', asked: 8, score: 11 },
};

export const mocks = { ...states, ...Object.fromEntries(Object.entries(states).map(([name, state]) => [`big${name}`, { ...state, ...big }])) };
