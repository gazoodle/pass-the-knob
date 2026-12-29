// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What happens the same way in every game's play (docs/look-and-feel.md): where the game has
// got to, whose go it is, a countdown, and something the table must decide.
import { useContext, useEffect, useRef, useState } from 'react';
import { People, Person, Table } from './Person.jsx';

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
export function beep(pitch, seconds) {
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

// The game's time on this page's own clock: when it begins and ends, and now. The page is
// drawn again ten times a second while this is used.
function useClock(time) {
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
  useEffect(() => {
    const timer = setInterval(() => redraw(count => count + 1), 100);
    return () => clearInterval(timer);
  }, []);
  return { now, begins: clock.current.begins, ends: clock.current.ends };
}

// Time running down, drawn the same way everywhere (docs/style/phone.md and big-screen.md;
// owner, 2026-12-24): a bar across the top of the job that empties, with the seconds in it,
// red for the last ten. <Page> puts it at the top of every page while the game's time runs,
// so it is in the same place in every game and no game draws its own. The time is the
// game's, which the knob says each second and to a page as it loads (`countdown` in the
// table, engine/countdown.h): the milliseconds until it `starts`, during which the bar is
// full, those `left`, and the `total` the bar was full at. Between the knob's words it runs
// on this page's own clock. `time` is for a page that shows a time of its own making.
export function TimeBar({ time }) {
  const said = useContext(Table).countdown;
  time ??= said;
  const { now, begins, ends } = useClock(time);
  if (!time) return null;

  const running = now >= begins;
  const remaining = running ? Math.max(ends - now, 0) : time.total;
  // A time that has run out has nothing left to show, though the game may not have taken
  // it back yet.
  if (remaining <= 0) return null;
  const seconds = Math.ceil(remaining / 1000);
  const left = seconds < 60 ? String(seconds) : `${Math.floor(seconds / 60)}:${String(seconds % 60).padStart(2, '0')}`;
  // The seconds are written twice, light on the empty bar and dark on what is left of it,
  // so they can be read wherever the edge between the two has got to.
  const gone = 100 - Math.min(remaining / (time.total || 1), 1) * 100;
  return (
    <div className={running && seconds <= 10 ? 'timebar urgent' : 'timebar'} role="timer" aria-label={`${seconds} seconds left`}>
      <span>{left}</span>
      <i style={{ clipPath: `inset(0 ${gone}% 0 0)` }}>{left}</i>
    </div>
  );
}

// A phone that is not in the game says so, and who is playing, and shows no control
// (docs/style/phone.md; owner, 2026-12-24). The page's shell shows it to a phone with no
// seat (Page.jsx), and a game shows it to a seat it has not dealt in, with `children` saying
// when it will be.
export function Watching({ children }) {
  const { table = [] } = useContext(Table);
  return (
    <section className="card watching">
      <h2 className="headline">You are watching</h2>
      {children && <p className="instruction">{children}</p>}
      {table.length > 0 && <People seats={table.map((_, seat) => seat)} />}
    </section>
  );
}

// What a game does with its time, and what the time is for. The bar itself is the page's
// (TimeBar, above). The last ten seconds tick with `tick`, if <Sound> was pressed.
// `onEnding` is called once, half a second before the end, for a page to send what it still
// holds. `children` are the thing the time is for, such as a letter. `notice` is for a time
// that has been cut short: it is given the seconds left, and what it says flashes. `time`
// is for a page that shows a time of its own making, as the specimen does, and has its bar
// here.
export function Countdown({ time, tick = false, onEnding, notice, children }) {
  const said = useContext(Table).countdown;
  const own = Boolean(time);
  time ??= said;
  const { now, begins, ends } = useClock(time);
  const done = useRef({ said: -1, ending: false });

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
  const hurry = notice && running && <p className="hurry">{notice(seconds)}</p>;
  if (!own && !children && !hurry) return null;
  return (
    <div className="countdown">
      {children}
      {own && <TimeBar time={time} />}
      {hurry}
    </div>
  );
}

// Get Ready: the notice that a game's time is about to begin (owner, 2026-12-15), over the
// whole of every page, which <Page> puts there. A game asks the knob for it (get_ready() in
// games/sdk/knob.h) and the knob's own screen shows the same. The seconds to go are a number
// that pulses as each begins, in a wheel that empties, and then "Go" is shown over the play,
// which has started. A big screen ticks, if <Sound> was pressed. `time` and `go` are for a
// page that shows one of its own making, as the specimen does.
const GO_MS = 500;
export function GetReady({ time, go }) {
  const table = useContext(Table);
  time ??= table.countdown;
  go ??= table.go;
  const { now, begins } = useClock(time);
  const left = time?.ready ? begins - now : 0;
  const count = left > 0 && left <= time.ready ? Math.ceil(left / 1000) : 0;
  const going = Boolean(go) && now - go < GO_MS;

  const said = useRef(-1);
  useEffect(() => {
    const say = count || (going ? 0 : -1);
    if (table.display && say >= 0 && say !== said.current) beep(say ? 880 : 1320, say ? 0.06 : 0.35);
    said.current = say;
  });

  if (going) {
    return (
      <div className="get-ready go" aria-hidden="true">
        <b className="number">Go</b>
      </div>
    );
  }
  if (!count) return null;
  return (
    <div className="get-ready" role="status">
      <p className="headline">Get Ready</p>
      <div className="wheel">
        <svg viewBox="0 0 100 100" aria-hidden="true">
          <circle className="rim" cx="50" cy="50" r="46" />
          <circle className="gauge" cx="50" cy="50" r="46" pathLength="1" strokeDasharray="1" strokeDashoffset={1 - left / time.ready} />
        </svg>
        {/* A new number is a new element, so its pulse starts again. */}
        <b key={count} className="number">
          {count}
        </b>
      </div>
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

// A vote of the table's, on every phone and big screen at once (owner, 2026-12-17). It is
// open, for the fun of it: `votes` has a number for each seat, 1 for, -1 against and 0 for
// none yet, and each side shows the faces of those on it as they vote. `children` are the
// question in the game's words, `note` who asked it, and `yes` and `no` the words of the two
// sides. With `onVote` this phone votes, and is given true for and false against: its buttons
// beckon until it has, it may change its mind until the vote ends, and a phone that can
// vibrate does so as a vote it can vote on opens (an iPhone can't, from a page).
export function Vote({ children, note, votes, yes = 'Allow', no = 'Disallow', onVote }) {
  const { you } = useContext(Table);
  const mine = votes[you] ?? 0;
  const voter = Boolean(onVote);
  useEffect(() => {
    if (voter && !mine) navigator.vibrate?.(200);
    // Only a new vote, or becoming a voter, buzzes: not each vote that comes in.
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [children, voter]);

  return (
    <section className="card vote" role="status">
      <p className="headline">{children}</p>
      {note && <p className="note">{note}</p>}
      <div className="sides">
        {[
          [1, yes],
          [-1, no],
        ].map(([side, words]) => {
          const seats = votes.flatMap((vote, seat) => (vote === side ? [seat] : []));
          const label = (
            <>
              {words} <span className="count">{seats.length}</span>
            </>
          );
          const look = mine === side ? 'button' : mine ? 'button second' : 'button second beckon';
          return (
            <div key={side} className={side > 0 ? 'side for' : 'side against'}>
              {voter ? (
                <button type="button" className={look} aria-pressed={mine === side} onClick={() => onVote(side > 0)}>
                  {label}
                </button>
              ) : (
                <p className="headline">{label}</p>
              )}
              <People seats={seats} />
            </div>
          );
        })}
      </div>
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
