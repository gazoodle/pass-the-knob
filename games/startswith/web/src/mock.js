// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Made-up states of Starts With…'s page, each shown by `?mock=<name>` (web/kit/useTable.js),
// with the worst table (web/kit/worst.js) and a long game's eighteen questions. They are what
// the page is looked at with.
import { worst } from '../../../../web/kit/worst.js';

const asks = ['A boy’s name', 'A country', 'Something in a kitchen', 'An animal', 'A film', 'Something you wear', 'A town or city', 'A fruit or vegetable', 'A job', 'Something at the seaside', 'A sport or game', 'A famous person', 'Something in a shed', 'A drink', 'A song', 'Something cold', 'A thing with wheels', 'A reason to be late'];
const answers = ['Brian', 'Belgium', 'Bread bin', '', 'Back to the Future Part Two', 'Boots', '', 'Banana', 'Baker', 'Bucket', '', 'Beyonce', 'Broom', 'Beer', '', 'Bobsleigh', 'Bus', 'Apple'];
const everyone = worst.table.map((_, seat) => seat);
const none = { board: [], final: false, evening: [] };
const game = { ...worst, page: 'startswith', name: worst.table[worst.you], knob: 'The Knob', leaderboard: none, passing: false, missing: false, can_start: true, rounds: 12, boxes: 18, round: 3, spinner: 7, sides: everyone.map(seat => (seat < 6 ? 1 + (seat % 2) : 0)), points: 14 };
const round = { ...game, letter: 'B', asks };
const written = { ...round, mine: answers, off: [17], marks: 'wwwwwwwwwwwwwwwwww' };
const gate = what => ({ what, everyone: true, knob: false, waiting: [9, 7], warned: false, back: true });
const big = { you: -1, name: '', display: true, points: undefined };
// Everyone's answers to the question being marked: a point, two the same, one not allowed, a long one.
const shown = [
  { who: 0, answer: 'Bread bin', mark: 's', group: 0 },
  { who: 2, answer: 'Bread bin', mark: 's', group: 0 },
  { who: 7, answer: 'Bottle opener that also takes the tops off jars', mark: 'v', group: 1 },
  { who: 8, answer: 'Bread knife', mark: 'v', group: 2 },
  { who: 9, answer: 'Blender', mark: 'i', group: 3 },
  { who: 10, answer: 'Bowl', mark: 'v', group: 4 },
  { who: 11, answer: 'Bin', mark: 'v', group: 5 },
];
// What this phone may raise, who has said the answers look fine, and a vote of its own making.
const can = [
  { who: 0, doubt: true, same: true },
  { who: 7, doubt: true, same: true },
  { who: 9, doubt: true, same: false },
  { who: 10, doubt: true, same: true },
  { who: 11, doubt: false, same: true },
];
const reading = { starts: 0, left: 9000, total: 15000 };
const marking = { ...written, phase: 'marking', question: 2, shown, can, fine: [0, 2, 10], marks: 'vnswwwwwwwwwwwwwww', countdown: reading };
const votes = (...cast) => worst.table.map((_, seat) => cast.find(([who]) => who === seat)?.[1] ?? 0);
const voting = { starts: 0, left: 14000, total: 20000 };
const challenge = { ...marking, countdown: voting, dispute: { same: false, by: 9, about: 7, votes: votes([9, -1], [0, 1], [2, -1], [11, -1]), voter: true, queued: 1 } };

export const mocks = {
  // Before the game, as a player and as the marshal, who may move anyone and set the length.
  sides: { ...game, phase: 'sides', round: 0, points: 0, gate: gate('Start') },
  marshal: { ...game, phase: 'sides', round: 0, points: 0, marshal: worst.you, gate: gate('Start') },
  // The knob on its way to whoever spins, and then theirs to spin.
  passing: { ...game, phase: 'spin', passing: true },
  spin: { ...game, phase: 'spin' },
  // The letters whirling before the writing starts.
  countdown: { ...round, letter: undefined, phase: 'countdown', round: 4, countdown: { starts: 5000, left: 185000, total: 180000 } },
  // Writing, with most of the time left and with the last seconds, and one answer off the letter.
  writing: { ...written, phase: 'writing', round: 4, countdown: { starts: 0, left: 150000, total: 180000 } },
  ending: { ...written, phase: 'writing', round: 4, countdown: { starts: 0, left: 9000, total: 180000 } },
  // Every box is filled, so the round is ending early.
  done: { ...written, phase: 'writing', round: 4, done: true, countdown: { starts: 0, left: 60000, total: 180000 } },
  // Marking, with nothing in dispute, a challenge, and a claim that two answers are the same.
  marking: marking,
  // A vote on a challenge, not yet voted in and then voted in, and one on two being the same.
  challenge: challenge,
  voted: { ...challenge, dispute: { ...challenge.dispute, votes: votes([9, -1], [0, 1], [2, -1], [11, -1], [worst.you, 1]) } },
  same: { ...marking, countdown: voting, dispute: { same: true, by: 9, about: 7, votes: votes([0, 1]), voter: true, queued: 0 } },
  spotted: { ...marking, countdown: voting, dispute: { same: true, spotted: true, by: 9, about: 7, votes: votes([0, 1]), voter: true, queued: 0 } },
  // Nothing left to challenge, and the answers said to look fine.
  allfine: { ...marking, can: [], fine: [...marking.fine, worst.you] },
  // A round marked, and the end, with three sides.
  marked: { ...written, phase: 'marked', round: 4, marks: 'vnsnvivvnsnvvinvvi', round_points: everyone.map(seat => (seat * 7) % 5), gate: gate('Spin for the next round') },
  finished: { ...game, phase: 'finished', leaderboard: { ...worst.leaderboard, board: everyone.map(seat => ({ who: seat, name: worst.table[seat], points: 40 - seat * 3 })) }, side_scores: [{ side: 1, tenths: 337 }, { side: 2, tenths: 305 }], gate: gate('Play again') },

  // The end as it is first shown, with the kit's fanfare over it, on a phone and a big screen.
  fanfare: { ...game, phase: 'finished', celebrate: 1, leaderboard: { ...worst.leaderboard, board: everyone.map(seat => ({ who: seat, name: worst.table[seat], points: 40 - seat * 3 })) }, side_scores: [] },
  bigfanfare: { ...game, ...big, phase: 'finished', celebrate: 1, leaderboard: { ...worst.leaderboard, board: everyone.map(seat => ({ who: seat, name: worst.table[seat], points: 40 - seat * 3 })) }, side_scores: [] },
  bigmarked: { ...written, ...big, mine: undefined, phase: 'marked', round: 4, round_points: everyone.map(seat => (seat * 7) % 5) },

  // The big screen: before the game, the questions with who has written, marking, and the end.
  bigsides: { ...game, ...big, phase: 'sides', round: 0 },
  bigwriting: { ...round, ...big, phase: 'writing', round: 4, countdown: { starts: 0, left: 150000, total: 180000 }, who: asks.map((_, question) => everyone.filter(seat => (seat * 5 + question * 3) % 7 < [6, 1, 3, 7][question % 4])) },
  bigmarking: { ...marking, ...big, mine: undefined, can: undefined },
  bigvote: { ...challenge, ...big, mine: undefined, can: undefined, dispute: { ...challenge.dispute, voter: false } },
  bigfinished: { ...game, ...big, phase: 'finished', leaderboard: { ...worst.leaderboard, board: everyone.map(seat => ({ who: seat, name: worst.table[seat], points: 40 - seat * 3 })) }, side_scores: [{ side: 1, tenths: 337 }, { side: 2, tenths: 305 }] },
};
