// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
import { useContext, useEffect, useRef, useState } from 'react';
import { picture } from '../table.js';
import { taunts as plain } from './Nudge.jsx';
import { Face, Table } from './Person.jsx';

// A joining code, as the knob tells a big screen (engine/navigator.h): a square of modules,
// drawn with the four modules of white round it that a camera wants.
function Code({ code: { step, wifi, rows }, place, of }) {
  const dark = rows.flatMap((row, y) => [...row].map((module, x) => (module === '1' ? `M${x + 4} ${y + 4}h1v1h-1z` : ''))).join('');
  const side = rows.length + 8;
  return (
    <figure>
      <figcaption className="instruction">{of > 1 ? `${place + 1}. ${step}` : step}</figcaption>
      <svg viewBox={`0 0 ${side} ${side}`} shapeRendering="crispEdges">
        <path d={dark} />
      </svg>
      <p className="note">{!wifi ? 'On your home Wi-Fi' : place === 0 && of > 1 ? `“${wifi}”` : `on the Wi-Fi “${wifi}”`}</p>
    </figure>
  );
}

// Someone who would sooner not see things move is shown everyone standing where they are.
const still = matchMedia('(prefers-reduced-motion: reduce)').matches;

// Somewhere on the floor, each way from 0 to 1, away from where the others are or are going
// (`spots.at`, by seat): the emptiest of a few places picked at random. Without this they
// stood in heaps, on each other's names. The floor is wider than it is tall, and how far
// apart two places are is measured as it is on the screen.
function somewhere(spots, seat) {
  const wide = spots.floor ? spots.floor.clientWidth / Math.max(1, spots.floor.clientHeight) : 2;
  const others = Object.entries(spots.at).filter(([other]) => Number(other) !== seat).map(([, spot]) => spot);
  const room = place => Math.min(9, ...others.map(other => Math.hypot((place.x - other.x) * wide, place.y - other.y)));
  const places = Array.from({ length: 12 }, () => ({ x: Math.random(), y: Math.random() }));
  return (spots.at[seat] = places.reduce((best, place) => (room(place) > room(best) ? place : best)));
}

// Someone at the table, as the lobby shows them: their portrait, which is their selfie's
// larger picture where the knob has one (engine/faces.h), with their name under it. They
// wander about the floor while they wait. What they shout or think for the room, or the nudge
// they gave, is a bubble that goes about with them (`shout`, web/table.js). Someone whose
// phone has no page open has fallen asleep where they stood.
function Portrait({ seat, shout, spots }) {
  const { table, faces, away = [], taunts = plain } = useContext(Table);
  const asleep = away.includes(seat);

  // Where on the floor they are, each way from 0 to 1, and how long the walk there takes.
  const [at, setAt] = useState(() => ({ ...somewhere(spots, seat), secs: 0 }));
  useEffect(() => {
    if (asleep || still) return undefined;
    let timer = null;
    let from = at;
    // A stroll to somewhere else, at an amble that would cross the floor in about half a
    // minute, then a moment's rest and another.
    const stroll = () => {
      const to = somewhere(spots, seat);
      const secs = 3 + 30 * Math.hypot(to.x - from.x, to.y - from.y);
      from = to;
      setAt({ ...to, secs });
      timer = setTimeout(stroll, (secs + Math.random() * 4) * 1000);
    };
    timer = setTimeout(stroll, Math.random() * 3000);
    return () => clearTimeout(timer);
  }, [asleep]);

  const large = picture(faces?.[seat], true);
  const words = shout ? (shout.nudged === undefined ? shout.words : taunts[shout.line % taunts.length](table[shout.nudged] ?? '')) : asleep ? 'Zzz' : '';
  const thinking = shout ? shout.think : asleep;
  return (
    <div className={asleep ? 'wanderer asleep' : 'wanderer'} style={{ '--x': at.x, '--y': at.y, '--secs': `${at.secs}s` }}>
      {words && <p className={thinking ? 'bubble think' : 'bubble'}>{words}</p>}
      {large ? <img className="face" src={large} alt="" /> : <Face seat={seat} />}
      <span className="name">{table[seat]}</span>
    </div>
  );
}

// The lobby's floor, with everyone at the table on it. The portraits are as large as leaves
// them room to wander, which the stylesheet works out from how many across and down they
// would stand in rows.
function Floor() {
  const { table, shouts = {} } = useContext(Table);
  const spots = useRef({ at: {}, floor: null }); // Where each seat is, or is walking to, and the floor itself.
  if (table.length === 0) return null;
  const across = Math.ceil(Math.sqrt(table.length * 1.5));
  return (
    <div className="floor" ref={floor => void (spots.current.floor = floor)} style={{ '--across': across, '--down': Math.ceil(table.length / across) }}>
      {table.map((_, seat) => (
        <Portrait key={seat} seat={seat} shout={shouts[seat]} spots={spots.current} />
      ))}
    </div>
  );
}

// The box a phone says something for the room from, as a shout or a thought, which a big
// screen's lobby draws as a bubble from whoever said it. It is there only for someone at the
// table while there is a big screen. The knob takes one every two seconds from a seat
// (engine/table.h), so the buttons rest that long, as a nudge's does.
export function Shout() {
  const { you, screens = 0, act } = useContext(Table);
  const [words, setWords] = useState('');
  const [resting, setResting] = useState(false);
  if (!(you >= 0) || !screens) return null;

  const say = think => {
    if (!words.trim() || resting) return;
    act.shout(words.trim(), think);
    setWords('');
    setResting(true);
    setTimeout(() => setResting(false), 2200);
  };
  const shout = event => {
    event.preventDefault();
    say(false);
  };
  return (
    <section className="card">
      <h2 className="headline">Say it on the big screen</h2>
      <form className="row" onSubmit={shout}>
        <input className="field" value={words} maxLength={40} enterKeyHint="send" autoComplete="off" placeholder="Anything to say?" aria-label="What to say on the big screen" onChange={event => setWords(event.target.value)} />
        <button className="button">{resting ? 'Said!' : 'Shout'}</button>
        <button type="button" className="button second" onClick={() => say(true)}>
          Think
        </button>
      </form>
      <p className="note">It goes in a bubble by your picture for 20 seconds.</p>
    </section>
  );
}

// The big screen's lobby: what the room is shown while a table gathers, between games and at
// the start of a game that has one. The joining codes, where the knob tells them, are at the
// left and stay still to be scanned. Beside them is the floor, where everyone at the table
// wanders, and then `children`, which are the page's words for what is waited for. `under`
// goes under the codes, where there is room for something long, such as a leaderboard. The
// way back to being a phone is at the foot of the screen, and is the only thing on it to press.
export function Lobby({ under, children }) {
  const { codes = [], act } = useContext(Table);
  return (
    <div className="lobby">
      {(codes.length > 0 || under) && (
        <div className="aside">
          {codes.length > 0 && (
            <div className="codes">
              {codes.map((code, place) => (
                <Code key={place} code={code} place={place} of={codes.length} />
              ))}
            </div>
          )}
          {under}
        </div>
      )}
      <div className="room">
        <Floor />
        {children}
        <button type="button" className="button plain leave" onClick={() => act.display(false)}>
          Stop being the big screen
        </button>
      </div>
    </div>
  );
}
