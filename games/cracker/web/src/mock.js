// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Made-up states of Christmas Cracker's page, each shown by `?mock=<name>`
// (web/kit/useTable.js), with the worst table (web/kit/worst.js): one for each kind of
// cracker, and each again on a big screen as `big<name>`.
import { worst } from '../../../../web/kit/worst.js';

const game = { ...worst, page: 'cracker', leaderboard: { board: [], final: false, evening: [] }, pulled: 7 };
const states = Object.fromEntries(['trivia', 'charade', 'describe', 'joke', 'fish', 'crown', 'vote'].map((kind) => [kind, { ...game, kind }]));

export const mocks = { ...states, ...Object.fromEntries(Object.entries(states).map(([name, state]) => [`big${name}`, { ...state, you: -1, display: true }])) };
