// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// How Much of a Knob? on a phone and on a big screen (../../main.cpp says what each is told).
// The game is played on the knob alone, so nothing here is pressed: the page is for the room
// to read the behaviour again while it argues, to see whose go it is and the table's points,
// and, once the knob shows them, the score that was given and the table's guess. It keeps a
// phone's place at the table and the marshal their controls.
import { createRoot } from 'react-dom/client';
import { Context, Page, Person, Turn, useTable } from 'kit';
import { mocks } from './mock.js';
import './play.css';

// The scale, with the score that was given and the table's guess marked once both are shown.
function Scale({ secret, guess }) {
  return (
    <div className="scale">
      <ol>
        {Array.from({ length: 11 }, (_, at) => (
          <li key={at} className={[at === secret && 'given', at === guess && 'guessed'].filter(Boolean).join(' ')} style={{ '--at': at }}>
            {at}
          </li>
        ))}
      </ol>
      <p className="ends">
        <span>Perfectly reasonable</span>
        <span>Absolute Knob</span>
      </p>
    </div>
  );
}

function Play({ now }) {
  const { phase, rater, guesser, turns } = now;
  const out = now.behaviour !== undefined;
  const playing = phase !== 'waiting' && phase !== 'spin' && phase !== 'summary';
  const turn = Math.min(now.turn + (phase === 'reveal' ? 0 : 1), turns);
  const adrift = Math.abs(now.secret - now.guess);

  return (
    <div className="howmuch">
      {playing && <Context round={`Turn ${turn} of ${turns} · ${now.score} ${now.score === 1 ? 'point' : 'points'} so far`} />}
      {phase === 'waiting' && <p className="instruction">This takes two or more people at the table.</p>}
      {phase === 'spin' && (
        <>
          <h2 className="headline">Who goes first?</h2>
          <p className="instruction">Put the knob in the middle of the table and spin it. Whoever it stops at picks it up and finds their name.</p>
        </>
      )}

      {!now.shared && phase === 'handing' && <Turn seat={out ? guesser : rater} passing />}
      {!now.shared && phase === 'reading' && <Turn seat={rater}>reads it out</Turn>}
      {!now.shared && phase === 'rating' && <Turn seat={rater}>scores it, in secret</Turn>}
      {!now.shared && phase === 'guessing' && <Turn seat={guesser}>sets what the table agrees on</Turn>}

      {now.shared && phase === 'reading' && <p className="instruction">Read this aloud.</p>}
      {now.shared && phase === 'rating' && <p className="instruction">Set a secret score on the Knob.</p>}
      {now.shared && phase === 'handing' && <p className="instruction">Pass the Knob to the next player.</p>}
      {out && <p className="behaviour">{now.behaviour}</p>}
      {out && (phase === 'handing' || phase === 'guessing') && (
        <p className="instruction">
          What did {now.shared ? 'they' : <Person seat={rater} />} give it? Everyone else agrees on one score.
        </p>
      )}

      {phase === 'reveal' && (
        <>
          <p className="headline">
            {now.shared ? 'They' : <Person seat={rater} />} gave it <span className="score">{now.secret}</span>
          </p>
          <p className="headline">
            The table said <span className="score">{now.guess}</span>
          </p>
          <p className={now.points ? 'verdict good' : 'verdict'}>
            {adrift === 0 ? 'Bullseye! 2 points for the table.' : adrift === 1 ? 'One out. 1 point for the table.' : `${adrift} out. No points.`}
          </p>
        </>
      )}
      {out && phase !== 'reading' && <Scale secret={now.secret} guess={now.guess} />}

      {phase === 'summary' && (
        <>
          <h2 className="headline">Round over</h2>
          <p className="tally">
            <span className="score">{now.score}</span> out of {now.most}
          </p>
          {now.beaten && <p className="verdict good">The best yet for {turns} of you.</p>}
          {!now.beaten && now.best > 0 && <p className="note">The best for {turns} of you is {now.best}.</p>}
          <p className="instruction">A tap on the knob plays another round.</p>
        </>
      )}
    </div>
  );
}

function HowMuch() {
  const [state, act] = useTable('howmuch', mocks);
  // The table is heard from before the game is: until then there is nothing to show.
  const now = state?.phase ? state : null;
  return (
    <Page state={now} act={act} title="How Much of a Knob?">
      {now && <Play now={now} />}
    </Page>
  );
}

createRoot(document.getElementById('root')).render(<HowMuch />);
