// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Made-up states of Round the Houses' page, each shown by `?mock=<name>`
// (web/kit/useTable.js), with the worst table (web/kit/worst.js). They are what the page is
// looked at with.
import { worst } from '../../../../web/kit/worst.js';

const everyone = worst.table.map((_, seat) => seat);
const me = worst.you;
const pair = (one, other, points = 0) => ({ one, other, points });
const none = { board: [], final: false, evening: [] };
const gate = what => ({ what, everyone: what === 'Start the game', knob: false, waiting: [9, 7], warned: false, back: false });
const game = { ...worst, screens: 1, page: 'describe', name: worst.table[me], knob: 'The Knob', leaderboard: none, adjudicated: false, no_words: false, can_start: true, solo: false, in: everyone.map(() => true) };

// Before the game: two pairs made, one seat sitting out, and the rest free. Seat 9 has asked
// this phone, and this phone has asked seat 7.
const made = [pair(0, 1), pair(2, 3)];
const partners = everyone.map(seat => [1, 0, 3, 2][seat] ?? -1);
const pairing = { ...game, phase: 'pairing', solo: true, pairs: made, partners, asked: everyone.map(seat => (seat === 9 ? me : seat === me ? 7 : -1)), in: everyone.map(seat => seat !== 11), gate: gate('Start the game') };
// This phone in a pair, with the longest name there is.
const paired = { ...pairing, pairs: [...made, pair(me, 9)], partners: partners.map((with_, seat) => (seat === me ? 9 : seat === 9 ? me : with_)), asked: everyone.map(() => -1) };

// A game in six pairs, with the scores as they stand.
const six = everyone.filter(seat => seat % 2 === 0).map(seat => pair(seat, seat + 1, [12, 9, 9, 4, 3, 0][seat / 2]));
const board = six.map(both => ({ who: both.one, also: both.other, name: `${worst.table[both.one]} & ${worst.table[both.other]}`, points: both.points }));
const turn = { ...game, pairs: six, partners: everyone.map(seat => seat ^ 1), asked: everyone.map(() => -1), leaderboard: { ...none, board }, round: 2, describer: 9, guesser: 8, easier: true, seconds: 60 };
const got = ['Pelé', 'The Great Barrier Reef', 'A hot-water bottle'];
const longest = { word: 'The International Space Station', kind: 'Thing', number: 9 };
const play = { ...turn, phase: 'playing', adjudicator: -1, right: 3, fouls: 0, skipped: 2, got, countdown: { starts: 0, left: 42000, total: 60000 } };
const judged = { ...play, describer: 7, guesser: 6, adjudicator: me, fouls: 2, ...longest };
const over = { ...turn, phase: 'over', adjudicator: -1, right: 7, fouls: 1, skipped: 4, next: 8, got: [...got, ...got, 'Wolverhampton'], countdown: null, };

// Each for themselves: everyone scores alone, and whoever describes keeps the knob.
const alone = everyone.map(seat => ({ who: seat, name: worst.table[seat], points: 31 - seat * 2 }));
const solo = { ...play, solo: true, pairs: [], partners: everyone.map(() => -1), leaderboard: { ...none, board: alone }, describer: 2, guesser: me };

const big = { you: -1, name: '', display: true, shouts: { 3: { words: 'Get on with it!' }, 5: { words: 'It is obviously a hot-water bottle', think: true }, 10: { nudged: 9, line: 2 } } };
// Two at the table, who play each for themselves.
const two = { ...game, phase: 'pairing', table: worst.table.slice(0, 2), faces: worst.faces.slice(0, 2), you: 1, marshal: 0, away: [], pairs: [], partners: [-1, -1], asked: [-1, -1], in: [true, true], can_start: true, solo: true, gate: { ...gate('Start the game'), waiting: [0] } };

export const mocks = {
  // Before the game: choosing a partner, in a pair, sitting out, and as the marshal.
  pairing,
  paired,
  out: { ...pairing, in: everyone.map(seat => seat !== 11 && seat !== me), asked: everyone.map(() => -1) },
  marshal: { ...pairing, marshal: me, adjudicated: true },
  few: two,
  fewmarshal: { ...two, marshal: 1 },
  one: { ...two, in: [true, false], can_start: false, gate: gate('') },

  // The knob on its way to whoever describes, and then theirs to start.
  passing: { ...turn, phase: 'passing' },
  ready: { ...turn, phase: 'ready' },
  // Theirs to start and a turn, as the guesser and as the describer, who each have one card.
  // Then as someone else, who may see the word, with an adjudicator and without, as the
  // adjudicator with the longest word, and its last seconds.
  readydescribing: { ...turn, phase: 'ready', describer: me, guesser: 9 },
  playing: play,
  describing: { ...play, describer: me, guesser: 9 },
  watching: { ...play, describer: 7, guesser: 6, adjudicator: 3, ...longest },
  watchingfirst: { ...play, describer: 7, guesser: 6, right: 0, got: [], ...longest },
  twoplaying: { ...play, ...two, phase: 'playing', gate: undefined, describer: 0, guesser: 1, leaderboard: { ...none, board: [{ who: 1, name: worst.table[1], points: 5 }, { who: 0, name: worst.table[0], points: 3 }] } },
  judging: judged,
  ending: { ...judged, countdown: { starts: 0, left: 9000, total: 60000 } },
  solo,
  // After a turn, as a player and as the marshal, who may finish the game.
  over,
  overmarshal: { ...over, marshal: me },
  finished: { ...turn, phase: 'finished', leaderboard: { ...none, board, final: true }, gate: gate('Play again') },

  // The big screen: before the game, a turn, after it, and the end.
  bigpairing: { ...pairing, ...big },
  bigready: { ...turn, ...big, phase: 'ready' },
  bigplaying: { ...play, ...big },
  bigsolo: { ...solo, ...big },
  bigfirst: { ...play, ...big, right: 0, got: [] },
  // The score and the skips the same number, which once drew the score many times over.
  bigsame: { ...play, ...big, right: 2, skipped: 2 },
  bigover: { ...over, ...big },
  bigfinished: { ...turn, ...big, phase: 'finished', leaderboard: { ...none, board, final: true } },
};
