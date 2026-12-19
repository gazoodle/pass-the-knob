// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Hot Potato on a phone and on a big screen (../../main.cpp says what each is told). The
// game is played on the knob alone, so nothing here is pressed: the page is for the room to
// see who has the knob, what it has asked them to do, and everyone's lives. The fuse is not
// told, so it is not here. It keeps a phone's place at the table and the marshal their
// controls.
import { createRoot } from 'react-dom/client';
import { Countdown, Leaderboard, Page, People, Person, Turn, useTable } from 'kit';
import { mocks } from './mock.js';
import './play.css';

// One person on their own, against the clock.
function Alone({ now }) {
  const { phase } = now;
  return (
    <>
      {phase === 'ready' && <p className="instruction">Someone is about to play the knob on their own: as many tasks as they can in 30 seconds.</p>}
      {phase === 'task' && (
        <>
          <p className="instruction">Someone is playing the knob on their own, against the clock.</p>
          <Countdown />
        </>
      )}
      {phase === 'over' && (
        <>
          <h2 className="headline">Time&rsquo;s up</h2>
          <p className="tally">
            <span className="score">{now.done}</span> done
          </p>
          {now.beaten && <p className="verdict">The best yet.</p>}
          {!now.beaten && now.best > 0 && <p className="note">The best is {now.best}.</p>}
        </>
      )}
    </>
  );
}

// A game for the table: who has the knob, and everyone's lives beside their names.
function Round({ now }) {
  const { phase, holder, lives } = now;
  // The heart with its emoji mark, so that it is red whatever colour a note is.
  const hearts = lives.map(left => (left > 0 ? '\u2764\ufe0f'.repeat(left) : 'out'));
  return (
    <>
      {phase === 'ready' && <Turn seat={holder}>lights the fuse</Turn>}
      {phase === 'task' && <Turn seat={holder}>has the knob</Turn>}
      {phase === 'task' && <p className="task">{now.task}</p>}
      {phase === 'swap' && <Turn seat={holder} passing />}
      {phase === 'bang' && (
        <>
          <h2 className="headline bang">Bang!</h2>
          <p className="instruction">
            <Person seat={holder} /> {lives[holder] > 0 ? 'loses a life.' : 'has no lives left.'}
          </p>
        </>
      )}
      {phase === 'over' && (
        <>
          <h2 className="headline">Game over</h2>
          <p className="instruction">
            <Person seat={holder} /> ran out of lives. A tap on the knob plays again.
          </p>
          <Leaderboard rows={now.leaderboard.board} you={now.you} />
        </>
      )}
      {phase !== 'over' && <People seats={lives.map((_, seat) => seat)} all notes={hearts} />}
    </>
  );
}

function Play({ now }) {
  if (now.passing) {
    return (
      <div className="hotpotato">
        <h2 className="headline">{now.phase === 'bang' ? 'BANG!' : 'Pass it on!'}</h2>
        {now.phase === 'ready' && <p className="instruction">Do the task and pass the Knob. Whoever holds it at the bang loses.</p>}
        {now.phase === 'task' && <p className="task">{now.task}</p>}
        {now.phase === 'swap' && <p className="instruction">Hand the Knob to the next person.</p>}
        {now.phase === 'bang' && <p className="instruction">The holder loses after {now.done} {now.done === 1 ? 'pass' : 'passes'}.</p>}
      </div>
    );
  }
  return (
    <div className="hotpotato">
      {now.phase === 'spin' && (
        <>
          <h2 className="headline">Who goes first?</h2>
          <p className="instruction">Put the knob in the middle of the table and spin it. Whoever it stops at picks it up and finds their name.</p>
        </>
      )}
      {now.phase !== 'spin' && (now.solo ? <Alone now={now} /> : <Round now={now} />)}
    </div>
  );
}

function HotPotato() {
  const [state, act] = useTable('hotpotato', mocks);
  // The table is heard from before the game is: until then there is nothing to show.
  const now = state?.phase ? state : null;
  return (
    <Page state={now} act={act} title="Hot Potato">
      {now && <Play now={now} />}
    </Page>
  );
}

createRoot(document.getElementById('root')).render(<HotPotato />);
