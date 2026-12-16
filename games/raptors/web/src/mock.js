// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Made-up states of Ravenous Raptors' page, each shown by `?mock=<name>`
// (web/kit/useTable.js), with the start of the worst table (web/kit/worst.js): a pen takes
// six raptors, the knob's and one for each of the first five seats. They are what the page
// is looked at with.
import { worst } from '../../../../web/kit/worst.js';

const names = ['Whoever has it', ...worst.table.slice(0, 5)];
const none = { board: [], final: false, evening: [] };
const gate = what => ({ what, everyone: true, knob: false, waiting: [3], warned: false, back: false });
// The fourth seat's phone, whose raptor is the fifth.
const game = { ...worst, page: 'raptors', you: 3, name: worst.table[3], knob: names[0], leaderboard: none, step: 150, best: 0 };
const pen = (stash, aim) => names.map((name, raptor) => ({ name, stash: stash(raptor), aim: aim(raptor), munches: 0, broken: false }));
const still = pen(() => 0, () => 0);
// A round part way: every head somewhere else, one leaning over a broken fence, and food going round.
const busy = pen(raptor => [4, 12, 0, 7, 9, 3][raptor], raptor => [0, 1, -1, 2, 0, -2][raptor]).map((raptor, index) => ({ ...raptor, broken: index === 4 }));
const food = [[1, 200, 300], [2, 900, 420], [3, 1500, 260], [4, 2100, 380], [5, 2800, 300], [6, 3300, 450]];
const stashes = names.map((name, raptor) => ({ who: raptor === 0 ? -1 : raptor - 1, name, points: [12, 15, 0, 15, 9, 3][raptor] })).sort((one, other) => other.points - one.points);
const ended = pen(raptor => [12, 15, 0, 15, 9, 3][raptor], () => 0);
const big = { you: -1, name: '', display: true };
// Three in the pen: the knob's raptor, one phone and one of the knob's own.
const few = { ...game, table: ['Al'], faces: [''], you: 0, name: 'Al', marshal: -1, away: [] };
const three = ['The Knob', 'Al', 'Rexy'].map((name, raptor) => ({ name, stash: [2, 5, 1][raptor], aim: [0, 1, -2][raptor], munches: 0, broken: false }));

export const mocks = {
  // Before a round, as a player, with no seat, and from a seat the pen has no room for.
  lineup: { ...game, phase: 'lineup', raptors: still, food: [], gate: gate('Start the round') },
  seatless: { ...game, phase: 'lineup', raptors: still, food: [], you: -1, name: '' },
  watching: { ...game, phase: 'playing', raptors: busy, food, best: 12, you: 8, name: worst.table[8], countdown: { starts: 0, left: 41000, total: 60000 } },
  // The seconds to the off, a round, and its last seconds.
  countdown: { ...game, phase: 'countdown', raptors: still, food: [], countdown: { starts: 2400, left: 62400, total: 60000 } },
  playing: { ...game, phase: 'playing', raptors: busy, food, best: 12, countdown: { starts: 0, left: 41000, total: 60000 } },
  ending: { ...game, phase: 'playing', raptors: busy, food, best: 12, countdown: { starts: 0, left: 8000, total: 60000 } },
  few: { ...few, phase: 'playing', raptors: three, food, best: 5, countdown: { starts: 0, left: 41000, total: 60000 } },
  // After a round, which two won.
  result: { ...game, phase: 'result', raptors: ended, food: [], best: 15, leaderboard: { ...none, board: stashes, final: true }, gate: gate('Go again') },

  // The big screen.
  biglineup: { ...game, ...big, phase: 'lineup', raptors: still, food: [] },
  bigcountdown: { ...game, ...big, phase: 'countdown', raptors: still, food: [], countdown: { starts: 2400, left: 62400, total: 60000 } },
  bigplaying: { ...game, ...big, phase: 'playing', raptors: busy, food, best: 12, countdown: { starts: 0, left: 41000, total: 60000 } },
  bigfew: { ...few, ...big, phase: 'playing', raptors: three, food, best: 5, countdown: { starts: 0, left: 41000, total: 60000 } },
  bigresult: { ...game, ...big, phase: 'result', raptors: ended, food: [], best: 15, leaderboard: { ...none, board: stashes, final: true } },
};
