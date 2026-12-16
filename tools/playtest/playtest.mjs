// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// tools/playtest: a table of invented people, each played by Claude, plays a game on the knob in
// tools/sim, with their own phones and the big screen, and says afterwards what confused or
// pleased them. README.md beside this says how to run it and what it can and can't find.
//
// Each round, everyone at the table decides at once from what they can see. Their actions are
// carried out in turn, whoever holds the knob first, and the engine's clock moves on by as long
// as the slowest action takes a person. While they decide, the engine's time stands still.
import { execFileSync } from 'node:child_process';
import { mkdirSync, mkdtempSync, readFileSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { parseArgs } from 'node:util';
import { startKnob } from './knob.mjs';
import { openBrowsers } from './phones.mjs';
import { makePlayers, takes } from './players.mjs';
import { debrief, writeReport } from './report.mjs';

const here = new URL('.', import.meta.url).pathname;
const root = join(here, '../..');
const { values: options } = parseArgs({
  options: {
    game: { type: 'string' },
    table: { type: 'string', default: join(here, 'tables/family.json') },
    knowing: { type: 'boolean', default: false },
    after: { type: 'string' },
    calls: { type: 'string', default: '1200' },
    minutes: { type: 'string', default: '120' },
    seed: { type: 'string', default: '1' },
    port: { type: 'string', default: '8120' },
    effort: { type: 'string', default: 'medium' },
    'power-cut': { type: 'string' },
    'home-network': { type: 'boolean', default: false },
    dry: { type: 'boolean', default: false },
    program: { type: 'string' },
  },
});
if (!options.game || !options.program) throw new Error('usage: tools/playtest/run --game <name> [options]: see tools/playtest/README.md');

// The game, as its pack names it.
const pack = join(root, 'build/packs', `${options.game}.pack`);
const fromPack = name => execFileSync('tar', ['-xOf', pack, `./${name}`]).toString().trim();
const title = fromPack('title');
const description = fromPack('description');
// Hidden games are left out, as a knob leaves them, unless this is one.
const hidden = execFileSync('tar', ['-tf', pack]).toString().split('\n').includes('./hidden');

const table = JSON.parse(readFileSync(options.table, 'utf8'));
const cap = { calls: Number(options.calls), ms: Number(options.minutes) * 60_000 };
const count = { calls: 0, input: 0, output: 0 };
const [cutAtMinute, cutSaving] = (options['power-cut'] ?? '').split(',');
let cutAt = cutAtMinute ? Number(cutAtMinute) * 60_000 : Infinity; // Infinity once it has happened.

// The run's folder, which keeps everything it saw.
const stamp = new Date().toISOString().slice(0, 16).replace(/[:T]/g, '-');
const folder = join(root, 'build/playtest', `${stamp}-${options.game}-${options.knowing || options.after ? 'knowing' : 'first'}${options.dry ? '-dry' : ''}`);
mkdirSync(join(folder, 'pictures'), { recursive: true });

// What the players are told about the evening. Newcomers get nothing but the game's name.
const helpText = () =>
  readFileSync(join(root, 'os/main/help.html'), 'utf8')
    .replace(/<(style|script)[\s\S]*?<\/\1>/g, '')
    .replace(/<[^>]+>/g, ' ')
    .replace(/\s+/g, ' ')
    .trim();
const before = options.after ? JSON.parse(readFileSync(join(options.after, 'debriefs.json'), 'utf8')) : {};
const holder0 = table.people.find(person => person.holds) ?? table.people[0];
const setting =
  options.knowing || options.after
    ? `You have all played on this console before. This is its help page, which you have read:\n${helpText()}\n\nTonight the table is playing ${title}: ${description}`
    : `Nobody at the table has seen this console before. ${holder0.name} has put the knob on the table and said: "Let's play ${title} on this." ${description}${table.bigScreen ? ' A television on the wall can show things from it.' : ''}`;

const faults = [];
const rounds = [];
let evening = 0; // The engine's milliseconds since the run began, across power cuts.
const clock = () => `${String(Math.floor(evening / 60_000)).padStart(2, '0')}:${String(Math.floor(evening / 1000) % 60).padStart(2, '0')}`;
const knob = await startKnob({
  program: options.program,
  packs: join(root, 'build/packs'),
  port: Number(options.port),
  seed: Number(options.seed),
  card: mkdtempSync(join(tmpdir(), 'pass-the-knob-playtest-card-')),
  wifi: options['home-network'] ? '' : 'Pass the Knob',
  hidden,
  log: join(folder, 'knob.log'),
});
// A page's fault is kept with when it came. One around a power cut is expected, and says so.
// Phones find the knob again on this computer's clock, not the engine's, so both are asked.
const powerChanged = { wall: -Infinity, evening: -Infinity }; // When the power last went or came back.
const nearCut = () => !knob.powered || (Date.now() - powerChanged.wall < 10_000 && evening - powerChanged.evening < 30_000);
// Knob OS serves these itself, and tools/sim.mjs doesn't, so a miss there is the simulator's.
const theOs = /\/config\/state|\/about\)/;
const fault = text =>
  faults.push(`${clock()} ${text}${nearCut() ? ' (around a power cut, so expected)' : theOs.test(text) ? " (Knob OS serves this and the simulator doesn't, so it isn't the game's fault)" : ''}`);
const browsers = await openBrowsers({ base: knob.base, people: table.people, bigScreen: table.bigScreen, fault });
const players = makePlayers({ people: table.people, setting, dry: options.dry, effort: options.effort, count });
for (const player of players) if (before[player.name]) player.memory.push(`Last time you played, afterwards you said: ${JSON.stringify(before[player.name])}`);

let holder = holder0.name;
// When the holder last held the knob up: the table can see its screen for a while after.
let heldUp = -Infinity;
const canSee = player => player.name === holder || evening - heldUp <= 15_000;
let plugOutAt = null;
const started = Date.now();
const tellAll = (line, except) => players.forEach(player => player.name !== except && player.memory.push(line));
const by = name => players.find(player => player.name.toLowerCase() === String(name).trim().toLowerCase());

// The power goes. Whoever holds the knob sees it go dark; everyone else sees only their phone.
async function cut(saving, why) {
  if (!knob.powered) return;
  await knob.cut(saving);
  Object.assign(powerChanged, { wall: Date.now(), evening });
  plugOutAt = evening;
  players.find(player => player.name === holder).memory.push(`${clock()} ${why}: the knob's screen went dark.`);
}

const swipes = { left: [260, 180, 100, 180], right: [100, 180, 260, 180], up: [180, 260, 180, 100], down: [180, 100, 180, 260] };
const onKnob = {
  twist_knob: action => `turn ${action.clicks}`,
  tap_knob: action => `tap ${action.x} ${action.y}`,
  hold_knob: action => `hold ${action.x} ${action.y}`,
  swipe_knob: action => `swipe ${swipes[action.direction].join(' ')}`,
};

// One action, carried out. Says what happened, in the player's own memory's words.
async function perform(player, action) {
  if (action.tool in onKnob) {
    if (player.name !== holder) return `You aren't holding the knob: ${holder} is.`;
    if (!knob.powered) return "Nothing happens: the knob's screen is dark.";
    await knob.tell(onKnob[action.tool](action));
    return 'Done.';
  }
  const joinWifi = async joined => {
    if (player.onWifi) return "Your phone is already on the knob's Wi-Fi.";
    player.onWifi = true;
    await knob.join();
    return joined;
  };
  // What a phone does with a code its camera has found.
  const scanned = async code => {
    if (code === 'settings') return "It offers to open the knob's settings, which this playtest leaves out. You decide not to.";
    if (code === 'wifi') return joinWifi('Your phone asks to join the Wi-Fi network "Pass the Knob", you say yes, and it joins.');
    if (!options['home-network'] && !player.onWifi) return "Your phone offers to open a web page, but it won't load: the page is on the knob's Wi-Fi, and your phone isn't.";
    await browsers.open(player.name, '/');
    return "Your phone opened the knob's page.";
  };
  const act = {
    pass_knob: async () => {
      if (player.name !== holder) return `You aren't holding the knob: ${holder} is.`;
      const to = by(action.to);
      if (!to || to === player) return `There is nobody called ${action.to} to pass it to.`;
      // Yule's run of 2026-12-14 ended waiting for someone who had left and been handed the knob.
      if (to.finished) return `${to.name} has stopped playing and won't take it.`;
      holder = to.name;
      heldUp = -Infinity;
      tellAll(`${clock()} ${player.name} handed the knob to ${to.name}.`, player.name);
      return `You handed the knob to ${to.name}.`;
    },
    show_knob: async () => {
      if (player.name !== holder) return `You aren't holding the knob: ${holder} is.`;
      heldUp = evening;
      tellAll(`${clock()} ${player.name} held the knob up so everyone could see its screen.`, player.name);
      return 'You held the knob up so everyone can see it.';
    },
    unplug_knob: async () => {
      if (player.name !== holder) return `You can't reach the cable: ${holder} has the knob.`;
      await cut(Math.random() < 0.5, 'You pulled the cable out');
      return 'The cable came out.';
    },
    scan_code: async () => {
      if (!player.phone) return 'You have no phone.';
      if (!canSee(player)) return `You can't see the knob's screen well enough to scan it: ${holder} has it.`;
      const code = knob.code();
      if (!code) return knob.powered ? "Your camera finds no code on the knob's screen." : "The knob's screen is dark.";
      return scanned(code);
    },
    // The big screen shows the joining codes too, and anyone can scan those from their chair.
    scan_television: async () => {
      if (!player.phone) return 'You have no phone.';
      if (!table.bigScreen) return 'There is no television.';
      const codes = await browsers.bigScreenCodes();
      if (!codes.length) return 'Your camera finds no code on the television.';
      return scanned(codes[action.code - 1] ?? codes[0]);
    },
    join_wifi: async () => {
      if (!player.phone) return 'You have no phone.';
      if (options['home-network'] || action.name.trim().toLowerCase() !== 'pass the knob') return `Your phone finds no network called "${action.name}". Its list has ${options['home-network'] ? 'only the home network, which it is on' : '"Pass the Knob" and the home network'}.`;
      return joinWifi('Your phone joins the Wi-Fi network "Pass the Knob".');
    },
    say: async () => {
      tellAll(`${clock()} ${player.name} said: "${action.words}"`, player.name);
      return 'You said it.';
    },
    think: async () => '',
    wait: async () => '',
    done: async () => {
      player.finished = action.why;
      tellAll(`${clock()} ${player.name} has stopped playing.`, player.name);
      // Nobody who has given up keeps the knob: it goes down in front of someone still playing.
      const at = players.indexOf(player);
      const next = [...players.slice(at + 1), ...players.slice(0, at)].find(other => !other.finished);
      if (player.name !== holder || !next) return '';
      holder = next.name;
      heldUp = -Infinity;
      tellAll(`${clock()} ${player.name} put the knob down in front of ${next.name}.`, player.name);
      return `You put the knob down in front of ${next.name}.`;
    },
  }[action.tool];
  if (act) return act();
  if (!player.phone) return 'You have no phone.';
  return browsers.act(player.name, action);
}

const describe = action => {
  const { tool, ...rest } = action;
  return `${tool}${Object.keys(rest).length ? ` ${JSON.stringify(rest)}` : ''}`;
};
const image = (picture, type) => ({ type: 'image', source: { type: 'base64', media_type: type, data: picture.toString('base64') } });

// What a player sees now.
async function view(player, round, dial, big) {
  const content = [{ type: 'text', text: `It is ${clock()} into the evening.` }];
  const holding = player.name === holder;
  if (!knob.powered) content.push({ type: 'text', text: holding ? "You are holding the knob. Its screen is dark." : `${holder} is holding the knob.` });
  else if (holding) content.push({ type: 'text', text: 'You are holding the knob. Its screen now:' }, image(dial, 'image/png'));
  else if (canSee(player)) content.push({ type: 'text', text: `${holder} is holding the knob up so everyone can see it. Its screen now:` }, image(dial, 'image/png'));
  else content.push({ type: 'text', text: `${holder} is holding the knob, so you can't see its screen well.` });

  let phone = { open: false, controls: [] };
  if (player.phone) {
    phone = await browsers.phone(player.name, player.reads ?? 200);
    if (!phone.open) content.push({ type: 'text', text: "Your phone's camera is open, ready to scan a code." });
    else {
      writeFileSync(join(folder, 'pictures', `r${round}-${player.name}.jpg`), phone.picture);
      content.push(
        { type: 'text', text: 'Your phone now:' },
        image(phone.picture, 'image/jpeg'),
        { type: 'text', text: `The words on it, as far as you read: ${phone.text}\n\nWhat you can press or type in on it:\n${phone.controls.join('\n') || '(nothing)'}` },
      );
    }
  }
  if (big) {
    if (big.mark !== player.seen.big) content.push({ type: 'text', text: 'The television, which everyone can see, now shows:' }, image(big.picture, 'image/jpeg'));
    else content.push({ type: 'text', text: "The television hasn't changed." });
    player.seen.big = big.mark;
  }
  const next = players[(players.findIndex(other => other.name === holder) + 1) % players.length].name;
  return { content, holding, phoneOpen: phone.open, controls: phone.controls ?? [], next };
}

let cutShort = null;
let round = 0;
try {
  while (players.some(player => !player.finished)) {
    const active = players.filter(player => !player.finished);
    if (count.calls + active.filter(player => (player.freeAt ?? 0) <= evening).length > cap.calls) {
      cutShort = `the cap of ${cap.calls} model calls`;
      break;
    }
    if (Date.now() - started > cap.ms) {
      cutShort = `the cap of ${options.minutes} minutes`;
      break;
    }
    // Each person has their own time. The evening moves on to when the first of them is free,
    // and only those who are free then are asked what they do next. So whoever taps the knob
    // is asked again a second later, while someone in the middle of a sentence is not. Until
    // 2026-12-15 everyone acted at once and the evening moved on by the slowest of them, so
    // every tap cost the twenty seconds someone else spent talking, and a game that is a tap
    // a question looked as slow as one that was nine.
    const sooner = Math.max(Math.min(...active.map(player => player.freeAt ?? 0)) - evening, 0);
    if (sooner > 0) {
      await knob.advance(sooner);
      await browsers.advance(sooner);
      evening += sooner;
      if (evening >= cutAt) {
        cutAt = Infinity;
        await cut(cutSaving === 'saving', 'The USB cable came out as the knob was moved');
      }
      if (plugOutAt !== null && evening - plugOutAt >= 15_000) {
        await knob.on();
        Object.assign(powerChanged, { wall: Date.now(), evening });
        plugOutAt = null;
        tellAll(`${clock()} ${holder} noticed the knob's cable had come out, and pushed it back in.`);
        await new Promise(resolve => setTimeout(resolve, 5000)); // The phones' pages find the knob again.
      }
    }
    const free = active.filter(player => (player.freeAt ?? 0) <= evening);
    round += 1;

    // What can be seen, once for all of them, then each decides.
    await browsers.settle();
    const dial = knob.powered ? await browsers.knob() : null;
    if (dial) writeFileSync(join(folder, 'pictures', `r${round}-knob.png`), dial);
    const big = await browsers.bigScreen();
    if (big?.changed) writeFileSync(join(folder, 'pictures', `r${round}-tv.jpg`), big.picture);
    const views = [];
    for (const player of free) views.push(await view(player, round, dial, big));
    const chosen = await Promise.all(free.map((player, index) => player.turn(views[index])));

    // Whoever holds the knob goes first, as their hand is already on it. What someone does
    // takes them as long as its parts do, one after another, and never no time at all.
    const order = free.map((player, index) => [player, chosen[index]]).sort(([a], [b]) => (b.name === holder) - (a.name === holder));
    for (const [player, actions] of order) {
      player.freeAt = evening + Math.max(1000, actions.slice(0, 4).reduce((sum, action) => sum + (takes[action.tool]?.(action) ?? 1000), 0));
      for (const action of actions.slice(0, 4)) {
        const result = await perform(player, action);
        const line = `r${round} ${clock()} ${player.name}: ${describe(action)}${result ? ` → ${result}` : ''}`;
        rounds.push(line);
        console.log(line);
        if (action.tool === 'think') player.memory.push(`${clock()} You thought: ${action.thought}`);
        else player.memory.push(`${clock()} You did ${describe(action)}${result ? `: ${result}` : ''}`);
      }
    }
  }
} finally {
  writeFileSync(join(folder, 'rounds.txt'), `${rounds.join('\n')}\n`);
  writeFileSync(join(folder, 'faults.txt'), `${faults.join('\n')}\n`);
  await browsers.close();
  knob.close();
}

// Afterwards: what each says, and the report.
const debriefs = {};
if (!options.dry) {
  await Promise.all(players.map(async player => (debriefs[player.name] = await debrief(player, count))));
  writeFileSync(join(folder, 'debriefs.json'), JSON.stringify(debriefs, null, 2));
  const run = `${title}, ${options.knowing || options.after ? 'played by people who know the console' : 'met for the first time'}, ${round} rounds, ${clock()} of the engine's time${cutShort ? `, cut short by ${cutShort}` : ''}${cutAtMinute ? `, with the power cut at ${cutAtMinute} minutes` : ''}.`;
  writeFileSync(join(folder, 'report.md'), await writeReport({ run, people: table.people, rounds, debriefs, logs: knob.logs, faults }, count));
}
const summary = { game: options.game, rounds: round, evening: clock(), calls: count.calls, inputTokens: count.input, outputTokens: count.output, cutShort, folder };
writeFileSync(join(folder, 'run.json'), JSON.stringify({ ...summary, options }, null, 2));
console.log(`\n${cutShort ? `Cut short by ${cutShort}. ` : ''}${round} rounds, ${count.calls} model calls. Everything is in ${folder}`);
