// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Made-up states of Would I Lie to Yule's page, each shown by `?mock=<name>`
// (web/kit/useTable.js), with the worst table (web/kit/worst.js): all twelve dealt in, and
// the longest question and story the game has. They are what the page is looked at with.
import { worst } from '../../../../web/kit/worst.js';

const everyone = worst.table.map((_, seat) => seat);
const none = { board: [], final: false, evening: [] };
const board = [9, 7, 8, 3, 1, 0, 2, 4, 5, 6, 10, 11].map((who, place) => ({ who, name: worst.table[who], points: [12, 9, 9, 7, 5, 4, 4, 3, 2, 1, 0, 0][place] }));
const game = { ...worst, page: 'yule', name: worst.table[worst.you], knob: 'The Knob', leaderboard: none, nudge: 0, nudger: '', taunt: 0 };
const round = {
  ...game,
  title: 'Kitchen incident',
  prompt: 'What went wrong the last time you tried to impress someone with food?',
  players: 12,
};
const truthful = { ...round, role: 'truthful', story: '' };
const bluffer = { ...round, role: 'bluffer', story: 'You made a cheesecake with salt instead of sugar, and everyone politely ate a slice before anyone said a word.' };
const watching = { ...round, role: 'spectator', story: '', players: 11 };
const slow = [9, 7, 4];
const read = { starts: 0, left: 0, total: 8000 };
const big = { you: -1, name: '', display: true, role: 'spectator', story: '' };
const scored = { ...round, leaderboard: { board, final: false, evening: [] } };

export const mocks = {
  // Nobody is seated at this phone, and then it is, with too few to play and with enough.
  join: { ...game, phase: 'lobby', you: -1, name: '' },
  few: { ...game, phase: 'lobby', you: 1, name: 'Al', count: 2, marshal: -1, table: ['J', 'Al'], faces: worst.faces.slice(0, 2), away: [] },
  lobby: { ...game, phase: 'lobby' },
  // The briefing: still reading, free to say ready, as the bluffer, and ready and nudging.
  reading: { ...truthful, phase: 'briefing', ready: false, readies: 0, waiting: everyone, countdown: { starts: 0, left: 6000, total: 8000 } },
  briefing: { ...truthful, phase: 'briefing', ready: false, readies: 8, waiting: [8, ...slow], countdown: read },
  bluffer: { ...bluffer, phase: 'briefing', ready: false, readies: 8, waiting: [8, ...slow], countdown: read },
  ready: { ...truthful, phase: 'briefing', ready: true, readies: 9, waiting: slow, countdown: read },
  allready: { ...truthful, phase: 'briefing', ready: true, readies: 12, waiting: [], countdown: read },
  // Someone who sat down after the deal watches the round.
  watching: { ...watching, phase: 'briefing', ready: false, readies: 3, waiting: everyone.slice(3, 11) },
  // The stories: someone else's, with the part folded away, and this phone's own.
  stories: { ...bluffer, phase: 'stories', speaker: 9, speaking: false, turn: 1 },
  myturn: { ...truthful, phase: 'stories', speaker: 8, speaking: true, turn: 11 },
  // The vote: choosing, and then waiting for the rest.
  voting: { ...truthful, phase: 'voting', votes: 2, voted: false, waiting: everyone.slice(2), suspects: everyone.filter(seat => seat !== 8) },
  voted: { ...truthful, phase: 'voting', votes: 9, voted: true, waiting: slow, suspects: [] },
  // The reveal, each way it can go for a phone.
  right: { ...scored, phase: 'reveal', culprit: 9, verdict: 'right', fooled: 2 },
  wrong: { ...scored, phase: 'reveal', culprit: 7, verdict: 'wrong', fooled: 2 },
  fooled: { ...scored, phase: 'reveal', culprit: 8, verdict: 'bluffer', fooled: 11 },
  nobody: { ...scored, phase: 'reveal', culprit: 8, verdict: 'bluffer', fooled: 0 },
  finished: { ...game, phase: 'finished', nudge: 4, leaderboard: { board, final: true, evening: [] } },
  // The big screen: what a phone with no seat is told, with `display` set.
  biglobby: { ...game, ...big, phase: 'lobby' },
  bigbriefing: { ...round, ...big, phase: 'briefing', ready: false, readies: 9, waiting: slow, playing: everyone },
  bigstories: { ...round, ...big, phase: 'stories', speaker: 8, speaking: false, turn: 3, playing: everyone },
  bigvoting: { ...round, ...big, phase: 'voting', votes: 9, voted: false, waiting: slow, suspects: [] },
  bigreveal: { ...scored, ...big, phase: 'reveal', culprit: 9, verdict: 'none', fooled: 6, caught: [0, 1, 2, 3, 4], taken_in: [5, 6, 7, 8, 10, 11] },
  bignobody: { ...scored, ...big, phase: 'reveal', culprit: 9, verdict: 'none', fooled: 0, caught: [], taken_in: [] },
  bigfinished: { ...game, ...big, phase: 'finished', leaderboard: { board, final: true, evening: [] } },
};
