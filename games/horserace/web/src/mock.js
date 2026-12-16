// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Made-up states of the horse race's page, each shown by `?mock=<name>`
// (web/kit/useTable.js), with the worst table (web/kit/worst.js): thirteen horses, the
// knob's and one for each seat. They are what the page is looked at with.
import { worst } from '../../../../web/kit/worst.js';

const names = ['Whoever has it', ...worst.table];
const none = { board: [], final: false, evening: [] };
const gate = what => ({ what, everyone: true, knob: false, waiting: [9, 7], warned: false, back: false });
const game = { ...worst, page: 'horserace', name: worst.table[worst.you], knob: names[0], leaderboard: none, race: 2, races: 5, hurdles: [300, 650] };
// The field at the start, and part way round: every horse somewhere else, one at a hurdle.
const field = (at, points = () => 0) => names.map((name, rider) => ({ name, at: at(rider), place: 0, points: points(rider), waiting: false }));
const placed = riders => riders.map(rider => ({ ...rider, place: 1 + riders.filter(other => other.at > rider.at).length }));
const start = field(() => 0);
const running = placed(field(rider => [300, 820, 455, 610, 120, 990, 70, 545, 650, 240, 760, 385, 905][rider])).map((rider, index) => ({ ...rider, waiting: rider.at === 300 || rider.at === 650 }));
const cup = names.map((name, rider) => ({ who: rider === 0 ? -1 : rider - 1, name, points: [18, 25, 0, 12, 7, 30, 3, 15, 22, 9, 1, 5, 11][rider] })).sort((one, other) => other.points - one.points);
const after = placed(field(() => 1000, rider => cup.find(row => row.name === names[rider]).points)).map((rider, index) => ({ ...rider, place: 1 + cup.findIndex(row => row.name === rider.name) }));
const big = { you: -1, name: '', display: true };

// Three at the table: the knob's rider, one phone and a spare horse of the knob's.
const few = { ...game, table: ['Al'], faces: [''], you: 0, marshal: -1, away: [], hurdles: [] };
const three = ['The Knob', 'Al', 'Dobbin'].map((name, rider) => ({ name, at: [400, 520, 310][rider], place: [2, 1, 3][rider], points: 0, waiting: false }));

export const mocks = {
  // Before a cup, as a player, as the marshal and with no seat.
  lineup: { ...game, phase: 'lineup', race: 1, riders: start, hurdles: [], gate: gate('Start the race') },
  marshal: { ...game, phase: 'lineup', race: 1, riders: start, hurdles: [], marshal: worst.you, gate: gate('Start the race') },
  seatless: { ...game, phase: 'lineup', race: 1, riders: start, hurdles: [], you: -1, name: '' },
  // The seconds to the off.
  countdown: { ...game, phase: 'countdown', riders: start, countdown: { starts: 2400, left: 92400, total: 90000 } },
  // A race: just off, with nothing pressed yet, part way, and with this phone's horse at a hurdle.
  off: { ...game, phase: 'racing', riders: start },
  racing: { ...game, phase: 'racing', riders: running },
  hurdle: { ...game, phase: 'racing', riders: running.map((rider, index) => (index === worst.you + 1 ? { ...rider, at: 300, waiting: true } : rider)) },
  few: { ...few, phase: 'racing', riders: three },
  // Between races, as a player and as the marshal, and the end of the cup.
  result: { ...game, phase: 'result', riders: after, leaderboard: { ...none, board: cup }, gate: gate('Next race') },
  resultmarshal: { ...game, phase: 'result', riders: after, leaderboard: { ...none, board: cup }, marshal: worst.you, gate: gate('Next race') },
  finished: { ...game, phase: 'finished', race: 5, riders: after, leaderboard: { ...none, board: cup, final: true }, gate: gate('New cup') },

  // The big screen.
  biglineup: { ...game, ...big, phase: 'lineup', race: 1, riders: start, hurdles: [] },
  bigcountdown: { ...game, ...big, phase: 'countdown', riders: start, countdown: { starts: 2400, left: 92400, total: 90000 } },
  bigracing: { ...game, ...big, phase: 'racing', riders: running },
  bigfew: { ...few, ...big, phase: 'racing', riders: three },
  bigresult: { ...game, ...big, phase: 'result', riders: after, leaderboard: { ...none, board: cup } },
  bigfinished: { ...game, ...big, phase: 'finished', race: 5, riders: after, leaderboard: { ...none, board: cup, final: true } },
};
