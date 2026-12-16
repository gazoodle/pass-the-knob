// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The knob, for tools/playtest: tools/sim.mjs with the engine's clock in the driver's hands,
// worked through /dial/ws as the /dial page works it. It keeps what the engine says in the run's
// log and follows what the knob shows: the navigator's page, and the game that is running.
import { spawn } from 'node:child_process';
import { appendFileSync } from 'node:fs';
import { createInterface } from 'node:readline';

// The navigator's pages that carry a code, and what a phone's camera makes of each.
const codes = { 'the Wi-Fi code': 'wifi', "the page's code": 'page', 'the settings code': 'settings' };

export async function startKnob({ program, packs, port, seed, card, wifi, hidden, log }) {
  const env = { ...process.env, PORT: String(port), SEED: String(seed), CLOCK: 'driver', CARD: card, ...(wifi ? { WIFI: wifi } : {}), ...(hidden ? {} : { HIDDEN: 'no' }) };
  const server = spawn('node', [new URL('../sim.mjs', import.meta.url).pathname, program, packs], { env, stdio: ['ignore', 'pipe', 'pipe'] });
  const write = line => appendFileSync(log, `${line}\n`);
  server.stderr.on('data', chunk => write(`stderr: ${chunk}`));

  // The server says where it is once the engine has drawn its first frame.
  await new Promise((resolve, reject) => {
    server.on('exit', code => reject(new Error(`tools/sim.mjs stopped (${code}): see ${log}`)));
    createInterface({ input: server.stdout }).on('line', line => {
      write(`sim: ${line}`);
      if (line.startsWith('The knob is at')) resolve();
    });
  });

  const knob = {
    base: `http://localhost:${port}`,
    now: 0, // The engine's clock, which starts again at each power-up.
    page: 'the welcome', // The navigator's page, while no game is running.
    playing: null, // The title of the game that is running.
    powered: true,
    joined: 0, // Phones on the knob's own Wi-Fi.
    logs: [], // What the engine has logged, with when, for the report.
    events: [], // What the players notice, taken by whoever builds the next turn.

    // What a phone's camera finds on the knob's screen now: 'wifi', 'page', 'settings' or nothing.
    code() {
      return this.powered && !this.playing ? codes[this.page] : undefined;
    },
  };

  const socket = new WebSocket(`${knob.base.replace('http', 'ws')}/dial/ws`);
  await new Promise((resolve, reject) => ((socket.onopen = resolve), (socket.onerror = reject)));
  let synced = null;
  let framed = null;
  socket.onmessage = ({ data }) => {
    const space = (data + ' ').indexOf(' ');
    const [word, rest] = [data.slice(0, space), data.slice(space + 1)];
    if (word === 'synced') return synced?.();
    if (word === 'frame') return framed?.();
    if (word === 'off') {
      knob.powered = false;
      return write(`${knob.now}: the power is off`);
    }
    if (word !== 'log') return;

    write(`${knob.now}: ${rest}`);
    knob.logs.push({ at: knob.now, said: rest });
    const showing = rest.match(/^Showing (.+?), because/);
    if (showing) knob.page = showing[1];
    const starting = rest.match(/^(.+) is starting$/);
    if (starting) knob.playing = starting[1];
    if (/ has ended$/.test(rest)) knob.playing = null;
  };

  // Says a line to the engine and waits until it, and everything before it, is done.
  const tell = line =>
    new Promise(resolve => {
      synced = resolve;
      socket.send(line);
      socket.send('sync');
    });

  Object.assign(knob, {
    tell: line => (knob.powered ? tell(line) : Promise.resolve()),
    // Time passes for everyone. The engine fires whatever falls due on the way.
    async advance(ms) {
      knob.now += Math.round(ms);
      if (knob.powered) await tell(`time ${knob.now}`);
    },
    // A phone joins the knob's own Wi-Fi.
    async join() {
      knob.joined += 1;
      await knob.tell(`wifi ${knob.joined}`);
    },
    async cut(saving) {
      if (!knob.powered) return;
      socket.send(saving ? 'power cut saving' : 'power cut');
      while (knob.powered) await new Promise(resolve => setTimeout(resolve, 50));
    },
    // The plug goes back in: the knob starts again with its clock at nought, as a real one does.
    async on() {
      if (knob.powered) return;
      const up = new Promise(resolve => (framed = resolve));
      Object.assign(knob, { now: 0, page: 'the welcome', playing: null });
      socket.send('power on');
      await up;
      knob.powered = true;
      // Phones rejoin an open Wi-Fi they remember, as soon as it is back.
      await tell(`wifi ${knob.joined}`);
    },
    close() {
      socket.close();
      server.kill();
    },
  });
  return knob;
}
