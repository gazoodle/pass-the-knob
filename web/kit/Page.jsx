// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import { useContext, useEffect, useSyncExternalStore } from 'react';
import { GoAhead } from './GoAhead.jsx';
import { HowTo, useHow } from './HowTo.jsx';
import { Marshal, MarshalPage } from './Marshal.jsx';
import { Nudged, NudgeVoice, taunts as plain, useSound } from './Nudge.jsx';
import { Table } from './Person.jsx';
import { GetReady } from './Play.jsx';
import { Practice } from './Practice.jsx';

// The big screen over the whole of its device's screen, with the browser's bars gone: the
// browser's Fullscreen API, as Casa Mia's Camera Commander has it (its commander/screen.ts),
// under webkit's names on an iPad before iPadOS 16.4. Safari on an iPhone has none for a page,
// and there the chip isn't shown. Only a tap may ask for it, and a refusal is said in the
// console. The browser's own ways out (Esc, Safari's close button) are heard as events.
// A big screen that had the screen at a change of game is in a frame from then on, and the
// page round it holds the screen (frame() in web/table.js), so it is that page's screen
// which is asked for, given back and listened to.
const holder = top.document;
const canFill = Boolean(holder.fullscreenEnabled ?? holder.webkitFullscreenEnabled);
const filling = () => Boolean(holder.fullscreenElement ?? holder.webkitFullscreenElement);
const SCREEN_EVENTS = ['fullscreenchange', 'webkitfullscreenchange'];
const toldOfScreen = told => {
  for (const name of SCREEN_EVENTS) holder.addEventListener(name, told);
  return () => {
    for (const name of SCREEN_EVENTS) holder.removeEventListener(name, told);
  };
};
// Whether the page has the whole screen now, for the Full chip and for what shows only then.
export const useFilling = () => useSyncExternalStore(toldOfScreen, filling);
function fill(on) {
  const page = holder.documentElement;
  // The webkit calls return nothing, and say nothing of a refusal.
  const asked = on
    ? page.requestFullscreen ? page.requestFullscreen() : page.webkitRequestFullscreen?.()
    : holder.exitFullscreen ? holder.exitFullscreen() : holder.webkitExitFullscreen?.();
  Promise.resolve(asked).catch(err => console.warn(`Full screen ${on ? 'refused' : 'not left'}: ${err?.message ?? err}`));
}

// mdi:fullscreen and mdi:fullscreen-exit, from Material Design Icons (Apache-2.0), the icons
// Casa Mia's button has: four corners out to take the screen, and four in while it has it.
const CORNERS = {
  out: 'M5,5H10V7H7V10H5V5M14,5H19V10H17V7H14V5M17,14H19V19H14V17H17V14M10,17V19H5V14H7V17H10Z',
  in: 'M14,14H19V16H16V19H14V14M5,14H10V19H8V16H5V14M8,5H10V10H5V8H8V5M19,8V10H14V5H16V8H19Z',
};

// Safari on an iPad puts a large X of its own over the top left of a page that has the whole
// screen, which hid the start of "Pass the Knob" (owner, 2026-12-15). The page is marked
// `x-room` meanwhile, and the stylesheet leaves the X room (shell.css). An iPad says it is a
// Mac, and only its touch screen tells them apart, as in Casa Mia's screen.ts.
export const iPad = /iPad|Macintosh/.test(navigator.userAgent) && navigator.maxTouchPoints > 1;

// A big screen's Full chip, small and quiet at its top right, filled with gold while it has
// the screen. A page that stops being the big screen gives the screen back, as it has no
// chip then to do it.
function Full() {
  const on = useFilling();
  useEffect(() => {
    document.documentElement.classList.toggle('x-room', on && iPad);
    return () => document.documentElement.classList.remove('x-room');
  }, [on]);
  useEffect(
    () => () => {
      if (filling()) fill(false);
    },
    [],
  );

  return (
    <button type="button" className={on ? 'command-chip on' : 'command-chip'} aria-pressed={on} title={on ? 'Back to the window' : 'Over the whole screen'} onClick={() => fill(!on)}>
      <svg viewBox="0 0 24 24" aria-hidden="true">
        <path d={on ? CORNERS.in : CORNERS.out} />
      </svg>
      Full
    </button>
  );
}

// Whether a phone's page is two panes: on a phone or a tablet on its side, with room for two
// (owner, 2026-12-15). Upright, a page is one column. Said once here, and a game's stylesheet
// asks `.panes` for its own play's layout on its side.
const wide = matchMedia('(orientation: landscape) and (min-width: 40em)');
const heard = told => {
  wide.addEventListener('change', told);
  return () => wide.removeEventListener('change', told);
};
const useWide = () => useSyncExternalStore(heard, () => wide.matches);

// Every page's shell. `state` and `act` are what useTable() gave the page, and everything
// inside can then draw people and reach the knob (Table, whose `act` is what the page can do). A player's page has the go-ahead's
// bar at its top, and at its foot the marshal's part and the maker's line. The marshal's has a chip at its top right
// too, which opens the marshal's page over it (Marshal.jsx). A big screen has
// none of them and takes the kit's big-screen sizes, with a Full chip at its top right. `title` is the game's, and may be left
// out where a big screen needs the room. A page that puts
// the marshal's part somewhere of its own says `marshal={false}` and uses <Marshal />.
// Every page shows the Get Ready before a game's time begins (Play.jsx).
// A player's page also shows a nudge when one comes. `taunts` are the game's own lines for
// one, each a function of the victim's name, which go after the kit's.
//
// A player's page is two parts: `children`, the play, and the side, which is the marshal's
// part, then `side`, then the maker's line. Upright the side follows the play. On its side
// (`panes`) the play is the left pane and the side the right, each scrolling on its own, so
// the play stays in view. `alone` leaves the side out on its side, for play that wants the
// whole screen while it lasts, such as a race. Upright the side is under the play as ever.
export function Page({ state, act, title, marshal = true, side, alone = false, taunts = [], children }) {
  const big = Boolean(state?.display);
  const panes = useWide() && !big;
  const lines = [...plain, ...taunts];
  useSound();
  useEffect(() => {
    document.documentElement.classList.toggle('big', big);
    document.documentElement.classList.toggle('panes', panes);
  }, [big, panes]);

  const told = state ? { ...state, act, taunts: lines } : { table: [], faces: [], act, taunts: lines };
  return (
    <Table.Provider value={told}>
      <Framed big={big} panes={panes} alone={alone} title={title} marshal={marshal} side={side}>{children}</Framed>
    </Table.Provider>
  );
}

// The page inside the table's context, which the game's briefing reads (HowTo.jsx).
function Framed({ big, panes, alone, title, marshal, side, children }) {
  const { lost } = useContext(Table);
  const state = useContext(Table).page !== undefined;
  const how = useHow();
  return (
    <>
      {lost && <p className="lost" role="status">Lost touch with the knob. Trying again&hellip;</p>}
      {!big && <GoAhead />}
      {big && (
        <div className="screen-controls">
          {window.speechSynthesis && window.SpeechSynthesisUtterance && <NudgeVoice />}
          {canFill && <Full />}
        </div>
      )}
      <main className={panes && alone ? 'page alone' : big && state && how.open && how.lines.length ? 'page briefing' : 'page'}>
        {title && <h1 className="headline">{title}</h1>}
        <div className="play">
          {state && how.open && <HowTo how={how} big={big} />}
          {state ? children : <p className="note">Looking for the knob&hellip;</p>}
        </div>
        {!big && !(panes && alone) && (
          <div className="side">
            {state && marshal && <Marshal />}
            {state && !how.open && <HowTo how={how} />}
            {state && side}
            {/* The maker's name is not a link: on the knob's own Wi-Fi there is no internet
                for it to lead to, and in a playtest on 2026-12-14 it took a player out of the
                game to a page that never loaded. */}
            <footer className="credit">
              Made with &#x2764;&#xFE0F; by @gazoodle &copy; 2026 &middot; <a href="/about">About</a>
              <br />
              <a href="/about#licence">PolyForm Noncommercial 1.0.0</a>
            </footer>
          </div>
        )}
      </main>
      {state && !big && <MarshalPage />}
      {state && !big && <Nudged />}
      {state && <Practice />}
      {state && <GetReady />}
    </>
  );
}
