// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The console's own page: what a phone shows while no game is running. It takes a seat at the
// table and shows who else is there. It may instead be made the big screen, for the room to
// watch: that takes no seat, and shows the joining codes and who is at the table in large
// letters. The marshal (engine/table.h) picks the game and seats people with no phone on a
// page of their own (web/kit/Marshal.jsx). Anyone may say how old they are, for
// the games that go easier on a child. Once a game has given medals the evening's
// leaderboard is here too. While there is a big screen anyone seated may shout or think
// something onto it, and while there is none the marshal is shown how to add one. When the
// knob starts a game, table.js loads that game's page in
// this one's place.
import { useState } from 'react';
import { createRoot } from 'react-dom/client';
import { Join, Leaderboard, Lobby, Nudges, Page, People, Shout, useTable } from 'kit';
import { mocks } from './mock.js';
import './console.css';

// What a seat's chip says after its name: an age, if one was said, and whether their phone's
// page is closed, so the table can see who a game would wait for.
const notes = ({ table, ages = [], away = [] }) => table.map((_, seat) => [ages[seat] || '', away.includes(seat) ? 'page closed' : ''].filter(Boolean).join(', '));

const Evening = ({ state }) =>
  state.leaderboard.evening.length > 0 && (
    <section className="card">
      <h2 className="headline">Today</h2>
      <Leaderboard rows={state.leaderboard.evening} you={state.display ? -1 : state.you} />
    </section>
  );

// The big screen shows the room how to join, who is at the table and what was picked, and
// nothing to press but the way back (the kit's Lobby). The evening's medals go under the
// codes, which leaves the floor to the people.
function BigScreen({ state }) {
  const scan = state.codes?.length > 1 ? 'To join, scan the first code with your phone’s camera, and then the second.' : 'To join, scan the code with your phone’s camera.';
  return (
    <Lobby under={<Evening state={state} />}>
      <p className="instruction">
        {state.picked
          ? `The marshal picked ${state.picked.title}. Whoever holds the knob starts it with a tap.`
          : state.count ? `Waiting for a game to be chosen on the knob. ${scan}` : `Nobody is at the table yet. ${scan}`}
      </p>
    </Lobby>
  );
}

// The marshal is told how to add a big screen while there is none. It is an offer: every game
// plays without one, and "Not now" puts it away until this page is next opened afresh. Help
// has the rest, with how to show a phone's or a computer's screen on a television.
function NoBigScreen() {
  const [put, setPut] = useState(sessionStorage.knobNoBigScreen === '1');
  if (put) return null;
  const away = () => {
    sessionStorage.knobNoBigScreen = '1';
    setPut(true);
  };
  return (
    <section className="card">
      <h2 className="headline">Add a big screen?</h2>
      <p className="note">A television, computer or tablet can show the room the joining codes, who is here and the scores. Every game plays without one, and some are better with one.</p>
      <p className="instruction">
        Join it to the same Wi-Fi as this phone, and open <b className="address">{location.host}/?big-screen</b> on it.
      </p>
      <p className="note">A television with no browser can show the screen of a tablet or a computer instead, and Help says how.</p>
      <div className="row">
        <a className="button second" href="/help#big-screen">
          Onto a television
        </a>
        <button type="button" className="button plain" onClick={away}>
          Not now
        </button>
      </div>
    </section>
  );
}

// Anyone seated says their own age.
function Child({ state, act }) {
  const [years, setYears] = useState(state.ages?.[state.you] || '');
  const set = event => {
    event.preventDefault();
    act.age(state.you, String(years).trim() || 0);
    document.activeElement.blur();
  };
  return (
    <section className="card">
      <h2 className="headline">Are you a child?</h2>
      <p className="note">Say how old you are and some games go easier on you. Grown-ups can leave this empty.</p>
      <form className="row" onSubmit={set}>
        <input className="field short" value={years} type="number" inputMode="numeric" min="0" max="120" placeholder="Age" aria-label="Your age" onChange={event => setYears(event.target.value)} />
        <button className="button">Set</button>
      </form>
    </section>
  );
}

// A phone's own part: who they are and who is at the table, which is the play pane
// (Page.jsx). The rest is Side.
function Phone({ state, act }) {
  const seated = state.you >= 0;
  const marshal = seated && state.you === state.marshal;
  const everyone = state.table.map((_, seat) => seat);
  return (
    <>
      <Join>
        <People all seats={everyone} notes={notes(state)} />
        <p className="note">
          {state.picked ? `${marshal ? 'You' : 'The marshal'} picked ${state.picked.title}. Whoever holds the knob starts it.` : marshal ? 'Pick a game on your marshal’s page, or leave it to be chosen on the knob.' : 'Waiting for a game to be chosen on the knob.'}
        </p>
      </Join>
      {/* Someone who hasn't joined yet sees who is already there, and is offered the big
          screen: someone with a seat is a player. */}
      {!seated && state.count > 0 && (
        <section className="card">
          <h2 className="headline">At the table</h2>
          <People all seats={everyone} notes={notes(state)} />
        </section>
      )}
      {!seated && (
        <button type="button" className="button plain wide" onClick={() => act.display(true)}>
          Use this as the big screen
        </button>
      )}
    </>
  );
}

// The rest of a phone's page, beside its own part on its side and under it upright.
function Side({ state, act }) {
  const seated = state.you >= 0;
  const marshal = seated && state.you === state.marshal;
  return (
    <>
      <Nudges />
      <Shout />
      {marshal && !state.screens && <NoBigScreen />}
      <Evening state={state} />
      {seated && <Child key={state.ages?.[state.you] ?? ''} state={state} act={act} />}
      <a className="button second wide" href="/help">
        Help
      </a>
    </>
  );
}

function Console() {
  const [state, act] = useTable('', mocks);
  const Shown = state?.display ? BigScreen : Phone;
  return (
    <Page state={state} act={act} title="Pass the Knob™" side={state && <Side state={state} act={act} />}>
      {state && <Shown state={state} act={act} />}
    </Page>
  );
}

createRoot(document.getElementById('root')).render(<Console />);
