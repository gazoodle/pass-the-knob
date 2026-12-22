// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The worst table: the one that breaks a layout (docs/look-and-feel.md). Twelve seats, which
// is as many as there are, with names from one letter to the sixteen a name may have, the
// widest letters, an accent and an emoji. Some have selfies and one's page is closed. Every
// page is looked at with it, in the shape web/table.js gives a page. The people are invented.

// A stand-in for a selfie: a drawn head and shoulders, so that it is plainly not a photograph.
const drawn = (ground, skin) =>
  'data:image/svg+xml,' +
  encodeURIComponent(
    `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64"><rect width="64" height="64" fill="${ground}"/>` +
      `<circle cx="32" cy="26" r="13" fill="${skin}"/><ellipse cx="32" cy="62" rx="22" ry="18" fill="${skin}"/></svg>`,
  );

const table = ['J', 'Al', 'Priya', 'Élodie', 'Arthur', 'Grandma Jo', '🦖 Rex', 'xX_Poop_Lord_Xx', 'Wolfeschlegelste', 'WWWWWWWWWWWWWWWW', 'Bartholomew Rex', 'iiiiiiiiiiiiiiii'];
const faces = table.map((_, seat) => (seat % 3 === 1 ? drawn(['#7a2e4d', '#2e6b5a', '#8a6a1f', '#3c4f9c'][(seat - 1) / 3], ['#f1c9a5', '#8d5a3b', '#e0a878', '#5b3a29'][(seat - 1) / 3]) : ''));

export const worst = {
  page: '',
  you: 8,
  marshal: 2,
  asking: -1,
  count: table.length,
  table,
  faces,
  away: [4],
  phoneless: [5, 6],
  // Games the knob has kept (engine/records.h), as the marshal's page is told them: two on a
  // day, the longest names, a pair, a game nobody scored in and one with no date.
  records: {
    from: 0,
    more: true,
    games: [
      { at: 1797800005000, zone: 60, game: 'Would I Lie to Yule', scores: { board: [{ who: 9, name: table[9], points: 1280 }, { who: 7, also: 3, name: `${table[7]} & ${table[3]}`, points: 96 }, { who: 0, name: table[0], points: 0 }] } },
      { at: 1797796400000, zone: 60, game: 'How Much of a Knob?', scores: { board: [{ who: 8, name: table[8], points: 7 }, { who: 1, name: table[1], points: 7 }] } },
      { at: 1797700000000, zone: 0, game: 'Trivia', scores: { board: [{ who: 2, name: table[2], points: 0 }] } },
      { at: 0, zone: 0, game: 'The horse race', scores: { board: [{ who: -1, name: 'Dobbin', points: 3 }, { who: 5, name: table[5], points: 1 }] } },
    ],
  },
  power: { words: 'Battery low', bars: 1, usb: false },
  display: false,
  leaderboard: {
    final: true,
    // A game's: big and small scores, a tie, a pair, whoever holds the knob (who has no
    // seat) and an entrant the game made up.
    board: [
      { who: 9, name: table[9], points: 1280 },
      { who: 7, also: 3, name: `${table[7]} & ${table[3]}`, points: 96 },
      { who: 8, name: table[8], points: 96 },
      { who: -1, name: 'Whoever has it', points: 40 },
      { who: 1, name: table[1], points: 7 },
      { who: -1, name: 'Dobbin', points: 3 },
      { who: 0, name: table[0], points: 0 },
    ],
    // The evening's: medals, several of one kind, and somebody with none.
    evening: [
      { who: 8, name: table[8], gold: 3, silver: 12, bronze: 1 },
      { who: 5, name: table[5], gold: 1, silver: 0, bronze: 2 },
      { who: 0, name: table[0], gold: 0, silver: 1, bronze: 0 },
      { who: 6, name: table[6], gold: 0, silver: 0, bronze: 1 },
      { who: 11, name: table[11], gold: 0, silver: 0, bronze: 0 },
    ],
  },
};
