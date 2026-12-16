// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Starts With… on a phone and on a big screen (../../main.cpp says what each is told). A
// phone is where a player is put in a side before the game, writes their answers against the
// clock, challenges an answer or owns up to one that is the same, and sees their own sheet
// marked. A big screen shows the room the letter and the clock, who has written against each
// question and never what, and then each question's answers as they are marked. It ticks for
// the last ten seconds, once someone has touched it.
import { useEffect, useRef, useState } from 'react';
import { createRoot } from 'react-dom/client';
import { Choice, Context, Countdown, Dispute, Field, giver, Leaderboard, Page, People, Person, Raise, Said, Sound, Turn, useTable } from 'kit';
import { mocks } from './mock.js';
import './play.css';

// What became of an answer, by the knob's letter for it (../../game.h's Mark): the words, and
// whether they are good news.
const marks = { w: ['', ''], n: ['nothing', ''], v: ['✓ a point', 'good'], i: ['✗ not allowed', 'bad'], s: ['the same', ''] };
const points = count => `${count} ${count === 1 ? 'point' : 'points'}`;

// The round's letter, on its tile. Until the knob has spun to one, the letters whirl in no
// order, and never the same twice running.
const letters = 'ABCDEFGHIJKLMNOPRSTW';
function Letter({ letter }) {
  const [whirl, setWhirl] = useState(0);
  useEffect(() => {
    if (letter) return undefined;
    const other = at => (at + 1 + Math.floor(Math.random() * (letters.length - 1))) % letters.length;
    const timer = setInterval(() => setWhirl(other), 90);
    return () => clearInterval(timer);
  }, [letter]);
  return (
    <span className={letter ? 'letter' : 'letter whirling'}>
      <b>{letter || letters[whirl]}</b>
    </span>
  );
}

// Before the game: each person and their side. Anyone puts themselves in one, and the
// marshal anyone. The marshal also says how long the game is.
function Sides({ now, me, act }) {
  const choices = ['No side', ...now.table.map((_, number) => `Side ${number + 1}`)].slice(0, 7);
  return (
    <section className="card">
      <h2 className="headline">Sides</h2>
      <div className="sides">
        {now.table.map((name, seat) => (
          <div className="beside" key={seat}>
            <Person seat={seat} mine={seat === me} />
            <select className="field" value={now.sides[seat]} disabled={seat !== me && me !== now.marshal} aria-label={`${name}’s side`} onChange={event => act.say(`side ${seat} ${event.target.value}`)}>
              {choices.map((words, value) => (
                <option key={value} value={value}>
                  {words}
                </option>
              ))}
            </select>
          </div>
        ))}
      </div>
      <p className="note">A side is only for the scores. Everyone answers for themselves, and a side&rsquo;s score is the average of its people&rsquo;s, so the sides need not be the same size.</p>
      {/* The marshal says how long the game is. */}
      {me === now.marshal &&
        [
          [1, 'A short game: up to 8 rounds of 12 questions'],
          [0, 'A long game: up to 12 rounds of 18 questions'],
        ].map(([short, words]) => (
          <Choice key={short} chosen={(now.boxes === 18 ? 0 : 1) === short} onChoose={() => act.say(`length ${short}`)}>
            {words}
          </Choice>
        ))}
    </section>
  );
}

// A phone's sheet while it is written: a box for each question, with a hint under any that
// is off the letter. What is typed is the page's own until it is sent, a quarter of a second
// after the last letter, so typing is never interrupted by what the knob says back. What the
// knob has of this phone's answers fills the boxes at first, which is how a page opened
// again gets its answers back. `flush` is given what sends every box still unsent, for the
// last half second of the clock.
function Sheet({ now, act, flush }) {
  const [typed, setTyped] = useState(now.mine);
  const pending = useRef(new Map()); // Boxes changed and not yet sent: the question, and its timer.
  const latest = useRef(typed);
  latest.current = typed;

  const send = question => {
    if (!pending.current.has(question)) return;
    clearTimeout(pending.current.get(question));
    pending.current.delete(question);
    act.say(`answer ${question} ${latest.current[question]}`);
  };
  flush.current = () => [...pending.current.keys()].forEach(send);
  const change = (question, words) => {
    setTyped(typed.map((old, at) => (at === question ? words : old)));
    clearTimeout(pending.current.get(question));
    pending.current.set(question, setTimeout(() => send(question), 250));
  };

  return (
    <form onSubmit={event => event.preventDefault()}>
      {now.asks.map((ask, question) => (
        <Field
          key={question}
          label={`${question + 1}. ${ask}`}
          value={typed[question]}
          maxLength={40}
          enterKeyHint="next"
          hint={now.off.includes(question) ? `That doesn’t start with ${now.letter}` : ''}
          onChange={event => change(question, event.target.value)}
          onBlur={() => send(question)}
        />
      ))}
    </form>
  );
}

// A big screen while everyone writes: every question, and who has written against it.
const Grid = ({ now }) => (
  <div className="grid" style={{ gridTemplateRows: `repeat(${Math.ceil(now.asks.length / 2)}, auto)` }}>
    {now.asks.map((words, question) => (
      <div key={question}>
        <span>
          {question + 1}. {words}
        </span>
        <People seats={now.who[question]} />
      </div>
    ))}
  </div>
);

// Marking: everyone's answer to the question, and what the table is deciding, if anything.
// A phone can doubt any answer, and say its own is the same as another's.
function Marking({ now, me, act }) {
  const names = now.table;
  const of = seat => now.shown.find(one => one.who === seat);
  const quoted = seat => `${names[seat]}’s “${of(seat)?.answer}”`;
  const asked = now.dispute;
  return (
    <>
      {asked && <Dispute>{asked.same ? `Is ${quoted(asked.by)} the same as ${quoted(asked.about)}?` : `Will ${quoted(asked.about)} do? ${names[asked.by]} doubts it.`}</Dispute>}
      <section className="card answers">
        {now.shown.map(one => {
          const others = now.shown.filter(other => other.group === one.group && other.who !== one.who).map(other => names[other.who]);
          const [words, tone] = marks[one.mark];
          return (
            <Said key={one.who} who={one.who} words={one.answer} mine={one.who === me} note={one.mark === 's' ? `the same as ${others.join(', ')}` : words} tone={tone}>
              {me >= 0 && <Raise onPress={() => act.say(`challenge ${now.question} ${one.who}`)}>{one.mark === 'i' ? 'Allow it after all?' : 'Challenge'}</Raise>}
              {me >= 0 && one.who !== me && of(me) && of(me).group !== one.group && <Raise onPress={() => act.say(`same ${now.question} ${one.who}`)}>Same as mine</Raise>}
            </Said>
          );
        })}
      </section>
    </>
  );
}

// A player's own sheet, marked as far as the marking has got.
const Marked = ({ now }) => (
  <section className="card">
    <h2 className="headline">Your sheet: {points(now.points)} so far</h2>
    <div className="sheet">
      {now.asks.map((words, question) => {
        const [became, tone] = marks[now.marks[question]];
        return (
          <div key={question}>
            <span>
              {question + 1}. {words}
              {now.mine[question] && <span className="said">{now.mine[question]}</span>}
            </span>
            <span className={tone || 'quiet'}>{became}</span>
          </div>
        );
      })}
    </div>
  </section>
);

// The end: everyone's points, and the sides' averages beside them.
const Final = ({ now, me }) => (
  <>
    <section className="card">
      <Leaderboard rows={now.leaderboard.board} you={me} />
    </section>
    {now.side_scores.length > 0 && (
      <section className="card">
        <h2 className="headline">Sides</h2>
        <div className="averages">
          {[...now.side_scores]
            .sort((one, other) => other.tenths - one.tenths)
            .map(side => (
              <div key={side.side}>
                <People seats={now.table.map((_, seat) => seat).filter(seat => now.sides[seat] === side.side)} />
                <span className="score">{(side.tenths / 10).toFixed(1)}</span>
              </div>
            ))}
        </div>
      </section>
    )}
  </>
);

function Play({ now, act }) {
  const flush = useRef(() => {});
  const { phase, table: names } = now;
  const big = now.display;
  const me = big ? -1 : now.you;
  const timed = phase === 'countdown' || phase === 'writing';
  const ask = phase === 'marking' ? `${now.asks[now.question]}, starting with ${now.letter}` : '';

  // What the game says of where it has got to: a headline and an instruction.
  const [head, note] = {
    sides: ['', now.missing ? 'This game’s questions are missing from its pack.' : now.can_start ? `${giver(now)} starts the game.` : 'It takes two to play.'],
    spin: ['', ''],
    countdown: ['Starts with…', 'Get ready.'],
    writing: ['', me < 0 ? '' : 'Anything will do, as long as it starts with the letter. A point if nobody else has it.'],
    marking: [ask, `${me < 0 ? '' : 'Read yours out. Challenge any you doubt, and own up if yours is the same. '}A tap on the knob goes on to the next question.`],
    marked: [`Round ${now.round} is marked`, now.round === now.rounds ? `${giver(now)} shows the scores.` : `${giver(now)} goes on to the next spin.`],
    finished: ['Final scores', `${giver(now)} plays again.`],
  }[phase];
  const round = phase === 'sides' || phase === 'finished' ? '' : `Round ${phase === 'spin' ? now.round + 1 : now.round} of ${now.rounds}`;

  return (
    <div className="startswith">
      <Context round={round} points={me >= 0 && phase !== 'sides' ? now.points : undefined} />
      {timed && (
        <Countdown
          tick={big}
          onEnding={() => flush.current()}
          notice={now.done && (seconds => `Everyone has finished. Ending in ${seconds}`)}
        >
          <Letter letter={now.letter} />
        </Countdown>
      )}
      {phase === 'spin' && (
        <Turn seat={now.spinner} passing={now.passing}>
          spins the knob
        </Turn>
      )}
      {head && <h2 className="headline">{head}</h2>}
      {note && <p className="instruction">{note}</p>}

      {phase === 'sides' && me >= 0 && <Sides now={now} me={me} act={act} />}
      {phase === 'writing' && me >= 0 && now.mine && <Sheet key={`${now.round} ${now.asks.join('|')}`} now={now} act={act} flush={flush} />}
      {phase === 'writing' && big && now.who && <Grid now={now} />}
      {phase === 'marking' && <Marking now={now} me={me} act={act} />}
      {me >= 0 && now.mine && !timed && <Marked now={now} />}
      {phase === 'finished' && <Final now={now} me={me} />}
      {big && ['sides', 'spin', 'countdown', 'writing'].includes(phase) && <Sound />}
    </div>
  );
}

function StartsWith() {
  const [state, act] = useTable('startswith', mocks);
  // The table is heard from before the game is: until then there is nothing to show.
  const now = state?.phase ? state : null;
  // A big screen has no room for the title while the questions are on it.
  const crowded = now?.display && now.phase === 'writing';
  return (
    <Page state={now} act={act} title={crowded ? '' : 'Starts With…'}>
      {now && <Play now={now} act={act} />}
    </Page>
  );
}

createRoot(document.getElementById('root')).render(<StartsWith />);
