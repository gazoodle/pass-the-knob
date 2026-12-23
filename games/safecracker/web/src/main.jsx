// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Safecracker on a phone and on a big screen (../../main.cpp says what each is told). The
// game is played on the knob alone, so nothing here is pressed: the page is for the room to
// see who is at the dial, how long they have, and how each safe ended. What only whoever
// holds the knob may know is never told, so it is not here. It keeps a phone's place at the
// table and the marshal their controls.
import { createRoot } from 'react-dom/client';
import { Countdown, Leaderboard, Page, Person, Turn, useTable } from 'kit';
import { mocks } from './mock.js';

// Who has the knob, in the game's words for what they are doing with it. One person alone
// has no seat to name.
function Holder({ now, children, alone }) {
  if (now.solo) return <p className="instruction">{alone}</p>;
  return <Turn seat={now.holder}>{children}</Turn>;
}

function Play({ now }) {
  const { phase, safe, safes, turn, turns } = now;
  if (phase === 'spin') {
    return (
      <>
        <h2 className="headline">Who goes first?</h2>
        <p className="instruction">Put the knob in the middle of the table and spin it. Whoever it stops at picks it up and finds their name.</p>
      </>
    );
  }
  const scores = now.leaderboard.board.length > 0 && <Leaderboard rows={now.leaderboard.board} you={now.you} />;
  return (
    <>
      {phase !== 'over' && (
        <p className="note">
          Safe {safe} of {safes}
        </p>
      )}
      {phase === 'ready' && (
        <Holder now={now} alone="Someone is about to try the safe on their own.">
          is next at the dial
        </Holder>
      )}
      {phase === 'cracking' && (
        <>
          <Holder now={now} alone="Someone is cracking the safe on their own.">
            is at the dial
          </Holder>
          <Countdown />
        </>
      )}
      {phase === 'passing' && <Turn seat={now.holder} passing />}
      {(phase === 'ready' || phase === 'cracking' || phase === 'passing') && (
        <p className="instruction">
          Turn {turn} of {turns} before the alarm.{!now.solo && ' Listen to what each of them says they found. It may not be true.'}
        </p>
      )}
      {phase === 'opened' && (
        <>
          <h2 className="headline">Open!</h2>
          <p className="instruction">{now.solo ? 'The safe is cracked.' : <><Person seat={now.opener} /> cracked it and shared the loot with everyone.</>}</p>
        </>
      )}
      {phase === 'alarm' && (
        <>
          <h2 className="headline">The alarm!</h2>
          <p className="instruction">Nobody got in, so there is nothing for anyone.</p>
        </>
      )}
      {phase === 'accusing' && (
        <>
          <h2 className="headline">{now.found ? 'The safe is empty!' : 'The alarm!'}</h2>
          <p className="instruction">Someone opened the safe, pocketed the loot and said nothing. Agree who it was, and whoever holds the knob names them on it.</p>
        </>
      )}
      {phase === 'verdict' && (
        <>
          <h2 className="headline">{now.caught ? 'Caught!' : 'Got away with it'}</h2>
          <p className="instruction">
            {now.caught ? (
              <><Person seat={now.thief} /> had the loot, and loses it to everyone else.</>
            ) : (
              <><Person seat={now.accused} /> didn&rsquo;t take it. It was <Person seat={now.thief} />, who keeps the lot.</>
            )}
          </p>
        </>
      )}
      {phase === 'over' && <h2 className="headline">Game over</h2>}
      {phase === 'over' && scores}
    </>
  );
}

function Safecracker() {
  const [state, act] = useTable('safecracker', mocks);
  // The table is heard from before the game is: until then there is nothing to show.
  const now = state?.phase ? state : null;
  return (
    <Page state={now} act={act} title="Safecracker">
      {now && <Play now={now} />}
    </Page>
  );
}

createRoot(document.getElementById('root')).render(<Safecracker />);
