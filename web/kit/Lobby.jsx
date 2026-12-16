// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import { useContext, useEffect, useLayoutEffect, useRef, useState } from 'react';
import { picture } from '../table.js';
import { taunts as plain } from './Nudge.jsx';
import { iPad, useFilling } from './Page.jsx';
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
//
// A game may stand one somewhere of its own, such as whoever's turn it is, by giving no
// `spots`: they then stay where the page puts them, at the size its `--side` says. `saying`
// is the game's own bubble for them, which a real shout takes the place of.
export function Portrait({ seat, saying, spots }) {
  const { table, faces, away = [], shouts = {}, taunts = plain } = useContext(Table);
  const asleep = away.includes(seat);
  const shout = shouts[seat] ?? saying;

  // Where on the floor they are, each way from 0 to 1, and how long the walk there takes.
  const [at, setAt] = useState(() => (spots ? { ...somewhere(spots, seat), secs: 0 } : null));
  useEffect(() => {
    if (!spots || asleep || still) return undefined;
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
    <div className={`wanderer${asleep ? ' asleep' : ''}${at ? '' : ' standing'}`} style={at ? { '--x': at.x, '--y': at.y, '--secs': `${at.secs}s` } : undefined}>
      {words && <p className={thinking ? 'bubble think' : 'bubble'}>{words}</p>}
      {large ? <img className="face" src={large} alt="" /> : <Face seat={seat} />}
      <span className="name">{table[seat]}</span>
    </div>
  );
}

// The lobby's floor, with everyone at the table on it, or only `seats`, for a game that has
// the room watch a turn. The portraits are as large as leaves them room to wander, which the
// stylesheet works out from how many across and down they would stand in rows.
export function Floor({ seats }) {
  const { table } = useContext(Table);
  const spots = useRef({ at: {}, floor: null }); // Where each seat is, or is walking to, and the floor itself.
  const who = seats ?? table.map((_, seat) => seat);
  if (who.length === 0) return null;
  const across = Math.ceil(Math.sqrt(who.length * 1.5));
  return (
    <div className="floor" ref={floor => void (spots.current.floor = floor)} style={{ '--across': across, '--down': Math.ceil(who.length / across) }}>
      {who.map(seat => (
        <Portrait key={seat} seat={seat} spots={spots.current} />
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

// How to put the big screen on an iPad's Home Screen, where it opens on its own with no
// Safari round it, so no bars and no X over its corner (owner, 2026-12-15). Only on an iPad,
// the one place that X is, and never while the page has the whole screen, where Safari's
// bar, and its Share with it, is hidden (shown only there for a moment on 2026-12-15, which
// the owner tried). "Got it" puts it away until the page is loaded again, so a hint put away
// in a hurry comes back. Never once the page was opened from its icon. The steps are as Safari showed them on 2026-12-15: Share, the chevron
// for more, and Add to Home Screen. Share is behind the ⋯ button in some of Safari's layouts.
const added = navigator.standalone || matchMedia('(display-mode: standalone)').matches;
const SHARE = 'M12 2.5l4.2 4.2-1.1 1.1L12.8 5.5V15h-1.6V5.5L8.9 7.8 7.8 6.7zM5 10h4v1.6H6.6v8.8h10.8v-8.8H15V10h4v12H5z';
const MORE = 'M12 2a10 10 0 1 1 0 20 10 10 0 0 1 0-20zm0 1.6a8.4 8.4 0 1 0 0 16.8 8.4 8.4 0 0 0 0-16.8zM7.7 9.8l1.1-1.1 3.2 3.2 3.2-3.2 1.1 1.1-4.3 4.3z';
const Sign = ({ path, name }) => (
  <svg className="symbol" viewBox="0 0 24 24" role="img" aria-label={name}>
    <path d={path} />
  </svg>
);
function HomeScreen() {
  const full = useFilling();
  const [away, setAway] = useState(false);
  if (!iPad || added || full || away) return null;
  return (
    <section className="card home-screen">
      <h2 className="headline">Get rid of the clutter</h2>
      <p>Put the big screen on this iPad&rsquo;s Home Screen. It then opens without Safari&rsquo;s bars or its X.</p>
      <ol>
        <li>
          Tap Share <Sign path={SHARE} name="Share" /> (or find it behind &#x22EF;).
        </li>
        <li>
          Tap <Sign path={MORE} name="More" /> to see more.
        </li>
        <li>
          Tap <b>Add to Home Screen</b>, then <b>Add</b>.
        </li>
      </ol>
      <p className="note">From then on, open the big screen from its icon, on the knob&rsquo;s Wi-Fi.</p>
      <button type="button" className="command-chip" onClick={() => setAway(true)}>
        Got it
      </button>
    </section>
  );
}

// The big screen's lobby: what the room is shown while a table gathers, between games and at
// the start of a game that has one. The joining codes, where the knob tells them, are at the
// left and stay still to be scanned. Beside them is the floor, where everyone at the table
// wanders, and then `children`, which are the page's words for what is waited for. `under`
// goes under the codes, where there is room for something long, such as a leaderboard. The
// way back to being a phone is at the foot of the screen, and is the only thing on it to press,
// but for a big screen opened from its Home Screen icon, which has none.
//
// The lobby is at least as tall as what the screen has left below where it starts, less the
// page's own foot, so that way back is at the foot. It is measured, because what is above it
// differs by game and the type follows the screen's width on a squarer one: a share of the
// screen's height fell short of the foot on an iPad (2026-12-15). A change of size, as when
// the page takes the whole screen, measures it again.
export function Lobby({ under, children }) {
  const { codes = [], act } = useContext(Table);
  const box = useRef(null);
  useLayoutEffect(() => {
    const fit = () => {
      const lobby = box.current;
      const foot = getComputedStyle(lobby.closest('.page')).paddingBottom;
      lobby.style.minHeight = `calc(100dvh - ${lobby.getBoundingClientRect().top + scrollY}px - ${foot})`;
    };
    fit();
    addEventListener('resize', fit);
    return () => removeEventListener('resize', fit);
  }, []);
  return (
    <div className="lobby" ref={box}>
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
        <HomeScreen />
        <Floor />
        {children}
        {/* Not on a big screen opened from its Home Screen icon, which is only ever the big
            screen: it opens at /?big-screen, so being a phone there didn't work, and a player
            plays on their own phone's page (owner, 2026-12-15). */}
        {!added && (
          <button type="button" className="button plain leave" onClick={() => act.display(false)}>
            Stop being the big screen
          </button>
        )}
      </div>
    </div>
  );
}
