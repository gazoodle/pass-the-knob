// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The horse race on a phone and on a big screen (../../main.cpp says what each is told). Both
// show the whole field, a lane for each horse. A phone also has the two buttons its horse is
// ridden with, pressed left and right in turn, and both together to jump a hurdle, where the
// horse waits until it jumps. Who is riding the knob is said on the console's page, before
// the game. The knob runs the race: this page sends its presses a few at a time and draws
// what it is told. Between races it shows the cup's scores, as every game shows scores.
import { useEffect, useRef, useState } from 'react';
import { createRoot } from 'react-dom/client';
import { Context, Countdown, Face, giver, Join, Leaderboard, Page, Sure, useTable } from 'kit';
import { mocks } from './mock.js';
import './play.css';

const ordinal = place => ['', '1st', '2nd', '3rd'][place] || `${place}th`;
// How a horse is ridden, said before the off and until the first stride: in a playtest on
// 2026-12-14 four people pressed and could not tell whether it did anything.
const how = 'Press Left, then Right, then Left, to gallop.';

// The field: a lane for each horse, with its rider's face on it. The knob's horse is the
// first, then one for each seat in order, and then the knob's spare horses. A lane is kept
// from one telling to the next and only moved, so each horse glides to where it now is.
function Track({ now, me }) {
  const { phase, riders } = now;
  return (
    <div className="track" style={{ '--riders': riders.length }}>
      {riders.map((rider, index) => (
        // Each lane's colour is far round the wheel from the one before, so neighbours differ.
        // In a race a phone's own lane comes first, because with a full table the last lanes
        // are under the buttons.
        <div key={index} className={['lane', index === me && 'mine', rider.waiting && 'waiting'].filter(Boolean).join(' ')} style={{ '--hue': (index * 137.5) % 360, order: index === me ? -1 : 0 }}>
          <span className="name">{rider.name}</span>
          <span className="run">
            {(now.hurdles ?? []).map(at => (
              <span key={at} className="hurdle" style={{ left: `${at / 10}%` }} />
            ))}
            <span className="rider" style={{ left: `${rider.at / 10}%` }}>
              <span className="horse">{'\u{1F40E}'}</span>
              <Face seat={index - 1} name={rider.name} />
            </span>
          </span>
          {/* In a race the number is the horse's place, once it has left the start. */}
          <span className="score">{phase === 'racing' && rider.at ? ordinal(rider.place) : ''}</span>
        </div>
      ))}
    </div>
  );
}

// The two buttons a horse is ridden with. A press counts only on the other side from the
// last, as the knob counts it, and the one to press next is lit: both while the horse waits
// to jump. Presses are sent a few at a time, 150 ms after the first of them, because a
// message for every press from a dozen phones is more than the knob should have to take.
// Both buttons together are a jump, which the knob takes only where the horse waits at a
// hurdle, so a rider whose fingers overlap as they gallop loses nothing. `onStride` is told
// each press that counts.
function Hooves({ racing, waiting, act, onStride }) {
  const [last, setLast] = useState(''); // The side pressed last in this race: 'l' or 'r'.
  const said = useRef({ last: '', pressed: '', timer: 0, held: new Set() });
  const send = what => {
    const now = said.current;
    now.pressed += what;
    now.timer ||= setTimeout(() => {
      act.say(`go ${now.pressed}`);
      now.pressed = '';
      now.timer = 0;
    }, 150);
  };
  const press = side => {
    if (!racing || side === said.current.last) return;
    said.current.last = side;
    setLast(side);
    onStride();
    send(side);
  };
  const jump = () => racing && send('j');

  // The arrow keys ride too, for a page open on a computer, and the space bar jumps.
  const keys = useRef(null);
  keys.current = event => {
    if (event.key === 'ArrowLeft') press('l');
    if (event.key === 'ArrowRight') press('r');
    if (event.key === ' ') event.preventDefault(), jump();
  };
  useEffect(() => {
    const key = event => keys.current(event);
    addEventListener('keydown', key);
    return () => removeEventListener('keydown', key);
  }, []);

  const button = (side, words) => (
    <button
      type="button"
      className={racing && (waiting || last !== side) ? 'next' : ''}
      onPointerDown={event => {
        event.preventDefault();
        press(side);
        if (said.current.held.has(side === 'l' ? 'r' : 'l')) jump();
        said.current.held.add(side);
      }}
      onPointerUp={() => said.current.held.delete(side)}
      onPointerCancel={() => said.current.held.delete(side)}
      onPointerLeave={() => said.current.held.delete(side)}
    >
      {words}
    </button>
  );
  return (
    <div className={racing ? 'hooves racing' : 'hooves'}>
      {button('l', 'Left')}
      {button('r', 'Right')}
    </div>
  );
}

// Whether this phone has a horse in the race that is about to start or is running.
const riding = now => !now.display && now.you >= 0 && (now.phase === 'countdown' || now.phase === 'racing');

function Play({ now, act }) {
  const { phase, riders } = now;
  const big = now.display;
  // This phone's horse: the knob's is the first, and then one for each seat in order.
  const me = big || !(now.you >= 0) ? -1 : now.you + 1;
  const marshal = me >= 0 && now.you === now.marshal;
  const rides = riding(now);
  const between = phase === 'result' || phase === 'finished';
  // How many presses have counted in this race, to show that they do: the horse moves only
  // when the knob next says. They are counted from nothing at each race.
  const stage = `${now.race} ${phase}`;
  const [counted, setCounted] = useState({ stage, strides: 0 });
  const strides = counted.stage === stage ? counted.strides : 0;

  const race = `Race ${now.race} of ${now.races}`;
  const won = riders.find(rider => rider.place === 1)?.name;
  const cup = riders.reduce((best, rider) => (rider.points > best.points ? rider : best)).name;
  const place =
    me < 0 ? 'They’re off!'
    : riders[me].waiting ? 'Jump! Press both buttons together'
    : strides === 0 ? `Go! ${how}`
    : `You are ${ordinal(riders[me].place)} of ${riders.length} · ${strides} ${strides === 1 ? 'stride' : 'strides'}`;
  const [head, note] = {
    lineup: ['', `${giver(now)} starts the race.`],
    countdown: ['', me < 0 ? '' : how],
    racing: ['', place],
    result: [`${won} won race ${now.race}`, `${giver(now)} starts the next race, and ${marshal ? 'you can end the cup below' : 'a hold on the knob ends the cup'}.`],
    finished: [`${cup} wins the cup!`, `${giver(now)} starts a new cup.`],
  }[phase];

  return (
    <div className={rides ? 'horserace riding' : 'horserace'}>
      <Context round={phase === 'lineup' || phase === 'finished' ? '' : race} />
      {phase === 'countdown' && <Countdown />}
      {head && <h2 className="headline">{head}</h2>}
      {note && <p className="instruction">{note}</p>}

      {between ? (
        <section className="card">
          <Leaderboard rows={now.leaderboard.board} you={big ? -1 : now.you} />
        </section>
      ) : (
        <Track now={now} me={me} />
      )}
      {/* The marshal's way to stop between races, where the phones otherwise have only "I'm ready". */}
      {marshal && !rides && (
        <Sure key={phase} sure="Sure? End the cup" onSure={() => act.say('end')}>
          End the cup
        </Sure>
      )}
      {!big && !(now.you >= 0) && <Join />}
      {/* The buttons are made afresh for each race, so that neither side is the last pressed. */}
      {rides && <Hooves key={now.race} racing={phase === 'racing'} waiting={riders[me].waiting} act={act} onStride={() => setCounted({ stage, strides: strides + 1 })} />}
    </div>
  );
}

function HorseRace() {
  const [state, act] = useTable('horserace', mocks);
  // The table is heard from before the game is: until then there is nothing to show.
  const now = state?.riders ? state : null;
  // A phone on its side that rides has the whole screen for the race (play.css).
  return (
    <Page state={now} act={act} title="Horse Race" alone={Boolean(now && riding(now))}>
      {now && <Play now={now} act={act} />}
    </Page>
  );
}

createRoot(document.getElementById('root')).render(<HorseRace />);
