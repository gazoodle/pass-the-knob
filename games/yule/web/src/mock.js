// Made-up games for looking at each screen in development: `npm run dev`, then `?mock=<name>`.
const table = ['Rowan', 'Hazel', 'Ash', 'Bramble', 'Cedar'];
const scores = table.map((name, index) => ({ name, score: [3, 5, 1, 5, 0][index] }));
const round = {
  scores,
  taunt: 0,
  count: 5,
  you: 0,
  name: 'Rowan',
  table,
  nudge: 0,
  nudger: '',
  title: 'Kitchen incident',
  prompt: 'What went wrong the last time you tried to impress someone with food?',
  players: 5,
};
const truthful = { ...round, role: 'truthful', story: '' };
const bluffer = {
  ...round,
  role: 'bluffer',
  story: 'You made a cheesecake with salt instead of sugar, and everyone politely ate a slice.',
};
const slow = [
  { seat: 1, name: 'Hazel' },
  { seat: 3, name: 'Bramble' },
];

export const states = {
  join: { phase: 'lobby', count: 2, you: -1, name: '', table: ['Hazel', 'Ash'] },
  lobby: { phase: 'lobby', count: 5, you: 0, name: 'Rowan', table, nudge: 0, nudger: '' },
  briefing: { ...truthful, phase: 'briefing', ready: false, readies: 1, waiting: [{ seat: 0, name: 'Rowan' }, ...slow] },
  bluffer: { ...bluffer, phase: 'briefing', ready: false, readies: 1, waiting: [{ seat: 0, name: 'Rowan' }, ...slow] },
  ready: { ...truthful, phase: 'briefing', ready: true, readies: 3, waiting: slow },
  stories: { ...bluffer, phase: 'stories', speaker: 'Hazel', speaking: false, turn: 1 },
  myturn: { ...truthful, phase: 'stories', speaker: 'Rowan', speaking: true, turn: 3 },
  voting: {
    ...truthful,
    phase: 'voting',
    votes: 2,
    voted: false,
    waiting: slow,
    suspects: table.slice(1).map((name, index) => ({ seat: index + 1, name })),
  },
  voted: { ...truthful, phase: 'voting', votes: 3, voted: true, waiting: slow, suspects: [] },
  right: { ...round, phase: 'reveal', culprit: 'Hazel', verdict: 'right', fooled: 2 },
  wrong: { ...round, phase: 'reveal', culprit: 'Hazel', verdict: 'wrong', fooled: 2 },
  fooled: { ...round, phase: 'reveal', culprit: 'Rowan', verdict: 'bluffer', fooled: 4 },
  // The big screen: what a phone with no seat is told, with `display` set.
  biglobby: { phase: 'lobby', count: 5, you: -1, name: '', table, display: true },
  bigvoting: { ...round, you: -1, name: '', role: 'spectator', story: '', phase: 'voting', votes: 3, voted: false, waiting: slow, suspects: [], display: true },
  bigreveal: { ...round, you: -1, name: '', phase: 'reveal', culprit: 'Hazel', verdict: 'none', fooled: 2, caught: ['Rowan', 'Ash'], taken_in: ['Bramble', 'Cedar'], display: true },
  finished: {
    phase: 'finished',
    count: 5,
    you: 0,
    name: 'Rowan',
    table,
    nudge: 4,
    scores,
  },
};
