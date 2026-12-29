// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Made-up states of Trivia's page, each shown by `?mock=<name>` (web/kit/useTable.js), with
// the worst table (web/kit/worst.js), the longest question and the longest answers there can
// be. They are what the page is looked at with.
import { worst } from '../../../../web/kit/worst.js';

const everyone = worst.table.map((_, seat) => seat);
const none = { board: [], final: false, evening: [] };
const board = { ...worst.leaderboard, final: false, board: everyone.map(seat => ({ who: seat, name: worst.table[seat], points: 14 - seat })) };
const game = { ...worst, page: 'trivia', name: worst.table[worst.you], knob: 'Whoever has it', leaderboard: none, missing: false, length: 20, number: 7, holder: true, points: 5 };
const gate = what => ({ what, everyone: true, knob: false, waiting: [9, 7], warned: false, back: false });
const big = { you: -1, name: '', display: true, points: undefined, mine: undefined };
// A question of 120 characters, and answers of 24.
const long = {
  category: 'Fairy tales and stories',
  question: 'In which Austrian village was the carol that everybody knows first performed, on Christmas Eve, a very long time ago?',
  answers: ['Wolfeschlegelsteinhausen', 'Weston-super-Mare by sea', 'Oberndorf', 'Llanfair PG on Anglesey!'],
};
const short = { category: 'Sport', question: 'True or false: a spider is an insect.', answers: ['True', 'False'] };
const time = left => ({ countdown: { starts: 0, left, total: 20000 } });
const asking = { ...game, ...long, phase: 'asking', answered: [-1, 0, 3, 7, 9, 11], mine: -1, ...time(14000) };
// The time is up, and everyone is under the answer they chose. `family` is a table of six,
// which is what the reveal is judged with on a television.
const reveal = { ...game, ...long, phase: 'reveal', answered: [-1, ...everyone], mine: 2, right: 2, chose: [[0, 3, 4], [5, 6], [-1, 1, 2, 8, 9, 10], [7, 11]] };
const few = { table: worst.table.slice(0, 6), faces: worst.faces.slice(0, 6), away: [], count: 6, you: 2, name: worst.table[2] };
const family = { ...reveal, ...few, answered: [0, 1, 2, 3, 4, 5], chose: [[0], [3, 4], [1, 2, 5], []] };
// Every category, as a game's first pick is offered them, in no order.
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

export const mocks = {
  // Before the game has said anything, while the knob asks whether to practise: the marshal,
  // anyone else, and a big screen.
  starting: { ...game, number: 0, points: 0, marshal: worst.you, practice: { stage: 'ask', yes: false } },
  startingother: { ...game, number: 0, points: 0, practice: { stage: 'ask', yes: false } },
  bigstarting: { ...game, ...big, number: 0, practice: { stage: 'ask', yes: false } },
  // Before the game, as a player and as the marshal, who says how long it is.
  lobby: { ...game, phase: 'lobby', number: 0, points: 0, gate: gate('Start the game') },
  marshal: { ...game, phase: 'lobby', number: 0, points: 0, marshal: worst.you, gate: gate('Start the game') },
  missing: { ...game, phase: 'lobby', number: 0, points: 0, missing: true },
  // A round's pick, as whoever picks and as someone else.
  picking: { ...game, phase: 'picking', number: 5, picker: worst.you, offer },
  watching: { ...game, phase: 'picking', number: 5, picker: 9, offer, dial: 2, pause: 3 },
  // A question: not yet answered, answered, in its last seconds, and one that is true or false.
  asking,
  late: { ...asking, watching: true },
  latereveal: { ...reveal, watching: true, mine: -1 },
  answered: { ...asking, mine: 1, answered: [...asking.answered, worst.you] },
  ending: { ...asking, ...time(4000), pause: worst.you },
  truefalse: { ...asking, ...short },
  // One a child can answer, as someone who is no child is told it.
  young: { ...asking, ...short, young: true },
  // The time is up: right, wrong, no answer given, a family, and nobody right.
  right: reveal,
  wrong: { ...reveal, mine: 0, chose: [[0, 3, 4, 8], [5, 6], [-1, 1, 2, 9, 10], [7, 11]] },
  silent: { ...reveal, mine: -1, chose: [[0, 3, 4], [5, 6], [-1, 1, 2, 9, 10], [7, 11]] },
  family,
  nobody: { ...family, mine: 0, chose: [[0, 2], [3, 4], [], [1, 5]] },
  // A break, and the end.
  ready: { ...game, phase: 'ready', category: 'Sport', countdown: { starts: 3000, left: 23000, total: 20000, ready: 3000 } },
  // The phone that picked, which may change its mind.
  readyundo: { ...game, phase: 'ready', category: 'Sport', undo: true, countdown: { starts: 3000, left: 23000, total: 20000, ready: 3000 } },
  resting: { ...game, phase: 'resting', category: 'Sport', gate: gate('Carry on') },
  finished: { ...game, phase: 'finished', number: 20, leaderboard: { ...board, final: true }, gate: { ...gate('Play again'), everyone: false } },

  // A phone while a big screen is open: the answers are a pad of four big buttons.
  pad: { ...asking, screens: 1 },
  padanswered: { ...asking, screens: 1, mine: 1, answered: [...asking.answered, worst.you] },
  padtruefalse: { ...asking, ...short, screens: 1 },
  padyoung: { ...asking, ...short, screens: 1, young: true },

  // The big screen.
  biglobby: { ...game, ...big, phase: 'lobby', number: 0 },
  bigpicking: { ...game, ...big, phase: 'picking', number: 5, picker: 9, offer, dial: 2, leaderboard: board },
  bigasking: { ...asking, ...big },
  bigtruefalse: { ...asking, ...short, ...big },
  bigreveal: { ...reveal, ...big },
  bigfamily: { ...family, ...big },
  bigrevealtruefalse: { ...family, ...short, ...big, right: 1, chose: [[0, 3, 4], [1, 2, 5]] },
  bigresting: { ...game, ...big, phase: 'resting', category: 'Sport', leaderboard: board },
  bigfinished: { ...game, ...big, phase: 'finished', number: 20, leaderboard: { ...board, final: true } },
};
