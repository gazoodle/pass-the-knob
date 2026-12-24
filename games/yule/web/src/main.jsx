// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Would I Lie to Yule? on a phone and on a big screen (../../main.cpp says what each is told),
// built on the kit (web/kit). A phone is where a player reads their secret part, says they are
// ready, votes for whoever they think made their story up, and nudges whoever keeps the table
// waiting. A big screen has no seat, so it is told nobody's part: it shows the room the
// question, whose story it is, who is waited for and, at the reveal, who was fooled.
//
// The game's own play is the tree with a bauble for everyone, the snow, the part that folds
// away, its own taunts for a nudge, and the keepsake picture at the end (play.css, tree.css).
import { useEffect, useRef, useState } from 'react';
import { createRoot } from 'react-dom/client';
import { Choice, Context, Countdown, Join, Leaderboard, Lobby, Nudges, Page, People, Person, Turn, useTable } from 'kit';
import Keepsake, { useTally } from './Keepsake.jsx';
import Laggards, { taunts } from './Laggards.jsx';
import Snow from './Snow.jsx';
import Tree from './Tree.jsx';
import { mocks } from './mock.js';
import { ding, fanfare, trombone, unlock } from './sound.js';
import './play.css';
import './tree.css';

// Whether the reveal went this player's way.
const cheering = now => now.verdict === 'right' || (now.verdict === 'bluffer' && now.fooled > 0);

// The sounds that go with the game: a ding when it is your turn, and a fanfare or a sad
// trombone at the reveal. Only for a change seen happen, so opening the page mid-round is quiet.
function useCues(now) {
  const cue = !now ? null : now.phase === 'stories' && now.speaking ? 'turn' : now.phase;
  const before = useRef(null);
  useEffect(() => {
    const was = before.current;
    before.current = cue;
    if (was === null || cue === was) return;
    if (cue === 'turn') ding();
    if (cue === 'reveal' && now.verdict !== 'none') (cheering(now) ? fanfare : trombone)();
  }, [cue]);
}

// Gold and red paper falling once, for a reveal that went well.
function Confetti() {
  const pieces = useRef(
    Array.from({ length: 36 }, () => ({
      left: `${Math.random() * 100}%`,
      background: ['#fbbf24', '#d2473a', '#7bd1a0', '#fff'][Math.floor(Math.random() * 4)],
      animationDelay: `${Math.random() * 0.8}s`,
      animationDuration: `${2.2 + Math.random() * 1.6}s`,
    })),
  );
  return (
    <div className="confetti" aria-hidden="true">
      {pieces.current.map((style, index) => (
        <i key={index} style={style} />
      ))}
    </div>
  );
}

const Question = ({ now }) => (
  <section className="card">
    <p className="note">{now.title}</p>
    <h2 className="headline">{now.prompt}</h2>
  </section>
);

// What this player has to do, in the colour of their role. Nobody else should see it, so
// after the briefing it stays folded away until asked for.
function Part({ now, folded = false }) {
  const bluffer = now.role === 'bluffer';
  const body = (
    <>
      <p className="instruction">
        <b>{bluffer ? 'You are the bluffer. Make it up.' : 'Tell the truth.'}</b>
      </p>
      <p className="instruction">{bluffer ? `Invent your own story, or borrow this one: ${now.story}` : 'Get your real story straight: where it was, who was there, what went wrong and how it ended.'}</p>
      {!folded && <p className="note">Don&rsquo;t tell it yet. The knob calls each of you in turn.</p>}
    </>
  );
  if (!folded) return <section className={`card part ${now.role}`}>{body}</section>;
  return (
    <details className="card part">
      <summary>Peek at your part</summary>
      {body}
    </details>
  );
}

const Watching = () => <p className="note">You joined mid-round, so watch this one. You&rsquo;re in the next.</p>;

// Who was dealt in, so someone with no phone can see they are not in this round.
const Playing = ({ now }) =>
  now.playing?.length > 0 && (
    <section className="card">
      <p className="note">Playing this round</p>
      <People seats={now.playing} all />
    </section>
  );

// A dealt-in player's briefing: their part, and then saying they are ready. Nobody can be
// ready at once, so that the bluffer isn't the one still reading: the knob counts the time
// to read it. It is made afresh for each question dealt.
function Briefing({ now, act }) {
  const [stuck, setStuck] = useState(false);
  const reading = now.countdown?.left > 0;
  return (
    <>
      {/* The time is words and a bar, and not a button: as a greyed button it was taken for
          one that would not press, and the one under it was pressed instead (playtest,
          2026-12-14). */}
      {reading && !now.ready && (
        <Countdown>
          <span>Read it first</span>
        </Countdown>
      )}
      <Question now={now} />
      <Part now={now} />
      {now.ready ? (
        <>
          <Laggards now={now} done={now.readies} have="are ready" act={act} />
          <p className="note">The quizmaster starts the round on the knob.</p>
        </>
      ) : (
        !reading && (
          <div className="actions">
            <button type="button" className="button" onClick={() => act.say('ready')}>
              I&rsquo;m ready
            </button>
            {stuck ? (
              <p className="note">The quizmaster knows. Hang on for another question.</p>
            ) : (
              <button
                type="button"
                className="button plain"
                onClick={() => {
                  setStuck(true);
                  act.say('stuck');
                }}
              >
                I&rsquo;ve got nothing for this one
              </button>
            )}
          </div>
        )
      )}
    </>
  );
}

// The reveal in a phone's own words: who it was, and how this phone did.
function Verdict({ now }) {
  const others = now.players - 1;
  const [line, tone] = {
    bluffer: [now.fooled === others ? 'You fooled everyone!' : now.fooled ? `You fooled ${now.fooled} of the other ${others}.` : 'Nobody fell for it.', now.fooled ? 'good' : 'bad'],
    right: ['You got it right.', 'good'],
    wrong: ['You got it wrong.', 'bad'],
    none: ['You didn’t vote in this one.', ''],
  }[now.verdict];
  return (
    <section className={`card verdict ${tone}`}>
      {now.verdict === 'bluffer' ? <h2 className="headline">You were the bluffer</h2> : <Turn seat={now.culprit}>was the bluffer</Turn>}
      <p className={`instruction ${tone}`}>{line}</p>
    </section>
  );
}

const Scores = ({ now, final = false }) => (
  <section className="card">
    <h2 className="headline">{final ? 'Final scores' : 'Leaderboard'}</h2>
    <Leaderboard rows={now.leaderboard.board} you={now.display ? -1 : now.you} />
  </section>
);

// Whose story it is, and how far round the table the stories have got.
const Story = ({ now }) => (
  <>
    <Context round={`Story ${now.turn + 1} of ${now.players}`} />
    {now.speaking ? <h2 className="headline yourturn">Your turn. Tell your story.</h2> : <Turn seat={now.speaker}>is telling their story</Turn>}
  </>
);

function Phone({ now, act }) {
  const { phase } = now;
  const watching = now.role === 'spectator';
  if (phase === 'finished') {
    return (
      <>
        <Scores now={now} final />
        <Keepsake now={now} />
      </>
    );
  }
  // Someone with no seat gives a name, whatever the game is doing.
  if (now.you < 0) {
    return (
      <>
        <Join />
        <Tree names={now.table} />
      </>
    );
  }
  if (phase === 'lobby') {
    return (
      <>
        <Tree names={now.table} />
        <Join>
          <People all seats={now.table.map((_, seat) => seat)} />
          <p className="note">{now.count < 3 ? 'It takes three to play. Pass the knob on.' : 'Waiting for the quizmaster to pick a question.'}</p>
        </Join>
        <Nudges />
      </>
    );
  }
  if (phase === 'briefing' && !watching) return <Briefing key={`${now.title}|${now.role}|${now.story}`} now={now} act={act} />;
  if (phase === 'briefing') {
    return (
      <>
        <Question now={now} />
        <Watching />
        <Laggards now={now} done={now.readies} have="are ready" />
      </>
    );
  }
  if (phase === 'stories') {
    return (
      <>
        <Question now={now} />
        <Story now={now} />
        {watching ? <Watching /> : <Part now={now} folded />}
      </>
    );
  }
  if (phase === 'voting' && !watching && !now.voted) {
    return (
      <section className="card">
        <p className="note">{now.title}</p>
        <h2 className="headline">Who is bluffing?</h2>
        <div className="suspects">
          {now.suspects.map(seat => (
            <Choice key={seat} onChoose={() => act.say(`vote ${seat}`)}>
              <Person seat={seat} />
            </Choice>
          ))}
        </div>
      </section>
    );
  }
  if (phase === 'voting') {
    return (
      <>
        {watching && <Watching />}
        <Laggards now={now} done={now.votes} have="have voted" act={watching ? undefined : act} />
        {!watching && <p className="note">Your vote is in. The quizmaster reveals the bluffer.</p>}
      </>
    );
  }
  return (
    <>
      {cheering(now) && <Confetti />}
      <Verdict now={now} />
      <Scores now={now} />
      <p className="note">The quizmaster picks the next question.</p>
    </>
  );
}

// Who caught the bluffer and who was fooled, by name. "Nobody fell for it" was taken for the
// voters' result, and for a fault in the scores, by a whole table (playtest, 2026-12-14).
function outcome({ table, culprit, caught = [], taken_in: fooled = [] }) {
  const list = seats => new Intl.ListFormat('en-GB').format(seats.map(seat => table[seat]));
  if (!caught.length && !fooled.length) return 'Nobody voted.';
  if (!caught.length) return `${table[culprit]} fooled ${list(fooled)}!`;
  return `${list(caught)} guessed right.${fooled.length ? ` ${table[culprit]} fooled ${list(fooled)}.` : ''}`;
}

function BigScreen({ now }) {
  const { phase } = now;
  if (phase === 'lobby') {
    return (
      <div className="hall">
        <Tree names={now.table} />
        <Lobby>
          <p className="instruction">{now.count < 3 ? 'It takes three to play. Pass the knob on.' : 'Waiting for the quizmaster to pick a question.'}</p>
        </Lobby>
      </div>
    );
  }
  if (phase === 'finished') return <Scores now={now} final />;
  if (phase === 'reveal') {
    return (
      <>
        <section className="card verdict">
          <Turn seat={now.culprit}>was the bluffer</Turn>
          <p className="instruction">{outcome(now)}</p>
        </section>
        <Scores now={now} />
      </>
    );
  }
  return (
    <>
      <Question now={now} />
      {phase === 'stories' && <Story now={now} />}
      {phase === 'briefing' && <Laggards now={now} done={now.readies} have="are ready" />}
      {phase === 'voting' && <Laggards now={now} done={now.votes} have="have voted" />}
      <Playing now={now} />
    </>
  );
}

function Yule() {
  const [state, act] = useTable('yule', mocks);
  // The table is heard from before the game is: until then there is nothing to show.
  const now = state?.phase ? state : null;
  useCues(now);
  useTally(now);
  // A browser makes no sound until a touch on the page has ended, and the door is tried at
  // every one (web/kit/Nudge.jsx says why).
  useEffect(() => {
    const touches = ['pointerup', 'touchend', 'click', 'keydown'];
    touches.forEach(touch => addEventListener(touch, unlock));
    return () => touches.forEach(touch => removeEventListener(touch, unlock));
  }, []);

  const Shown = now?.display ? BigScreen : Phone;
  return (
    <Page state={now} act={act} title="Would I Lie to Yule?" taunts={taunts}>
      {now && (
        <div className="yule">
          <Snow />
          <div className="play">
            {/* The host's greeting is private, so it comes from .env.local (VITE_GREETING), not the source. */}
            {import.meta.env.VITE_GREETING && <p className="note">{import.meta.env.VITE_GREETING}</p>}
            <Shown now={now} act={act} />
          </div>
        </div>
      )}
    </Page>
  );
}

createRoot(document.getElementById('root')).render(<Yule />);
