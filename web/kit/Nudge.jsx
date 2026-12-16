// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A nudge, in every game and between games: a button that gives one to whoever keeps the
// table waiting, and what their phone does about it, which is a rude noise and a line of
// words. The table carries it (engine/table.h).
import { useContext, useEffect, useRef, useState } from 'react';
import { Table } from './Person.jsx';
import { audio } from './Play.jsx';
import { farts, playFart } from './farts.js';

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

// Start somewhere different on each phone, then work through the whole
// repertoire. A phone whose audio is still locked can still buzz.
let next = Math.floor(Math.random() * farts.length);
let sounding = false;
function raspberry() {
  navigator.vibrate?.([120, 60, 200]);
  // The long one outlasts the nudge cooldown. Let it finish while later
  // nudges still buzz and show their messages.
  if (audio.state !== 'running' || sounding) return;
  const source = playFart(audio, farts[next++ % farts.length]);
  sounding = true;
  source.onended = () => {
    sounding = false;
  };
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
