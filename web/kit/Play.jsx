// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What happens the same way in every game's play (docs/look-and-feel.md): where the game has
// got to, whose go it is, a countdown, and something the table must decide.
import { useContext, useEffect, useRef, useState } from 'react';
import { Person, Table } from './Person.jsx';

// The strip that says where a game has got to: the round, whose go it is, and the phone's
// own points. Each is left out by not giving it. `round` is the game's words, such as
// "Round 2 of 8", `turn` the seat whose go it is, with `doing` for what they are doing, such
// as "spins", and `points` a number.
export function Context({ round, turn, doing = '', points }) {
  if (!round && !(turn >= 0) && points === undefined) return null;
  return (
    <div className="context">
      {round && <span>{round}</span>}
      {turn >= 0 && (
        <span>
          <Person seat={turn} /> {doing}
        </span>
      )}
      {points !== undefined && (
        <span>
          You have <span className="score">{points}</span> {points === 1 ? 'point' : 'points'}
        </span>
      )}
    </div>
  );
}

// Whose go it is, as a headline: the knob on its way to them (`passing`), or them and what
// they do, which is `children` in the game's words, such as "spins the knob". The phone's
// own chip is marked.
export function Turn({ seat, passing = false, children }) {
  const { you } = useContext(Table);
  const who = <Person seat={seat} mine={you >= 0 && seat === you} />;
  return <p className="turn headline">{passing ? <>Pass the knob to {who}</> : <>{who} {children}</>}</p>;
}

// A sound is made only once the page has been touched, which a browser insists on.
export const audio = new (window.AudioContext || window.webkitAudioContext)();
function beep(pitch, seconds) {
  if (audio.state !== 'running') return;
  const tone = audio.createOscillator();
  const loud = audio.createGain();
  tone.frequency.value = pitch;
  loud.gain.setValueAtTime(0.2, audio.currentTime);
  loud.gain.exponentialRampToValueAtTime(0.001, audio.currentTime + seconds);
  tone.connect(loud).connect(audio.destination);
  tone.start();
  tone.stop(audio.currentTime + seconds);
}

// The button that lets a big screen tick: shown until it has been pressed. A page puts it
// where a countdown is coming.
export function Sound() {
  const [on, setOn] = useState(audio.state === 'running');
  if (on) return null;
  return (
    <button type="button" className="button second sound" onClick={() => audio.resume().then(() => setOn(true))}>
      Tap for the clock&rsquo;s tick
    </button>
  );
}

// A countdown: a bar that starts full and empties, and the time left beside it. The time is
// the game's, which the knob says each second and to a page as it loads (`countdown` in the
// table, engine/countdown.h): the milliseconds until it `starts`, during which the bar stays
// full and the seconds to go are shown large, those `left`, and the `total` the bar was full at.
// Between the knob's words the bar runs on this page's own clock. `time` is for a page that
// shows a time of its own making, as the specimen does. The last ten seconds are marked, and
// with `tick` they tick, if <Sound> was pressed. `onEnding` is called once, half a second
// before the end, for a page to send what it still holds. `children` go before the bar: the
// thing the time is for, such as a letter.
export function Countdown({ time, tick = false, onEnding, children }) {
  const said = useContext(Table).countdown;
  time ??= said;
  // The time is read afresh each time this is drawn, and the timer only has it drawn again.
  // A time kept from the last tick is up to a tenth of a second old: drawn against a clock
  // just set by the knob it was before the start, and the bar flashed full at every answer
  // typed (seen on a big screen, 2026-12-15).
  const [, redraw] = useState(0);
  const now = performance.now();
  // What the knob said is counted from when it was said, and each time it speaks the clock is
  // set by it.
  const clock = useRef({});
  if (clock.current.time !== time) clock.current = { time, begins: now + (time?.starts ?? 0), ends: now + (time?.left ?? 0) };
  const done = useRef({ said: -1, ending: false });
  useEffect(() => {
    const timer = setInterval(() => redraw(count => count + 1), 100);
    return () => clearInterval(timer);
  }, []);

  const { begins, ends } = clock.current;
  const total = time?.total ?? 1;
  const remaining = Math.max(ends - now, 0);
  const seconds = Math.ceil(remaining / 1000);
  const running = now >= begins;
  const urgent = Boolean(time) && running && seconds <= 10;
  useEffect(() => {
    if (!time) return;
    if (remaining >= 500) done.current.ending = false;
    else if (!done.current.ending) {
      done.current.ending = true;
      onEnding?.();
    }
    if (tick && urgent && seconds !== done.current.said) beep(seconds ? 880 : 220, seconds ? 0.06 : 0.7);
    done.current.said = seconds;
  });

  // Between a game's times there is none, and only what the time was for is shown.
  if (!time) return children ?? null;
  return (
    <div className={urgent ? 'countdown urgent' : running ? 'countdown' : 'countdown soon'}>
      {children}
      <div className="bar">
        <i style={{ width: `${(running ? Math.min(remaining / total, 1) : 1) * 100}%` }} />
      </div>
      <span className="time">{running ? `${Math.floor(seconds / 60)}:${String(seconds % 60).padStart(2, '0')}` : Math.ceil((begins - now) / 1000)}</span>
    </div>
  );
}

// Something the table must decide, which whoever holds the knob enters: a challenge, a claim
// that two answers are the same, a foul. `children` are the question, in the game's words.
export function Dispute({ children }) {
  return (
    <section className="card dispute">
      <p className="note">The table decides, and whoever holds the knob enters it.</p>
      <p className="headline">{children}</p>
    </section>
  );
}

// A button that raises something for the table to decide, or says what happened in play,
// such as "Challenge" under an answer. It is small, to go several to a line.
export function Raise({ children, onPress }) {
  return (
    <button type="button" className="button second small" onClick={onPress}>
      {children}
    </button>
  );
}

// The button that asks for a break, in a game that has them (engine/game.h): the game rests
// at its next stop until everyone says they are ready again, so it waits for whoever went.
// Once anyone has asked, it says who. `children` are the game's words for when the break
// comes, such as "after this question". Only someone at the table can ask.
export function Pause({ children = 'soon' }) {
  const { you, pause, table: names, knob, act } = useContext(Table);
  if (pause !== undefined) {
    return (
      <p className="note">
        {pause === you ? 'You' : pause >= 0 ? names[pause] : knob} asked for a break, which comes {children}.
      </p>
    );
  }
  if (!(you >= 0)) return null;
  return (
    <button type="button" className="button second small" onClick={() => act.tell('pause')}>
      I need a break
    </button>
  );
}
