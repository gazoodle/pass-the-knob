// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Trivia on a phone and on a big screen (../../main.cpp says what each is told). A phone is
// where a player answers, with one press that can't be taken back, picks the round's category
// when it is their pick, and asks for a break. A big screen shows the room the question, its
// answers and the clock, and who has answered and never what. It ticks for the last ten
// seconds, once someone has touched it. The four answers are named A, B, X and Y, as a
// controller's buttons are, for whoever answers with one.
import { createRoot } from 'react-dom/client';
import { Context, Countdown, giver, Leaderboard, Page, Pause, Person, Sound, Turn, useTable } from 'kit';
import { mocks } from './mock.js';
import './play.css';

// Those of these seats who are at the table, and whoever holds the knob if they are among them.
const Who = ({ seats, knob, me }) => (
  <div className="everyone">
    {seats.map(seat => (
      <Person key={seat} seat={seat} name={seat < 0 ? knob : undefined} mine={me >= 0 && seat === me} />
    ))}
  </div>
);

// The answers, two by two. While the question is asked a player presses one, and it is
// theirs. Once the time is up the right one is marked, and the phone's own if it was wrong.
function Answers({ now, me, act }) {
  const over = now.phase === 'reveal';
  return (
    <div className="answers">
      {now.answers.map((words, which) => {
        const became = !over ? '' : which === now.right ? ' right' : which === now.mine ? ' wrong' : ' other';
        return (
          <button
            key={which}
            type="button"
            className={`choice answer${became}`}
            aria-pressed={which === now.mine}
            disabled={me < 0 || over || now.mine >= 0}
            onClick={() => act.say(`answer ${now.number} ${which}`)}
          >
            <b className={`letter letter${which}`}>{'ABXY'[which]}</b>
            <span>{words}</span>
          </button>
        );
      })}
    </div>
  );
}

function Play({ now, act }) {
  const { phase } = now;
  const big = now.display;
  const me = big ? -1 : now.you;
  const playing = phase !== 'lobby' && phase !== 'finished';
  const shown = phase === 'asking' || phase === 'reveal';

  // What became of the phone's own answer, once the time is up.
  const mine = phase !== 'reveal' || me < 0 ? '' : now.mine === now.right ? 'Right!' : now.mine >= 0 ? 'Not this time.' : 'No answer from you.';
  const got = phase === 'reveal' ? now.got : [];
  const note = {
    lobby: now.missing ? 'This game’s questions are missing from its pack.' : `A game of ${now.length} questions. ${giver(now)} starts it.`,
    picking: me === now.picker ? 'Your pick. The round’s questions all come from it.' : '',
    asking: me < 0 ? '' : now.mine >= 0 ? 'Your answer is in.' : 'One press, and it can’t be changed.',
    reveal: '',
    resting: `${giver(now)} carries the game on, once everyone is ready.`,
    finished: `${giver(now)} plays again.`,
  }[phase];

  return (
    <div className="trivia">
      <Context round={playing && now.number > 0 ? `Question ${now.number} of ${now.length}` : ''} points={me >= 0 && phase !== 'lobby' ? now.points : undefined} />
      {phase === 'picking' && <Turn seat={now.picker}>picks a category</Turn>}
      {shown && (
        <Countdown tick={big}>
          <span className="category">{now.category}</span>
        </Countdown>
      )}
      {shown && <h2 className="headline question">{now.question}</h2>}
      {shown && now.young && <p className="instruction">An easy one, for the younger players.</p>}
      {/* The Get Ready is over the page meanwhile (the kit's), and the question comes after. */}
      {phase === 'ready' && <h2 className="headline">{now.category}</h2>}
      {phase === 'resting' && <h2 className="headline">A break</h2>}
      {phase === 'finished' && <h2 className="headline">Final scores</h2>}
      {note && <p className="instruction">{note}</p>}

      {/* The marshal says how long the game is. */}
      {phase === 'lobby' && me >= 0 && me === now.marshal && !now.missing && (
        <section className="card">
          {[10, 20, 40].map(length => (
            <button key={length} type="button" className="choice" aria-pressed={now.length === length} onClick={() => act.say(`length ${length}`)}>
              {length} questions
            </button>
          ))}
        </section>
      )}

      {phase === 'picking' && (
        <section className="card offer">
          {now.offer.map((category, which) =>
            me === now.picker ? (
              <button key={which} type="button" className="choice" onClick={() => act.say(`pick ${now.number} ${which}`)}>
                {category}
              </button>
            ) : (
              <span key={which}>{category}</span>
            ),
          )}
        </section>
      )}

      {shown && <Answers now={now} me={me} act={act} />}
      {phase === 'asking' && (big || now.mine >= 0) && now.answered.length > 0 && (
        <section className="card">
          <p className="note">Answered</p>
          <Who seats={now.answered} knob={now.knob} me={me} />
        </section>
      )}
      {phase === 'reveal' && (
        <section className="card">
          <h2 className="headline">{mine || (got.length ? 'They got it' : 'Nobody got it')}</h2>
          {mine && <p className="note">{got.length ? 'Who got it:' : 'Nobody got it.'}</p>}
          <Who seats={got} knob={now.knob} me={me} />
        </section>
      )}

      {(phase === 'finished' || (big && (phase === 'picking' || phase === 'resting'))) && now.leaderboard.board.length > 0 && (
        <section className="card">
          <Leaderboard rows={now.leaderboard.board} you={me} />
        </section>
      )}
      {playing && phase !== 'resting' && me >= 0 && <Pause>{phase === 'picking' ? 'before the next question' : 'after this question'}</Pause>}
      {big && phase !== 'finished' && <Sound />}
    </div>
  );
}

function Trivia() {
  const [state, act] = useTable('trivia', mocks);
  // The table is heard from before the game is: until then there is nothing to show.
  const now = state?.phase ? state : null;
  // While a question is on, a big screen has no room for the title, and a phone on its side
  // gives the question the whole screen, so that all four answers are in view.
  const asked = now?.phase === 'asking' || now?.phase === 'reveal';
  return (
    <Page state={now} act={act} title={asked && now.display ? '' : 'Trivia'} alone={asked}>
      {now && <Play now={now} act={act} />}
    </Page>
  );
}

createRoot(document.getElementById('root')).render(<Trivia />);
