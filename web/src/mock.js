// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Made-up states of the console's page, each shown by `?mock=<name>` (web/kit/useTable.js),
// with the worst table (web/kit/worst.js). They are what the page is looked at with.
import { worst } from '../kit/worst.js';

const games = [
  { name: 'yule', title: 'Would I Lie to Yule', description: 'Tell a story. One of you is making theirs up.' },
  { name: 'horserace', title: 'The horse race', description: 'Left, right, left, right. First past the post.' },
  { name: 'describe', title: 'Round the Houses', description: 'Describe it without saying it. In pairs, or each for themselves.' },
];
const picked = { name: 'horserace', title: 'The horse race' };
const none = { board: [], final: false, evening: [] };
// A joining code's modules. Not one a camera can read: it is here for its size and place.
const rows = Array.from({ length: 29 }, (_, y) => Array.from({ length: 29 }, (_, x) => ((x * 7 + y * 13 + x * y) % 3 ? '1' : '0')).join(''));
const codes = [
  { step: 'Join the Wi-Fi', wifi: 'Pass the Knob', rows },
  { step: 'Open the page', wifi: 'Pass the Knob', rows },
];
const ages = worst.table.map((_, seat) => (seat === 2 ? 7 : 0));
const seated = { ...worst, name: worst.table[worst.you], knob: 'The Knob', ages, picked: null, screens: 1, shouts: { 5: { seat: 5, think: false, words: 'Put the kettle on!' } } };

export const mocks = {
  // Nobody at the table, and this phone has no seat.
  empty: { ...worst, you: -1, name: '', marshal: -1, count: 0, table: [], faces: [], away: [], knob: 'The Knob', picked: null, leaderboard: none },
  // The table is full, and this phone has no seat.
  join: { ...seated, you: -1, name: '', leaderboard: none },
  // Someone who may be one of several people whose pages are closed, the longest name among them.
  returning: { ...seated, you: -1, name: '', away: [4, 9, 6], leaderboard: none },
  // Seated, with nobody the marshal yet.
  seated: { ...seated, marshal: -1, leaderboard: none },
  // Seated with a selfie, a game picked, and the evening's medals.
  picked: { ...seated, you: 1, name: worst.table[1], picked },
  // Seated, having asked to be the marshal.
  asking: { ...seated, marshal: -1, asking: worst.you, leaderboard: none },
  // The knob has gone quiet.
  lost: { ...seated, lost: true, leaderboard: none },
  biglost: { ...seated, you: -1, name: '', display: true, codes: [], lost: true, leaderboard: none },
  // Someone asks while there is a marshal: as the marshal sees it, as the table does, and as whoever asked does.
  handover: { ...seated, you: worst.marshal, asking: 7, ask: { by: 'marshal', short: 6, backed: false }, leaderboard: none },
  backing: { ...seated, asking: 7, ask: { by: 'marshal', short: 6, backed: false }, leaderboard: none },
  backed: { ...seated, asking: worst.you, ask: { by: 'wait', short: 1, backed: false }, leaderboard: none },
  // The marshal, with the games to pick from, a controller connected and the knob's holder named.
  marshal: { ...seated, marshal: worst.you, screens: 1, games, picked, knob: 'Great-aunt Maud', pads: worst.table.map((_, seat) => (seat === 0 ? 1 : -1)), controllers: [true, false, false, false] },
  // The marshal with no big screen, who is shown how to add one.
  noscreen: { ...seated, marshal: worst.you, screens: 0, games, power: { words: 'Battery half', bars: 2, usb: false }, leaderboard: none },
  // A go-ahead waited for (engine/table.h), which the console's page never has but every
  // game's does: as someone not ready, as someone ready, and as the marshal warned.
  unready: { ...seated, gate: { what: 'Start the next race', everyone: true, knob: false, waiting: [8, 9, 7], warned: false, back: false }, leaderboard: none },
  ready: { ...seated, gate: { what: 'Start the next race', everyone: true, knob: false, waiting: [9], warned: false, back: false }, leaderboard: none },
  go: { ...seated, marshal: worst.you, power: { words: 'On USB power', bars: 0, usb: true }, gate: { what: 'Start the next race', everyone: true, knob: false, waiting: [9, 7, 10], warned: true, back: true }, leaderboard: none },
  // A big screen with nobody there, showing both joining codes.
  big: { ...worst, you: -1, name: '', display: true, marshal: -1, count: 0, table: [], faces: [], away: [], knob: 'The Knob', codes, picked: null, leaderboard: none },
  // A big screen with a full table, one code, a game picked and the evening's medals.
  bigfull: { ...seated, you: -1, name: '', display: true, codes: codes.slice(1), picked },
  // A big screen with a few there: a shout as long as one may be, a thought and a nudge.
  bigfew: {
    ...seated, you: -1, name: '', display: true, marshal: -1, count: 4, table: worst.table.slice(7, 11), faces: worst.faces.slice(7, 11), away: [], codes, leaderboard: none,
    shouts: { 0: { seat: 0, think: false, words: 'WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW' }, 1: { seat: 1, think: true, words: 'Is it my go?' }, 3: { seat: 3, nudged: 2, line: 2 } },
  },
  // And with one person, whose portrait is as large as it gets.
  bigone: { ...seated, you: -1, name: '', display: true, marshal: -1, count: 1, table: ['Élodie'], faces: [worst.faces[1]], away: [], codes: [], leaderboard: none },
  // The practice round (web/kit/Practice.jsx): its question on the marshal's phone and on
  // another's, the longest thing the knob can say of a step, the tag while it is played, and
  // what next, with a big screen's view of a step.
  practiceask: { ...seated, marshal: worst.you, practice: { stage: 'ask', yes: true }, leaderboard: none },
  practiceasked: { ...seated, practice: { stage: 'ask', yes: false }, leaderboard: none },
  practicecoach: { ...seated, marshal: worst.you, practice: { stage: 'on', coach: 'Whoever holds the knob reads the question out, and then everyone answers on their own phone before the time runs out. Nobody says theirs aloud.' }, leaderboard: none },
  practicecoached: { ...seated, practice: { stage: 'on', coach: 'Twist to choose.' }, leaderboard: none },
  // The game standing still under the knob's menu (web/kit/Paused.jsx), on the marshal's
  // phone, on anyone else's and on a big screen.
  paused: { ...seated, marshal: worst.you, paused: true, leaderboard: none },
  pausedother: { ...seated, paused: true, leaderboard: none },
  bigpaused: { ...seated, you: -1, name: '', display: true, codes: [], paused: true, leaderboard: none },
  practising: { ...seated, practice: { stage: 'on' }, leaderboard: none },
  practiceover: { ...seated, marshal: worst.you, practice: { stage: 'over', choice: 0 }, leaderboard: none },
  bigcoach: { ...seated, you: -1, name: '', display: true, codes: [], practice: { stage: 'on', coach: 'Whoever holds the knob reads the question out, and then everyone answers on their own phone before the time runs out. Nobody says theirs aloud.' }, leaderboard: none },
};
