// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Pub Quiz on a team's phone and on a big screen (../../main.cpp says what each is told). A
// team has one phone, which it passes round: it is where the team writes its answer, once
// unaided and once more after the quizmaster's clue, or sticks. Before a game, and between
// two, a phone that is nobody's team sits out. The quizmaster reads the questions from the
// knob, so nobody's page shows one until it has been read out. A big screen shows the room
// the question, the clock and who is still conferring, and then every team's answers and what
// they scored. It ticks for the last ten seconds, once someone has touched it.
import { createRoot } from 'react-dom/client';
import { Choice, Context, Countdown, Field, giver, Leaderboard, Page, People, Person, Said, Sound, Sure, Turn, useRef, useState, useTable } from 'kit';
import { mocks } from './mock.js';
import './play.css';

const points = count => `${count} ${count === 1 ? 'point' : 'points'}`;

// Before a game and between two: who the teams are. A phone says whether it is a team's, the
// marshal sits out anyone who isn't, and says how long the game is.
function Teams({ now, me, act }) {
  const playing = now.teams.includes(me);
  const out = now.table.map((_, seat) => seat).filter(seat => !now.teams.includes(seat));
  const marshal = me >= 0 && me === now.marshal;
  return (
    <>
      <section className="card">
        <h2 className="headline">Teams</h2>
        {now.teams.length > 0 ? <People seats={now.teams} all /> : <p className="note">Nobody yet.</p>}
        <p className="note">One phone for each team, passed round the team as you like. A team&rsquo;s name is the name its phone joined with, which the marshal can change.</p>
        {me >= 0 && (
          <Choice chosen={!playing} onChoose={() => act.say(`out ${me} ${playing ? 1 : 0}`)}>
            {playing ? 'This phone is nobody’s team: sit out' : 'You are sitting out. Press to be a team'}
          </Choice>
        )}
      </section>
      {out.length > 0 && (
        <section className="card">
          <p className="note">Sitting out</p>
          <People seats={out} all />
        </section>
      )}
      {/* How long the game is: between two it stays as it was. */}
      {marshal && now.phase === 'lobby' && (
        <section className="card">
          {[1, 2, 3].map(length => (
            <Choice key={length} chosen={now.length === length} onChoose={() => act.say(`length ${length}`)}>
              {length === 1 ? 'Each team is quizmaster once' : `Each team is quizmaster ${length} times`}: {Math.max(now.teams.length, 2) * length * now.size} questions
            </Choice>
          ))}
          {now.teams.length === 2 && <p className="note">With two teams, the one with the knob asks and the other answers, a round each in turn.</p>}
        </section>
      )}
      {marshal && (
        <section className="card">
          <p className="note">Sit out any phone that is nobody&rsquo;s team.</p>
          {now.table.map((_, seat) =>
            seat === me ? null : (
              <div className="beside" key={seat}>
                <Person seat={seat} />
                <button type="button" className="button second small" onClick={() => act.say(`out ${seat} ${now.teams.includes(seat) ? 1 : 0}`)}>
                  {now.teams.includes(seat) ? 'Sit out' : 'Bring back'}
                </button>
              </div>
            ),
          )}
        </section>
      )}
    </>
  );
}

// A team's answer, typed and sent once. `flush` is given what sends whatever is in the box,
// for the last half second of the clock. After the clue the team may stick instead.
function Answer({ now, act, flush }) {
  const [typed, setTyped] = useState('');
  const again = now.phase === 'clue';
  const send = () => typed.trim() && act.say(`answer ${now.asked} ${typed.trim()}`);
  flush.current = send;
  return (
    <form
      className="card"
      onSubmit={event => {
        event.preventDefault();
        send();
      }}
    >
      <Field
        label={again ? 'A new answer, after the clue' : 'Your team’s answer'}
        hint={again ? 'Worth 1 point, if your first answer was wrong.' : 'Worth 2 points now. It can’t be changed once it is sent.'}
        value={typed}
        maxLength={40}
        enterKeyHint="send"
        onChange={event => setTyped(event.target.value)}
      />
      <div className="row">
        <button type="submit" className="button" disabled={!typed.trim()}>
          Send {again ? 'the new answer' : 'our answer'}
        </button>
        {again && (
          <button type="button" className="button second" onClick={() => act.say(`stick ${now.asked}`)}>
            Stick with ours
          </button>
        )}
      </div>
    </form>
  );
}

// What the phone's own team has said to the question so far.
const Ours = ({ now, me }) => (
  <section className="card">
    <Said who={me} mine words={now.mine} nothing="no answer" note={now.second ? 'unaided' : ''} />
    {now.second && <Said words={now.second} note="after the clue" />}
  </section>
);

// The reveal: the answer, and every team's answers with what they scored.
function Reveal({ now, me, act }) {
  const mine = now.marks.find(mark => mark.who === me);
  const verdict = !mine ? '' : mine.got === 2 ? 'Right, unaided: 2 points' : mine.got === 1 ? 'Right after the clue: 1 point' : 'Not this time';
  return (
    <>
      <p className="note">The answer</p>
      <p className="headline answer">{now.right}</p>
      {verdict && <h2 className="headline verdict">{verdict}</h2>}
      <section className="card marks">
        {now.marks.map(mark => (
          <div key={mark.who}>
            <Said who={mark.who} mine={mark.who === me} words={mark.first} nothing="no answer" note={mark.got === 2 ? '+2' : ''} tone="good" />
            {mark.second && <Said words={mark.second} note={mark.got === 1 ? '+1, after the clue' : 'after the clue'} tone={mark.got === 1 ? 'good' : ''} />}
          </div>
        ))}
        {/* The marshal may overrule the quizmaster's marks while the answer is showing. It is
            shut until wanted, so that it is not in the way of the answers. */}
        {me >= 0 && me === now.marshal && (
          <details className="marshal">
            <summary>Overrule a mark</summary>
            {now.marks.map(mark => (
              <div key={mark.who} className="row">
                <Person seat={mark.who} />
                {[2, 1, 0].map(got => (
                  <button key={got} type="button" className="button second" disabled={got === mark.got} onClick={() => act.say(`rule ${mark.who} ${got}`)}>
                    {got}
                  </button>
                ))}
              </div>
            ))}
          </details>
        )}
      </section>
    </>
  );
}

function Play({ now, act }) {
  const flush = useRef(() => {});
  const { phase, quizmaster } = now;
  if (now.total != null) return (
    <div className="pubquiz">
      <Context round={`${now.total} out of ${now.size}`} />
      {phase === 'picking' && <p className="instruction">Pick a category on the Knob.</p>}
      {phase === 'finished' && <h2 className="headline">Round over</h2>}
      {now.question && <p className="headline">{now.question}</p>}
      {phase === 'reveal' && <p className="headline answer">{now.right}</p>}
    </div>
  );
  const big = now.display;
  const me = big ? -1 : now.you;
  const team = me >= 0 && now.teams.includes(me);
  const asker = now.table[quizmaster];
  const between = phase === 'lobby' || phase === 'finished';
  const enough = now.teams.length >= 2;
  const timed = phase === 'huddle' || phase === 'clue';
  const asked = timed || phase === 'marking' || phase === 'reveal';
  const ours = team && me === quizmaster;
  const last = now.nth >= now.size;

  // With two teams the one with the knob only asks (../../game.h: answers()).
  const asking = 'Your team asks this round and doesn’t answer. You answer when the knob goes over.';

  // What the game says of where it has got to.
  const note = {
    lobby: now.missing ? 'This game’s questions are missing from its pack.' : enough ? `${giver(now)} starts the quiz.` : 'It takes two teams.',
    passing: ours ? 'Your team asks this round’s questions. Whoever is to be quizmaster takes the knob and holds its glass.' : `This round’s questions are ${asker}’s to ask.`,
    picking: 'Say which you would like.',
    reading: ours ? 'One of your team is reading the question out from the knob.' : 'Listen: the question is being read out. You answer when it has been.',
    huddle: !team ? '' : !now.answers ? asking : now.settled ? 'Your answer is in.' : 'Confer, quietly. One answer from your team.',
    clue: !team ? '' : !now.answers ? asking : !now.again ? 'One of your team has seen the answer, so your first answer stands.' : now.settled ? 'Your team has finished.' : 'Listen to the clue. Your first answer still counts if it was right.',
    marking: 'The quizmaster is marking the answers on the knob.',
    reveal: `${giver(now)} ${!last ? 'asks the next question' : now.round >= now.rounds ? 'shows the final scores' : 'passes it on'}.`,
    finished: enough ? `${giver(now)} starts a rematch, with the same teams.` : 'It takes two teams for a rematch.',
  }[phase];

  return (
    <div className="pubquiz">
      <Context round={between || !now.rounds ? '' : `Round ${now.round} of ${now.rounds}`} points={team && phase !== 'lobby' ? now.points : undefined} />
      {phase === 'passing' && <Turn seat={quizmaster} passing />}
      {phase === 'picking' && <Turn seat={quizmaster}>to pick a category</Turn>}
      {phase === 'reading' && <Turn seat={quizmaster}>to read the question</Turn>}
      {phase === 'clue' && <Turn seat={quizmaster}>to give a clue</Turn>}
      {timed && (
        <Countdown tick={big} onEnding={() => flush.current()}>
          <span className="category">{now.category}</span>
        </Countdown>
      )}
      {phase === 'reading' && <h2 className="headline">{now.category}</h2>}
      {asked && (
        <h2 className="headline question">
          <span className="note">
            Question {now.nth} of {now.size}
            {timed ? '' : ` · ${now.category}`}
          </span>
          {now.question}
        </h2>
      )}
      {phase === 'finished' && <h2 className="headline">Final scores</h2>}
      {phase !== 'reveal' && note && <p className="instruction">{note}</p>}

      {phase === 'picking' && (
        <section className="card offer">
          {now.offer.map((category, which) => (
            <span key={which}>{category}</span>
          ))}
        </section>
      )}

      {timed && team && !now.settled && (phase === 'huddle' ? now.answers : now.again) && <Answer key={`${now.asked} ${phase}`} now={now} act={act} flush={flush} />}
      {team && asked && now.answers && phase !== 'reveal' && (now.mine || phase !== 'huddle') && <Ours now={now} me={me} />}
      {timed && now.thinking.length > 0 && (big || !team || !now.answers || now.settled || (phase === 'clue' && !now.again)) && (
        <section className="card">
          <p className="note">{phase === 'huddle' ? 'Still conferring' : 'Still to answer or stick'}</p>
          <People seats={now.thinking} all />
        </section>
      )}
      {phase === 'reveal' && <Reveal now={now} me={me} act={act} />}
      {/* The knob says this to whoever holds it, and a big screen has the marks to fit. */}
      {phase === 'reveal' && !big && <p className="instruction">{note}</p>}

      {(phase === 'finished' || (big && (phase === 'passing' || phase === 'picking'))) && now.leaderboard.board.length > 0 && (
        <section className="card">
          <Leaderboard rows={now.leaderboard.board} you={me} />
        </section>
      )}
      {between && !big && !now.missing && <Teams now={now} me={me} act={act} />}
      {phase === 'lobby' && big && now.teams.length > 0 && (
        <section className="card">
          <h2 className="headline">Teams</h2>
          <People seats={now.teams} all />
        </section>
      )}
      {/* Between two questions the marshal may end the game where it is, with its scores. */}
      {me >= 0 && me === now.marshal && now.asked > 0 && ['passing', 'picking', 'reveal'].includes(phase) && (
        <div className="row">
          <Sure key={`${now.asked} ${phase}`} sure="Sure? The scores are final" onSure={() => act.say('end')}>
            End the quiz here
          </Sure>
        </div>
      )}
      {/* Only a clock ticks, so the button is there from the question before it starts. */}
      {big && ['reading', 'huddle', 'clue'].includes(phase) && <Sound />}
    </div>
  );
}

function PubQuiz() {
  const [state, act] = useTable('pubquiz', mocks);
  // The table is heard from before the game is: until then there is nothing to show.
  const now = state?.phase ? state : null;
  // While a question is on, a big screen has no room for the title.
  const crowded = now?.display && ['huddle', 'clue', 'marking', 'reveal'].includes(now.phase);
  return (
    <Page state={now} act={act} title={crowded ? '' : 'Pub Quiz'}>
      {now && <Play now={now} act={act} />}
    </Page>
  );
}

createRoot(document.getElementById('root')).render(<PubQuiz />);
