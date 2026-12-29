// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import { useContext, useEffect, useRef, useSyncExternalStore } from 'react';
import { Bar, Help, More } from './Bar.jsx';
import strip from './big-screen.mp4?inline';
import { GoAhead } from './GoAhead.jsx';
import { HowTo, useHow } from './HowTo.jsx';
import { Join } from './Join.jsx';
import { Fanfare } from './Fanfare.jsx';
import { MarshalPage } from './Marshal.jsx';
import { Nudged, NudgeVoice, taunts as plain, useSound } from './Nudge.jsx';
import { useOver } from './over.js';
import { Table } from './Person.jsx';
import { GetReady, TimeBar, Watching } from './Play.jsx';
import { Paused } from './Paused.jsx';
import { Practice } from './Practice.jsx';
import { useHeard } from './useTable.js';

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

// A Samsung TV put its browser to sleep after two minutes of play. A silent film
// across the very top kept it awake. The film is part of the kit so looping it
// never asks the knob for another byte. Only a connected big screen plays it.
function ScreenFilm() {
  const film = useRef(null);
  useEffect(() => {
    const video = film.current;
    // The TV may need a press on the remote (including Full) to allow playback.
    // After a full-screen change of game the old page is hidden behind a frame.
    const play = () => {
      if (!document.hidden && video.paused && video.getClientRects().length) {
        video.play()?.catch(() => {}); // A refusal mustn't interrupt the game.
      }
    };
    const visibility = () => document.hidden ? video.pause() : play();
    document.addEventListener('visibilitychange', visibility);
    document.addEventListener('click', play, true);
    document.addEventListener('keydown', play, true);
    play();
    return () => {
      document.removeEventListener('visibilitychange', visibility);
      document.removeEventListener('click', play, true);
      document.removeEventListener('keydown', play, true);
      video.pause();
    };
  }, []);
  return <video className="screen-film" ref={film} src={strip} height={1} muted loop playsInline disablePictureInPicture aria-hidden="true" />;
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
// inside can then draw people and reach the knob (Table, whose `act` is what the page can do).
// A big screen takes the kit's big-screen sizes, with a Full chip at its top right, and
// `title` is the game's there, which may be left out where a big screen needs the room.
// Every page shows the Get Ready before a game's time begins (Play.jsx).
// A player's page also shows a nudge when one comes. `taunts` are the game's own lines for
// one, each a function of the victim's name, which go after the kit's.
//
// A player's page has two parts and no more (docs/style/phone.md; owner, 2026-12-24): the
// bar at the top (Bar.jsx), with the go-ahead's under it, and the job, which is `children`
// and fills the rest. Everything else is behind More: the marshal's part, then `side`,
// which is the page's own, then what the kit has for every page. More, Help and the
// marshal's page each take the job's place while they are open, with the job kept as it
// was underneath. A page that puts the marshal's part somewhere of its own says
// `marshal={false}` and uses <Marshal />.
//
// On its side (`panes`), a tablet or a phone has the job at the left and More open at the
// right, each scrolling on its own. `alone` leaves More shut there, for play that wants the
// whole screen while it lasts, such as a race.
//
// A game's page gives `state` only once the game has spoken, and the knob asks "Practice
// round first?" before that. The shell goes by what the knob last said, so the bar, that
// question and the marshal's answers to it are there meanwhile. Why: a marshal who started
// Trivia from their phone had "Looking for the knob" until someone tapped the knob.
export function Page({ state, act, title, marshal = true, side, alone = false, taunts = [], children }) {
  const started = Boolean(state);
  const heard = useHeard();
  state ??= heard;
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
      <Framed big={big} panes={panes} alone={alone} title={title} marshal={marshal} side={side}>{started ? children : state && <p className="note">Starting&hellip;</p>}</Framed>
    </Table.Provider>
  );
}

// The one layout for trouble (docs/style/phone.md and knob.md): what happened, one line of
// what to do, and a button. Here it is the knob not being heard (web/table.js), which takes
// the job's place until it is. On its own Wi-Fi the knob is always at this address, and its
// Wi-Fi is named. A home network is never named, here or on the knob.
function Trouble({ big }) {
  const { act } = useContext(Table);
  const own = location.hostname === '192.168.4.1';
  return (
    <div className="trouble" role="alert">
      <h2 className="headline">Lost touch with the knob</h2>
      <p className="instruction">
        {own ? 'Check this is on the Wi-Fi “Pass the Knob”, and that the knob is switched on.' : 'Check this is on the same Wi-Fi as the knob, and that the knob is switched on.'}
      </p>
      {!big && (
        <button type="button" className="button" onClick={() => act.retry()}>
          Try again
        </button>
      )}
      <p className="note">It keeps trying by itself too.</p>
    </div>
  );
}

// The page inside the table's context, which the game's briefing reads (HowTo.jsx).
function Framed({ big, panes, alone, title, marshal, side, children }) {
  const { lost, gate, page, you } = useContext(Table);
  const state = page !== undefined;
  // A phone with no seat is not in the game: it is told so and offered a seat, and whatever
  // the game shows it can't be pressed (docs/style/phone.md). The offer is here and not the
  // game's.
  const watching = !big && state && page !== '' && !(you >= 0);
  const how = useHow();
  // A phone has how the game is played over its job only while a go-ahead is waited for,
  // which is before the game and between its rounds, and in Help at any time. Why: a page
  // loaded part way through a game had it open above the question.
  const briefed = how.open && (big || Boolean(gate?.what));

  // What is over the job. On its side More is beside the job already, so it is over nothing.
  const beside = panes && !alone;
  const open = useOver().at(-1);
  const shown = big || !state || (open === 'more' && beside) ? undefined : open;
  // The job is where it was when what was over it is shut.
  const left = useRef(0);
  useEffect(() => {
    if (shown) left.current = scrollY;
    scrollTo(0, shown ? 0 : left.current);
  }, [shown]);

  const more = state && <More marshal={marshal} side={side} />;
  return (
    <>
      {!big && (
        <header className="top">
          <Bar title={title} shown={shown} beside={beside} />
          <GoAhead />
          {state && <TimeBar />}
        </header>
      )}
      {big && !lost && <ScreenFilm />}
      {big && state && <TimeBar />}
      {big && (
        <div className="screen-controls">
          {window.speechSynthesis && window.SpeechSynthesisUtterance && <NudgeVoice />}
          {canFill && <Full />}
        </div>
      )}
      <main className={panes && alone ? 'page alone' : big && state && how.open && how.lines.length ? 'page briefing' : 'page'}>
        {big && title && <h1 className="headline">{title}</h1>}
        {lost && <Trouble big={big} />}
        <div className="play" hidden={Boolean(shown) || Boolean(lost)}>
          {state && briefed && <HowTo how={how} big={big} />}
          {watching && <Watching />}
          {watching && <Join />}
          {!state ? <p className="note">Looking for the knob&hellip;</p> : watching ? <div className="watched">{children}</div> : children}
        </div>
        {shown === 'more' && !lost && <div className="sheet">{more}</div>}
        {shown === 'help' && !lost && (
          <div className="sheet">
            <Help how={how} />
          </div>
        )}
        {shown === 'marshal' && !lost && <MarshalPage />}
        {!big && beside && <div className="side">{more}</div>}
      </main>
      {state && !big && <Nudged />}
      {state && <Fanfare />}
      {state && <Practice />}
      {state && <Paused />}
      {state && <GetReady />}
    </>
  );
}
