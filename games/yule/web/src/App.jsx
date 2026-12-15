import { useEffect, useRef, useState } from 'react';
import { join, post, useGame } from './api.js';
import BigScreen from './BigScreen.jsx';
import Keepsake, { useTally } from './Keepsake.jsx';
import Laggards, { taunts } from './Laggards.jsx';
import Meter from './Meter.jsx';
import Snow from './Snow.jsx';
import Tree from './Tree.jsx';
import { ding, fanfare, raspberry, trombone, unlock } from './sound.js';

export default function App() {
  const [game, refresh] = useGame();
  const nudge = useNudges(game);
  useCues(game);
  useTally(game);
  useEffect(() => {
    addEventListener('pointerdown', unlock, { once: true });
    return () => removeEventListener('pointerdown', unlock);
  }, []);

  return (
    <>
      <Snow />
      <main className="shell">
        <header>
          <h1>Would I Lie to Yule?</h1>
          {/* The host's greeting is private, so it comes from .env.local (VITE_GREETING), not the source. */}
          {import.meta.env.VITE_GREETING && <p className="from">{import.meta.env.VITE_GREETING}</p>}
        </header>
        {game ? <Screen game={game} refresh={refresh} /> : <p className="quiet">Looking for the knob&hellip;</p>}
      </main>
      {nudge && (
        <div className="toast" role="alert">
          {nudge}
        </div>
      )}
    </>
  );
}

// Makes the noise when someone nudges this phone, and names them for a few seconds.
function useNudges(game) {
  const seen = useRef(null);
  const [from, setFrom] = useState(null);
  const count = game?.nudge;
  useEffect(() => {
    if (count === undefined) return;
    const before = seen.current;
    seen.current = count;
    // The first count read is where things stood when the page opened, not a new nudge.
    if (before === null || count <= before) return;
    raspberry();
    const tally = count >= 3 ? ` That\u2019s ${count} nudges tonight.` : '';
    setFrom(`${game.nudger}: ${taunts[game.taunt % taunts.length](game.name)}${tally}`);
    const timer = setTimeout(() => setFrom(null), 3500);
    return () => clearTimeout(timer);
  }, [count]);
  return from;
}

// The sounds that go with the game: a ding when it is your turn, and a fanfare or a sad trombone
// at the reveal. Only for a change seen happen, so opening the page mid-round is quiet.
function useCues(game) {
  const cue = !game ? null : game.phase === 'stories' && game.speaking ? 'turn' : game.phase === 'reveal' ? 'reveal' : game.phase;
  const before = useRef(null);
  useEffect(() => {
    const was = before.current;
    before.current = cue;
    if (was === null || cue === was) return;
    if (cue === 'turn') ding();
    if (cue === 'reveal' && game.verdict !== 'none') (cheering(game) ? fanfare : trombone)();
  }, [cue]);
}

// Whether the reveal went this player's way.
const cheering = game => game.verdict === 'right' || (game.verdict === 'bluffer' && game.fooled > 0);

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

function Screen({ game, refresh }) {
  if (game.display) {
    const final = game.phase === 'finished';
    return <BigScreen game={game} question={game.title && <Question game={game} />} scores={game.scores && <Scores game={game} heading={final ? undefined : 'Leaderboard'} />} />;
  }
  if (game.phase === 'finished') {
    return (
      <>
        <Scores game={game} />
        <Keepsake game={game} />
      </>
    );
  }
  if (game.you < 0) return <Join game={game} refresh={refresh} />;
  const act = async (path, body) => {
    await post(path, body);
    refresh();
  };
  switch (game.phase) {
    case 'lobby':
      return <Lobby game={game} />;
    case 'briefing':
      return <Briefing game={game} act={act} />;
    case 'stories':
      return <Stories game={game} />;
    case 'voting':
      return <Voting game={game} act={act} />;
    case 'reveal':
      return <Reveal game={game} />;
    default:
      return null;
  }
}

function Join({ game, refresh }) {
  const [name, setName] = useState('');
  const [refused, setRefused] = useState(false);
  const submit = async event => {
    event.preventDefault();
    if (!name.trim()) return;
    setRefused(!(await join(name.trim())));
    refresh();
  };
  return (
    <>
      <form className="card" onSubmit={submit}>
        <h2>Pull up a chair</h2>
        <div className="joinRow">
          <input value={name} onChange={event => setName(event.target.value)} placeholder="Your name" maxLength={32} enterKeyHint="go" />
          <button className="primary">Join</button>
        </div>
        {refused && <p className="bad">That didn&rsquo;t work. Try a shorter name.</p>}
      </form>
      <Tree names={game.table} />
    </>
  );
}

function Lobby({ game }) {
  return (
    <>
      <Tree names={game.table} />
      <Meter value={game.count} max={12} label="AT THE TABLE" />
      <section className="card">
        <h2>Hello, {game.name}</h2>
        <ul className="chips">
          {game.table.map((name, seat) => (
            <li key={seat} className={seat === game.you ? 'me' : undefined}>
              {name}
            </li>
          ))}
        </ul>
        <p className="quiet">{game.count < 3 ? 'It takes three to play. Pass the knob on.' : 'Waiting for the quizmaster to pick a question.'}</p>
      </section>
    </>
  );
}

function Question({ game }) {
  return (
    <section className="card question">
      <p className="eyebrow">{game.title}</p>
      <h2>{game.prompt}</h2>
    </section>
  );
}

// What this player has to do, in the colour of their role. Nobody else should see it, so
// after the briefing it stays folded away until asked for.
function Part({ game, folded }) {
  const bluffer = game.role === 'bluffer';
  const body = (
    <>
      <h3>{bluffer ? 'You are the bluffer. Make it up.' : 'Tell the truth.'}</h3>
      <p>
        {bluffer
          ? `Invent your own story, or borrow this one: ${game.story}`
          : 'Get your real story straight: where it was, who was there, what went wrong and how it ended.'}
      </p>
      {!folded && <p className="quiet">Don&rsquo;t tell it yet. The knob calls each of you in turn.</p>}
    </>
  );
  if (!folded) return <section className={`card part ${game.role}`}>{body}</section>;
  return (
    <details className="card part folded">
      <summary>Peek at your part</summary>
      {body}
    </details>
  );
}

const Watching = () => <p className="card quiet">You joined mid-round, so watch this one. You&rsquo;re in the next.</p>;

function Briefing({ game, act }) {
  // Nobody can be ready at once, so the bluffer isn't the one still reading.
  const [left, setLeft] = useState(8);
  const dealt = `${game.title}|${game.role}|${game.story}`;
  const [stuck, setStuck] = useState(false);
  useEffect(() => {
    setLeft(8);
    setStuck(false);
    const timer = setInterval(() => setLeft(seconds => Math.max(seconds - 1, 0)), 1000);
    return () => clearInterval(timer);
  }, [dealt]);

  if (game.role === 'spectator') {
    return (
      <>
        <Question game={game} />
        <Watching />
        <Meter value={game.readies} max={game.players} label="READY" />
      </>
    );
  }
  return (
    <>
      <Question game={game} />
      <Part game={game} />
      {game.ready ? (
        <>
          <Meter value={game.readies} max={game.players} label="READY" />
          <Laggards game={game} done={game.readies} doing="getting ready" act={act} />
          <p className="quiet">The quizmaster starts the round on the knob.</p>
        </>
      ) : (
        // The countdown is words and not a button: as a greyed button it was taken for one that
        // would not press, and the one under it was pressed instead (playtest, 2026-12-14).
        <section className="actions">
          {left > 0 ? (
            <p className="quiet">Read it first ({left})</p>
          ) : (
            <button className="primary" onClick={() => act('/ready')}>
              I&rsquo;m ready
            </button>
          )}
          {left > 0 ? null : stuck ? (
            <p className="quiet">The quizmaster knows. Hang on for another question.</p>
          ) : (
            <button
              className="plain"
              onClick={() => {
                setStuck(true);
                act('/stuck');
              }}
            >
              I&rsquo;ve got nothing for this one
            </button>
          )}
        </section>
      )}
    </>
  );
}

function Stories({ game }) {
  return (
    <>
      <Question game={game} />
      <section className={`card turn ${game.speaking ? 'mine' : ''}`}>
        <p className="eyebrow">
          Story {game.turn + 1} of {game.players}
        </p>
        <h2>{game.speaking ? 'Your turn. Tell your story.' : `Waiting for ${game.speaker} to speak.`}</h2>
        <div className="bar">
          <div style={{ width: `${((game.turn + 1) / game.players) * 100}%` }} />
        </div>
      </section>
      {game.role === 'spectator' ? <Watching /> : <Part game={game} folded />}
    </>
  );
}

function Voting({ game, act }) {
  if (game.role === 'spectator') {
    return (
      <>
        <Watching />
        <Meter value={game.votes} max={game.players} label="VOTES IN" />
      </>
    );
  }
  if (game.voted) {
    return (
      <>
        <Meter value={game.votes} max={game.players} label="VOTES IN" />
        <Laggards game={game} done={game.votes} doing="voting" act={act} />
        <p className="quiet">Your vote is in. The quizmaster reveals the bluffer.</p>
      </>
    );
  }
  return (
    <section className="card">
      <p className="eyebrow">{game.title}</p>
      <h2>Who is bluffing?</h2>
      <div className="suspects">
        {game.suspects.map(suspect => (
          <button key={suspect.seat} onClick={() => act('/vote', { s: suspect.seat })}>
            {suspect.name}
          </button>
        ))}
      </div>
    </section>
  );
}

function Reveal({ game }) {
  const others = game.players - 1;
  const verdicts = {
    bluffer: ['You were the bluffer', game.fooled === others ? 'You fooled everyone!' : game.fooled ? `You fooled ${game.fooled} of the other ${others}.` : 'Nobody fell for it.', game.fooled ? 'good' : 'bad'],
    right: [`It was ${game.culprit}!`, 'You got it right.', 'good'],
    wrong: [`It was ${game.culprit}!`, 'You got it wrong.', 'bad'],
    none: [`It was ${game.culprit}!`, 'You didn’t vote in this one.', ''],
  };
  const [heading, line, tone] = verdicts[game.verdict] || verdicts.none;
  return (
    <>
      {cheering(game) && <Confetti />}
      <section className={`card verdict ${tone}`}>
        <p className="eyebrow">The bluffer</p>
        <h2>{heading}</h2>
        <p className="result">{line}</p>
      </section>
      <Scores game={game} heading="Leaderboard" />
      <p className="quiet">The quizmaster picks the next question.</p>
    </>
  );
}

function Scores({ game, heading }) {
  const ranked = [...game.scores].sort((a, b) => b.score - a.score);
  const best = ranked[0]?.score;
  const worst = ranked.at(-1)?.score;
  return (
    <section className="card">
      {!heading && <p className="eyebrow">The final reckoning</p>}
      <h2>{heading || 'Final scores'}</h2>
      <ol className="scores">
        {ranked.map((player, place) => (
          <li key={place} className={best > 0 && player.score === best ? 'winner' : undefined}>
            <span>
              {best > 0 && player.score === best && '\u{1F451} '}
              {player.name}
              {worst < best && player.score === worst && ' \u{1F944}'}
            </span>
            <b>{player.score}</b>
          </li>
        ))}
      </ol>
    </section>
  );
}
