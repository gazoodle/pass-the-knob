// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A nudge, in every game and between games: a button that gives one to whoever keeps the
// table waiting, and what their phone does about it, which is a rude noise and a line of
// words. The table carries it (engine/table.h).
import { useContext, useEffect, useRef, useState } from 'react';
import { Table } from './Person.jsx';
import { audio } from './Play.jsx';

// What is said to whoever is nudged. A nudge carries the number of its line, so both phones
// have the same words. A game adds its own after these (<Page taunts>), and none is ever
// taken away or moved.
export const taunts = [
  name => `Come on, ${name}.`,
  name => `${name}, we’re all waiting for you.`,
  name => `Wake up, ${name}!`,
  name => `Any time now, ${name}.`,
  name => `Has anyone seen ${name}?`,
  name => `${name}, we haven’t got all day.`,
  name => `Hurry up, ${name}!`,
  name => `Is ${name} still with us?`,
];

// The noises. Each is a sawtooth sliding from one pitch to another (Hz), its loudness chopped
// by a square wave that changes speed, through a muffling filter, in one or more bursts
// (seconds). Synthesised so that no sound file has to fit on the knob.
const noises = [
  { tone: [130, 42], flutter: [30, 13], muffle: 700, bursts: [0.8] }, // The classic.
  { tone: [320, 520], flutter: [55, 70], muffle: 1800, bursts: [0.28] }, // The squeaker.
  { tone: [70, 34], flutter: [18, 7], muffle: 450, bursts: [1.7] }, // The long rumbler.
  { tone: [150, 110], flutter: [38, 30], muffle: 900, bursts: [0.12, 0.1, 0.16, 0.45] }, // The stutterer.
  { tone: [95, 210], flutter: [22, 46], muffle: 1100, bursts: [0.55] }, // The question.
  { tone: [240, 60], flutter: [60, 9], muffle: 1300, bursts: [1.1] }, // The deflating balloon.
  { tone: [110, 80], flutter: [26, 20], muffle: 600, bursts: [0.2, 0.9] }, // The false start.
];
let next = Math.floor(Math.random() * noises.length);

function burst(noise, start, length) {
  const wobble = 0.85 + Math.random() * 0.3; // Never quite the same twice.
  const tone = audio.createOscillator();
  tone.type = 'sawtooth';
  tone.frequency.setValueAtTime(noise.tone[0] * wobble, start);
  tone.frequency.exponentialRampToValueAtTime(noise.tone[1] * wobble, start + length);

  const flutter = audio.createOscillator();
  flutter.type = 'square';
  flutter.frequency.setValueAtTime(noise.flutter[0], start);
  flutter.frequency.linearRampToValueAtTime(noise.flutter[1], start + length);
  const depth = audio.createGain();
  depth.gain.value = 0.45;

  const muffle = audio.createBiquadFilter();
  muffle.type = 'lowpass';
  muffle.frequency.value = noise.muffle;

  const loudness = audio.createGain();
  loudness.gain.setValueAtTime(0.0001, start);
  loudness.gain.linearRampToValueAtTime(0.5, start + 0.02);
  loudness.gain.exponentialRampToValueAtTime(0.01, start + length);

  flutter.connect(depth).connect(loudness.gain);
  tone.connect(muffle).connect(loudness).connect(audio.destination);
  tone.start(start);
  flutter.start(start);
  tone.stop(start + length);
  flutter.stop(start + length);
}

// A different noise each time, working through the repertoire. A phone that can't make it,
// because its page has not been touched yet, still buzzes.
function raspberry() {
  navigator.vibrate?.([120, 60, 200]);
  if (audio.state !== 'running') return;
  const noise = noises[next++ % noises.length];
  let start = audio.currentTime;
  for (const length of noise.bursts) {
    burst(noise, start, length);
    start += length + 0.07;
  }
}

// A browser makes no sound until its page has been touched, so the first touch anywhere
// opens the door. Page does this.
export function useSound() {
  useEffect(() => {
    const unlock = () => {
      audio.resume().catch(() => {});
      // An iPhone otherwise obeys its silent switch, which would spoil the nudge.
      if (navigator.audioSession) navigator.audioSession.type = 'playback';
    };
    addEventListener('pointerdown', unlock, { once: true });
    return () => removeEventListener('pointerdown', unlock);
  }, []);
}

// The button that nudges whoever is in a seat. `line` is which taunt goes with it, for a
// page that is showing one, and otherwise it is any. With `named` it says who. The knob
// takes one nudge every two seconds for each victim, so the button rests that long.
export function Nudge({ seat, line, named = false }) {
  const { table, taunts: lines = taunts, act } = useContext(Table);
  const [resting, setResting] = useState(false);
  const press = () => {
    if (resting) return;
    act.nudge(seat, line ?? Math.floor(Math.random() * lines.length));
    setResting(true);
    setTimeout(() => setResting(false), 2200);
  };
  return (
    <button type="button" className="button second small" onClick={press}>
      {resting ? 'Nudged!' : named ? `Nudge ${table[seat]}` : 'Nudge'}
    </button>
  );
}

// A button for each of the others at the table, for a lobby, where nothing says who is
// keeping anyone waiting. Only someone at the table can nudge.
export function Nudges() {
  const { you, table } = useContext(Table);
  const others = table.map((_, seat) => seat).filter(seat => seat !== you);
  if (!(you >= 0) || others.length === 0) return null;
  return (
    <section className="card">
      <h2 className="headline">Give someone a nudge</h2>
      <div className="row">
        {others.map(seat => (
          <Nudge key={seat} seat={seat} named />
        ))}
      </div>
    </section>
  );
}

// What a phone does when it is nudged: the noise, and for a few seconds who did it and what
// they said. Page puts it on every player's page.
export function Nudged() {
  const { nudge: count, nudger, taunt = 0, name, taunts: lines = taunts } = useContext(Table);
  const seen = useRef(null);
  const [said, setSaid] = useState(null);
  useEffect(() => {
    if (count === undefined) return undefined;
    const before = seen.current;
    seen.current = count;
    // The first count read is where things stood when the page opened, not a new nudge.
    if (before === null || count <= before) return undefined;
    raspberry();
    setSaid(`${nudger}: ${lines[taunt % lines.length](name)}${count >= 3 ? ` That’s ${count} nudges today.` : ''}`);
    const timer = setTimeout(() => setSaid(null), 3500);
    return () => clearTimeout(timer);
  }, [count]);
  return said && (
    <div className="nudged" role="alert">
      {said}
    </div>
  );
}
