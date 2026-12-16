// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Ravenous Raptors on a big screen and on a phone (../../main.cpp says what each is told).
// The game is watched on the big screen, which shows the pen with the knob's raptor at the
// bottom. A phone shows the pen too, turned so its own raptor is at the bottom, above the
// three buttons it plays with. The knob runs the game: this page sends each press and draws
// what it is told, carrying the food on at its speed between one telling and the next. After
// a round it shows the stashes, as every game shows scores.
import { useEffect, useRef } from 'react';
import { createRoot } from 'react-dom/client';
import { Countdown, giver, Join, Leaderboard, Page, Sound, useTable } from 'kit';
import { mocks } from './mock.js';
import './play.css';

const circle = 3600; // Angles are tenths of a degree, clockwise from the top, as the knob has them.

// The pen, drawn afresh every frame from what the knob last said. `mine` is this phone's
// raptor, or -1.
function Pen({ now, mine }) {
  const canvas = useRef(null);
  // What the knob last said and when, and when each raptor last munched, as this page saw
  // it, with how many munches it had.
  const seen = useRef({ now: null, told: 0, bites: [] });
  if (seen.current.now !== now) {
    const told = performance.now();
    const { bites } = seen.current;
    now.raptors.forEach((raptor, index) => {
      if (bites[index]?.munches !== raptor.munches) bites[index] = { munches: raptor.munches, at: bites[index] ? told : 0 };
    });
    seen.current = { now, told, bites, mine };
  }
  seen.current.mine = mine;

  useEffect(() => {
    const pen = canvas.current;
    const ink = pen.getContext('2d');
    let frame = 0;
    const draw = () => {
      frame = requestAnimationFrame(draw);
      const { now: state, told, bites, mine } = seen.current;

      const scale = devicePixelRatio || 1;
      const width = pen.clientWidth, height = pen.clientHeight;
      if (pen.width !== Math.round(width * scale) || pen.height !== Math.round(height * scale)) {
        pen.width = Math.round(width * scale);
        pen.height = Math.round(height * scale);
      }
      ink.setTransform(scale, 0, 0, scale, 0, 0);
      ink.clearRect(0, 0, width, height);

      const time = performance.now();
      const { raptors, food, step } = state;
      const size = Math.min(width, height) / 2 - 4;
      const slot = circle / raptors.length;
      // The pen is turned so that this phone's raptor, or on a big screen the knob's, is at the bottom.
      const turned = circle / 2 - Math.max(mine, 0) * slot;
      const at = (angle, radius) => {
        const turn = ((angle + turned) / circle) * 2 * Math.PI;
        return [width / 2 + Math.sin(turn) * radius * size, height / 2 - Math.cos(turn) * radius * size];
      };
      const emoji = (what, [x, y], em) => {
        ink.font = `${em * size}px system-ui, sans-serif`;
        ink.fillText(what, x, y);
      };
      ink.textAlign = 'center';
      ink.textBaseline = 'middle';

      // The ground, and the ring the food goes round.
      ink.fillStyle = '#1f5a40';
      ink.beginPath();
      ink.arc(width / 2, height / 2, size, 0, 2 * Math.PI);
      ink.fill();
      ink.strokeStyle = '#2a7354';
      ink.lineWidth = size * 0.16;
      ink.beginPath();
      ink.arc(width / 2, height / 2, size * 0.42, 0, 2 * Math.PI);
      ink.stroke();

      // The food, carried on from where the knob last said it was.
      const since = state.phase === 'playing' ? (time - told) / 1000 : 0;
      for (const [id, angle, speed] of food) emoji('\u{1F356}', at(angle + speed * since, 0.36 + (id % 3) * 0.06), 0.1);

      raptors.forEach((raptor, index) => {
        const home = index * slot;
        const hue = (index * 137.5) % 360;
        const lean = Math.abs(raptor.aim) === 2;
        const biting = time - (bites[index]?.at || 0) < 180;

        // Its fence, behind it, with a gap while it is broken.
        ink.strokeStyle = raptor.broken ? '#e64632' : `hsl(${hue} 60% 55%)`;
        ink.lineWidth = size * 0.035;
        ink.setLineDash(raptor.broken ? [size * 0.03, size * 0.05] : []);
        ink.beginPath();
        for (let along = -0.42; along <= 0.42; along += 0.07) ink.lineTo(...at(home + along * slot, 0.78));
        ink.stroke();
        ink.setLineDash([]);

        // Its stash and its name, outside the fence.
        ink.fillStyle = index === mine ? '#ffc440' : '#fff';
        ink.font = `700 ${size * 0.1}px system-ui, sans-serif`;
        ink.fillText(`\u{1F356}${raptor.stash}`, ...at(home, 0.9));
        ink.font = `600 ${size * 0.055}px system-ui, sans-serif`;
        ink.fillText(raptor.name, ...at(home + (raptors.length > 3 ? 0.3 : 0.16) * slot, 0.9));

        // Its body, and its head on the end of its neck. A raptor's right, looking into the
        // pen, is anticlockwise. A lean puts the head out by the fence next door.
        const body = at(home, 0.66);
        const head = lean ? at(home - Math.sign(raptor.aim) * slot * 0.5, 0.72) : at(home - raptor.aim * step, 0.5);
        ink.strokeStyle = `hsl(${hue} 60% 45%)`;
        ink.lineWidth = size * 0.06;
        ink.lineCap = 'round';
        ink.beginPath();
        ink.moveTo(...body);
        ink.lineTo(...head);
        ink.stroke();
        ink.fillStyle = `hsl(${hue} 60% 45%)`;
        ink.beginPath();
        ink.arc(...body, size * 0.085, 0, 2 * Math.PI);
        ink.fill();
        ink.fillStyle = `hsl(${hue} 70% ${biting ? 75 : 55}%)`;
        ink.beginPath();
        ink.arc(...head, size * (biting ? 0.085 : 0.065), 0, 2 * Math.PI);
        ink.fill();
        // Its eyes, which go wide in a lean.
        ink.fillStyle = '#fff';
        for (const side of [-1, 1]) {
          ink.beginPath();
          ink.arc(head[0] + side * size * 0.028, head[1], size * (lean ? 0.03 : 0.018), 0, 2 * Math.PI);
          ink.fill();
        }
        ink.fillStyle = '#000';
        for (const side of [-1, 1]) {
          ink.beginPath();
          ink.arc(head[0] + side * size * 0.028, head[1], size * 0.009, 0, 2 * Math.PI);
          ink.fill();
        }
        if (biting) emoji('\u{1F4A5}', head, lean ? 0.16 : 0.07);
      });
    };
    draw();
    return () => cancelAnimationFrame(frame);
  }, []);

  return <canvas ref={canvas} className="pen" />;
}

// The three buttons a raptor is played with. The arrow keys and the space bar play too, for
// a page open on a computer.
function Jaws({ say }) {
  const latest = useRef(say);
  latest.current = say;
  useEffect(() => {
    const key = event => {
      if (event.target.tagName === 'INPUT') return;
      if (event.key === 'ArrowLeft') latest.current('l');
      if (event.key === 'ArrowRight') latest.current('r');
      if (event.key === ' ') event.preventDefault(), latest.current('m');
    };
    addEventListener('keydown', key);
    return () => removeEventListener('keydown', key);
  }, []);
  const button = (what, words, className = '') => (
    <button
      type="button"
      className={className}
      aria-label={{ l: 'Turn left', r: 'Turn right' }[what]}
      onPointerDown={event => {
        event.preventDefault();
        say(what);
      }}
    >
      {words}
    </button>
  );
  return (
    <div className="jaws">
      {button('l', '◀')}
      {button('m', 'MUNCH', 'munch')}
      {button('r', '▶')}
    </div>
  );
}

function Play({ now, act }) {
  const { phase, raptors } = now;
  const big = now.display;
  // The knob's raptor is the first, and then one for each seat in order, while there is room.
  const mine = !big && now.you >= 0 && now.you + 1 < raptors.length && now.you < 5 ? now.you + 1 : -1;
  const timed = phase === 'countdown' || phase === 'playing';

  const winners = raptors.filter(raptor => raptor.stash === now.best).map(raptor => raptor.name);
  const [head, note] = {
    lineup: ['', `Turn your head, and munch the food as it goes by. ${giver(now)} starts the round.`],
    countdown: ['', 'Get ready'],
    playing: ['', 'Lean right over to bite a hole in the fence next door.'],
    result: [`${winners.join(' and ')} ${winners.length > 1 ? 'win' : 'wins'}!`, `${giver(now)} starts another round.`],
  }[phase];

  return (
    <div className="raptors">
      {timed && <Countdown tick={big} />}
      {head && <h2 className="headline">{head}</h2>}
      {note && <p className="instruction">{note}</p>}

      {phase === 'result' ? (
        <section className="card">
          <Leaderboard rows={now.leaderboard.board} you={big ? -1 : now.you} />
        </section>
      ) : (
        <Pen now={now} mine={mine} />
      )}
      {!big && !(now.you >= 0) && <Join />}
      {mine >= 0 && phase !== 'result' && <Jaws say={what => phase === 'playing' && act.say(what)} />}
      {big && phase !== 'result' && <Sound />}
    </div>
  );
}

function Raptors() {
  const [state, act] = useTable('raptors', mocks);
  // The table is heard from before the game is: until then there is nothing to show.
  const now = state?.raptors ? state : null;
  return (
    <Page state={now} act={act} title="Ravenous Raptors">
      {now && <Play now={now} act={act} />}
    </Page>
  );
}

createRoot(document.getElementById('root')).render(<Raptors />);
