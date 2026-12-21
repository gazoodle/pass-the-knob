// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Well, Somebody Did on a phone and on a big screen (../../main.cpp says what each is told).
// A phone at the table answers each question yes or no, in secret, and may change its mind
// until the last answer is in. Its own answer is all it is told of anyone's. A big screen, and
// a phone with no seat, see the question, who is still to answer, and then how many said yes.
import { createRoot } from 'react-dom/client';
import { Context, Page, People, useTable } from 'kit';
import { mocks } from './mock.js';
import './play.css';

function Play({ now, act }) {
  const { phase, you = -1, players, asked, questions } = now;
  const playing = phase === 'asking' || phase === 'guessing' || phase === 'reveal';
  const seated = you >= 0 && you < players;
  const waiting = phase === 'asking' ? Array.from({ length: players }, (_, seat) => seat).filter(seat => !now.in.includes(seat)) : [];
  const out = Math.abs(now.yeses - now.guess);

  return (
    <div className="somebody">
      {playing && <Context round={`Question ${Math.min(asked + (phase === 'reveal' ? 0 : 1), questions)} of ${questions} · ${now.score} ${now.score === 1 ? 'point' : 'points'} so far`} />}
      {phase === 'waiting' && <p className="instruction">This takes three or more people at the table, each with a phone to answer on.</p>}
      {phase === 'lobby' && <p className="instruction">When everyone is here, the first question is asked.</p>}

      {playing && (
        <p className="question">
          <span>Have you ever</span> {now.question}?
        </p>
      )}

      {phase === 'asking' && seated && (
        <>
          <div className="answers">
            {[true, false].map(yes => (
              <button key={yes} type="button" aria-pressed={now.mine === yes}
                className={now.mine === yes ? 'button wide' : now.mine === undefined ? 'button second wide beckon' : 'button second wide'}
                onClick={() => act.say(yes ? 'yes' : 'no')}>
                {yes ? 'Yes' : 'No'}
              </button>
            ))}
          </div>
          <p className="note">
            {now.mine === undefined ? 'Nobody else will see what you answer.' : 'Only you can see this. You can change it until everyone has answered.'}
          </p>
        </>
      )}
      {phase === 'asking' && waiting.length > 0 && (
        <>
          <p className="note">Still to answer:</p>
          <People seats={waiting} />
        </>
      )}
      {phase === 'asking' && now.closable && waiting.length > 0 && <p className="note">A tap on the knob goes on without them.</p>}
      {phase === 'asking' && now.skip && (
        <button type="button" className="button plain" onClick={() => act.say('skip')}>Skip this question</button>
      )}

      {phase === 'guessing' && (
        <p className="instruction">
          Phones down. How many of the {now.answered} who answered said yes? Agree on a number, and set it on the knob.
        </p>
      )}

      {phase === 'reveal' && (
        <>
          <p className="tally">
            <span className="score">{now.yeses}</span> of {now.answered} said yes
          </p>
          <p className="headline">The table said {now.guess}</p>
          <p className={now.points ? 'verdict good' : 'verdict'}>
            {out === 0 ? 'Spot on! 2 points for the table.' : out === 1 ? 'One out. 1 point for the table.' : `${out} out. No points.`}
          </p>
          {now.yeses > 0 && <p className="instruction">Anyone who wants to tell their story can.</p>}
        </>
      )}

      {phase === 'summary' && (
        <>
          <h2 className="headline">Round over</h2>
          <p className="tally">
            <span className="score">{now.score}</span> out of {now.most}
          </p>
        </>
      )}
    </div>
  );
}

function Somebody() {
  const [state, act] = useTable('somebody', mocks);
  // The table is heard from before the game is: until then there is nothing to show.
  const now = state?.phase ? state : null;
  return (
    <Page state={now} act={act} title="Well, Somebody Did">
      {now && <Play now={now} act={act} />}
    </Page>
  );
}

createRoot(document.getElementById('root')).render(<Somebody />);
