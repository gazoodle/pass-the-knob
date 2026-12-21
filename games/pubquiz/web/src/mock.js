// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Made-up states of Pub Quiz's page, each shown by `?mock=<name>` (web/kit/useTable.js), with
// the worst table (web/kit/worst.js), the longest question and the longest answers there can
// be. They are what the page is looked at with.
import { worst } from '../../../../web/kit/worst.js';

// Nine of the twelve phones are teams, and three sit out.
const teams = [0, 2, 3, 5, 6, 7, 8, 9, 11];
const none = { board: [], final: false, evening: [] };
const board = { ...worst.leaderboard, final: false, board: teams.map((seat, place) => ({ who: seat, name: worst.table[seat], points: 14 - place })) };
const game = {
  ...worst,
  page: 'pubquiz',
  name: worst.table[worst.you],
  knob: 'Whoever has it',
  leaderboard: none,
  missing: false,
  length: 1,
  size: 3,
  teams,
  round: 4,
  rounds: 9,
  quizmaster: 9,
  asked: 11,
  nth: 2,
  points: 7,
};
const gate = (what, everyone = true) => ({ what, everyone, knob: false, waiting: [9, 7], warned: false, back: false });
const big = { you: -1, name: '', display: true, points: undefined, mine: undefined, second: undefined, answers: undefined, settled: undefined, again: undefined };
const mine = { you: 9, name: worst.table[9] };  // The phone of the quizmaster's own team.
// A question of 120 characters, and answers of 40.
const long = {
  category: 'Harry Potter books - Fiendish',
  question: 'In which Austrian village was the carol that everybody knows first performed, on Christmas Eve, a very long time ago?',
};
const longest = 'Wolfeschlegelsteinhausen in the snow, I ';
const time = (left, total) => ({ countdown: { starts: 0, left, total } });
const huddle = { ...game, ...long, phase: 'huddle', thinking: [0, 3, 6, 8, 9], mine: '', second: '', answers: true, settled: false, again: true, ...time(41000, 60000) };
const clue = { ...game, ...long, phase: 'clue', thinking: [0, 3, 6, 8], mine: longest, second: '', answers: true, settled: false, again: true, ...time(30000, 45000) };
const marks = [
  { who: 0, first: 'Oberndorf', second: '', got: 2 },
  { who: 2, first: longest, second: 'Oberndorf bei Salzburg, or near enough t', got: 1 },
  { who: 3, first: '', second: '', got: 0 },
  { who: 5, first: 'Vienna', second: 'Oberndorf', got: 1 },
  { who: 6, first: 'oberndorf!', second: '', got: 2 },
  { who: 7, first: 'Salzburg', second: 'Hallstatt', got: 0 },
  { who: 8, first: 'Innsbruck', second: 'Oberndorf', got: 1 },
  { who: 9, first: 'Graz', second: '', got: 0 },
  { who: 11, first: '', second: 'Oberndorf', got: 1 },
];
const reveal = { ...game, ...long, phase: 'reveal', right: 'Oberndorf', marks };
const offer = [
  'History',
  'Who said it?',
  'Sport',
  'Harry Potter',
  'Harry Potter books - Fiendish',
  'Gavin & Stacey - Fiendish',
  'Friends - Fiendish',
  'Books and words',
  'Food and drink',
  'Music',
  'Science and nature',
  'Fairy tales and stories',
  'Inventions',
  'General knowledge',
  'Christmas',
  'Around the world',
  'Television',
  'Friends',
  'Finish the line',
  'Gavin & Stacey',
  'Animals',
  'Britain',
  'Space',
  'Films',
];
const lobby = { ...game, phase: 'lobby', round: 1, quizmaster: -1, asked: 0, nth: 0, points: 0, gate: gate('Start the quiz') };
const finished = { ...game, phase: 'finished', round: 9, nth: 3, asked: 27, leaderboard: { ...board, final: true }, gate: gate('Rematch', false) };

export const mocks = {
  // Before the game: a team's phone, the marshal's, one sitting out, and too few teams.
  lobby,
  marshal: { ...lobby, marshal: worst.you },
  out: { ...lobby, teams: teams.filter(seat => seat !== worst.you), points: undefined },
  few: { ...lobby, teams: [worst.you], rounds: 1, gate: undefined },
  missing: { ...lobby, missing: true, gate: undefined },
  // The knob on its way, to another team and to the phone's own.
  passing: { ...game, phase: 'passing', nth: 0 },
  ours: { ...game, ...mine, phase: 'passing', nth: 0 },
  // The quizmaster picks, and reads the question out. The marshal may end the game.
  picking: { ...game, phase: 'picking', nth: 0, offer },
  ending: { ...game, phase: 'picking', nth: 0, offer, marshal: worst.you },
  reading: { ...game, phase: 'reading', category: long.category },
  // The teams confer: not yet answered, answered, and a phone that sits out.
  huddle,
  sent: { ...huddle, mine: longest, settled: true, thinking: [0, 3, 6, 9], ...time(8000, 60000) },
  watching: { ...huddle, teams: teams.filter(seat => seat !== worst.you), points: undefined, mine: undefined },
  // The clue: a team that may answer again, one that has, one that stuck, and the quizmaster's own.
  clue,
  again: { ...clue, second: 'Oberndorf', settled: true, thinking: [0, 3, 6] },
  stuck: { ...clue, settled: true, thinking: [0, 3, 6] },
  asking: { ...clue, ...mine, mine: 'Graz', again: false, thinking: [0, 3, 6, 8] },
  // With two teams, the one with the knob: it asks and doesn't answer.
  only: { ...huddle, ...mine, answers: false, again: false, teams: [3, 9], thinking: [3] },
  marking: { ...game, ...long, phase: 'marking', mine: longest, second: 'Oberndorf' },
  // The answer: right after the clue, right unaided, wrong, and as the marshal at a round's end.
  reveal,
  right: { ...reveal, you: 6, name: worst.table[6] },
  wrong: { ...reveal, you: 7, name: worst.table[7] },
  last: { ...reveal, nth: 3, marshal: worst.you },
  // The end, as a team and as the marshal, who may sit a phone out before the rematch.
  finished,
  rematch: { ...finished, marshal: worst.you },

  // The big screen.
  biglobby: { ...lobby, ...big },
  bigpassing: { ...game, ...big, phase: 'passing', nth: 0, leaderboard: board },
  bigpicking: { ...game, ...big, phase: 'picking', nth: 0, offer, leaderboard: board },
  bigreading: { ...game, ...big, phase: 'reading', category: long.category },
  bighuddle: { ...huddle, ...big },
  bigclue: { ...clue, ...big },
  bigmarking: { ...game, ...long, ...big, phase: 'marking' },
  bigreveal: { ...reveal, ...big },
  bigfinished: { ...finished, ...big },
};
