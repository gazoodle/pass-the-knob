// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Trivia on a phone and on a big screen (../../main.cpp says what each is told). A phone is
// where a player answers, with one press that can't be taken back, picks the round's category
// when it is their pick, and asks for a break. A big screen shows the room the question, its
// answers and the clock, and who has answered and never what until the time is up, when
// every page shows who chose each answer. It ticks for the last ten seconds, once someone has
// touched it. The four answers are named A, B, X and Y, as a
// controller's buttons are, for whoever answers with one.
import { createRoot } from 'react-dom/client';
import { Context, Countdown, giver, Leaderboard, Page, Pause, Person, Sound, Turn, useEffect, useLayoutEffect, useRef, useState, useTable, Watching } from 'kit';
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

// How long the faces take to reach the answers their owners chose, and how long the room is
// left looking at them before the right answer is shown. Both are to be tuned on a television.
const FLIGHT = 1100;
const BEAT = 1200;

// The answers, two by two. While the question is asked a player presses one, and it is
// theirs.
//
// Once the time is up the game says who chose what (`chose`, the seats for each answer), and
// the reveal is a sequence, so that everyone is watching when the answer comes (owner,
// 2026-12-15): each person's face flies to the answer they chose, there is a beat, and then
// the right answer grows and fills while the others shrink. `told` is that last step, and
// `onTold` tells the page it has come.
function Answers({ now, me, act, onTold }) {
  const flying = now.phase === 'reveal';
  const chose = flying ? now.chose : undefined;
  const [told, setTold] = useState(false);
  const grid = useRef(null);

  // Each face starts below the answers, at the middle of the screen's foot, one after another.
  useLayoutEffect(() => {
    if (!flying || matchMedia('(prefers-reduced-motion: reduce)').matches) return;
    const people = [...grid.current.querySelectorAll('.person')];
    const apart = Math.min(70, 300 / people.length);
    people.forEach((person, nth) => {
      const at = person.getBoundingClientRect();
      const across = innerWidth / 2 - (at.left + at.width / 2);
      const down = innerHeight - at.top;
      person.animate(
        [{ transform: `translate(${across}px, ${down}px) scale(1.8)`, opacity: 0 }, { opacity: 1, offset: 0.3 }, { transform: 'none', opacity: 1 }],
        { duration: FLIGHT - 300, delay: nth * apart, easing: 'cubic-bezier(0.2, 0.9, 0.3, 1)', fill: 'backwards' },
      );
    });
  }, [flying]);

  useEffect(() => {
    if (!flying) return undefined;
    const wait = setTimeout(() => (setTold(true), onTold()), FLIGHT + BEAT);
    return () => clearTimeout(wait);
  }, [flying]);

  // While a big screen is open the question is read there, and the phone is the pad it is
  // answered on (owner, 2026-12-15): four big buttons, two by two, each with its letter. Not
  // at the reveal, where the faces under each answer want the page's width.
  const pad = me >= 0 && now.screens > 0 && !flying ? ' pad' : '';
  const side = told ? ` told won${now.right % 2}` : '';
  return (
    <div className={`answers${pad}${side}`} ref={grid}>
      {now.answers.map((words, which) => {
        const became = !told ? '' : which === now.right ? ' right' : which === now.mine ? ' wrong' : ' other';
        return (
          <button
            key={which}
            type="button"
            className={`choice answer${became}`}
            aria-pressed={which === now.mine}
            disabled={me < 0 || now.watching || flying || now.mine >= 0}
            onClick={() => act.say(`answer ${now.number} ${which}`)}
          >
            <b className={`letter letter${which}`}>{'ABXY'[which]}</b>
            <span>{words}</span>
            {chose && (
              <span className="everyone voters">
                {chose[which].map(seat => (
                  <Person
                    key={seat}
                    seat={seat}
                    name={seat < 0 ? now.knob : undefined}
                    mine={me >= 0 && seat === me}
                    note={told && which === now.right ? '+1' : ''}
                  />
                ))}
              </span>
            )}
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
  // Nothing says which answer was right until the reveal's sequence does (Answers).
  const [told, setTold] = useState(0);
  const revealed = phase === 'reveal' && told === now.number;

  // What became of the phone's own answer, once the time is up.
  const mine = now.watching || phase !== 'reveal' || me < 0 ? '' : now.mine === now.right ? 'Right!' : now.mine >= 0 ? 'Not this time.' : 'No answer from you.';
  const waiting = now.number === now.length ? 'You can play in the next game.' : 'You can answer the next question.';
  const note = {
    lobby: now.missing ? 'This game’s questions are missing from its pack.' : `A game of ${now.length} questions. ${giver(now)} starts it.`,
    picking: me >= 0 && me === now.picker ? 'Your pick. The round’s questions all come from it.' : '',
    asking: now.watching || me < 0 ? '' : now.mine >= 0 ? 'Your answer is in.' : 'One press, and it can’t be changed.',
    resting: `${giver(now)} carries the game on, once everyone is ready.`,
    finished: `${giver(now)} plays again.`,
  }[phase];

  const answers = <Answers key={now.number} now={now} me={me} act={act} onTold={() => setTold(now.number)} />;
  return (
    <div className="trivia">
      {/* Someone who sat down part way through a question watches it out. */}
      {shown && now.watching && <Watching>{waiting}</Watching>}
      <Context round={playing && now.number > 0 ? `Question ${now.number} of ${now.length}` : ''} points={me >= 0 && phase !== 'lobby' ? now.points : undefined} />
      {phase === 'picking' && (now.picker < 0
        ? <p className="turn headline">Pick a category on the Knob</p>
        : <Turn seat={now.picker}>picks a category</Turn>)}
      {shown && (
        <Countdown tick={big}>
          <span className="category">{now.category}</span>
        </Countdown>
      )}
      {shown && <h2 className="headline question">{now.question}</h2>}
      {shown && now.young && <p className="instruction">An easy one, for the younger players.</p>}
      {/* The Get Ready is over the page meanwhile (the kit's), and the question comes after. */}
      {phase === 'ready' && <h2 className="headline">{now.category}</h2>}
      {/* Whoever picked on this phone may change their mind until the question is out. It is
          over the Get Ready, which would cover it. */}
      {phase === 'ready' && now.undo && (
        <button type="button" className="choice unpick" onClick={() => act.say('unpick')}>
          ‹ Change category
        </button>
      )}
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
            me >= 0 && me === now.picker ? (
              <button key={which} type="button" className="choice" aria-current={which === now.dial || undefined} onClick={() => act.say(`pick ${now.number} ${which}`)}>
                {category}
              </button>
            ) : (
              // The one the knob is on is lit, and kept in sight as the knob is twisted.
              <span key={which} aria-current={which === now.dial || undefined} ref={which === now.dial ? on => on?.scrollIntoView({ block: 'nearest' }) : undefined}>
                {category}
              </span>
            ),
          )}
        </section>
      )}

      {shown && now.watching && <div className="watched">{answers}</div>}
      {shown && !now.watching && answers}
      {phase === 'asking' && (big || now.mine >= 0) && now.answered.length > 0 && (
        <section className="card">
          <p className="note">Answered</p>
          <Who seats={now.answered} knob={now.knob} me={me} />
        </section>
      )}
      {/* The faces on the right answer say who got it. */}
      {revealed && (mine || !now.chose[now.right].length) && <h2 className="headline verdict">{mine || 'Nobody got it'}</h2>}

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
