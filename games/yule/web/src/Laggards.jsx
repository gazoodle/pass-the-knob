import { useEffect, useState } from 'react';

// Said to whoever is keeping the table waiting. Everyone sees the same line at the same time,
// because it is chosen from the clock and not at random.
export const taunts = [
  name => `Come on ${name}, what’re you playing at?`,
  name => `Any time this year, ${name}.`,
  name => `${name}, we haven’t got all night.`,
  name => `${name} is thinking. Dangerous.`,
  name => `The sprouts are going cold, ${name}.`,
  name => `Has anyone checked ${name} is still awake?`,
  name => `${name}! It’s not the Christmas cryptic crossword.`,
  name => `${name} has gone to ask the King.`,
  name => `Somebody poke ${name} with a breadstick.`,
  name => `${name}, the turkey was quicker than this.`,
  name => `We could have had pudding by now, ${name}.`,
  name => `${name} is consulting their lawyer.`,
];

// How far the table has got, who it is waiting for, and a button to nudge each of them.
export default function Laggards({ game, done, doing, act }) {
  const waiting = game.waiting || [];
  const [beat, setBeat] = useState(() => Math.floor(Date.now() / 4000));
  const [sent, setSent] = useState({});
  useEffect(() => {
    const timer = setInterval(() => setBeat(Math.floor(Date.now() / 4000)), 1000);
    return () => clearInterval(timer);
  }, []);

  const percent = game.players ? (done / game.players) * 100 : 0;
  const target = waiting.length ? waiting[beat % waiting.length] : null;
  const nudge = seat => {
    // The line on screen goes with it, so the victim reads what was said about them.
    act('/nudge', { s: seat, p: beat % taunts.length });
    // The knob takes one nudge every two seconds for each victim, so the button rests that long.
    setSent(now => ({ ...now, [seat]: true }));
    setTimeout(() => setSent(now => ({ ...now, [seat]: false })), 2200);
  };

  return (
    <section className="card laggards">
      <div className="bar">
        <div style={{ width: `${percent}%` }} />
      </div>
      {target ? (
        <>
          <p className="taunt">{target.seat === game.you ? `Everyone is waiting for you, ${target.name}.` : taunts[beat % taunts.length](target.name)}</p>
          <div className="nudges">
            {waiting
              .filter(slow => slow.seat !== game.you)
              .map(slow => (
                <button key={slow.seat} disabled={sent[slow.seat]} onClick={() => nudge(slow.seat)}>
                  {sent[slow.seat] ? 'Nudged!' : `Nudge ${slow.name}`}
                </button>
              ))}
          </div>
        </>
      ) : (
        <p className="taunt">Everyone has finished {doing}.</p>
      )}
    </section>
  );
}
