// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Shove Off on a phone and on a big screen (../../main.cpp says what each is told). There is
// one board, the knob's. A phone at the table drags a piece with a finger, which asks the
// knob to push it a cell at a time, and the piece moves when the knob says it has. A big
// screen shows the board and takes nothing.
import { useEffect, useRef, useState } from 'react';
import { createRoot } from 'react-dom/client';
import { Page, useTable } from 'kit';
import { mocks } from './mock.js';
import './play.css';

const crate = 4, rock = 5; // A piece's kind, after the four colours (../../game.h).
const sides = ['top', 'right', 'bottom', 'left']; // A gate's side, and the way of a push, clockwise from up.
const kinds = ['red', 'blue', 'green', 'purple', 'crate', 'rock'];

// The pieces' and the gates' pictures, which the pack has in web/art/ (../../make-art). A
// pack with none, and this page as `npm run dev` serves it, shows plain blocks with a mark
// for each colour, so the pictures are used only once one of them has loaded.
function useArt() {
  const [art, setArt] = useState(false);
  useEffect(() => {
    const probe = new Image();
    probe.onload = () => setArt(true);
    probe.src = 'art/rock-1x1.png';
  }, []);
  return art;
}

// How long a push is waited on before another is asked for. The knob says nothing of one
// that couldn't go, so this is all that ends the wait for it.
const patience = 150;

function Board({ now, act, playing }) {
  const { size, pieces, gates } = now;
  const art = useArt();
  const board = useRef(null);
  const drag = useRef(null); // The piece under a finger, where it began and the cell the finger is over.
  const latest = useRef(pieces);
  latest.current = pieces;

  // Asks for one push towards where the finger is: along the way it is further off first,
  // and the other way if that one has been tried from this cell and got nowhere.
  const chase = () => {
    const held = drag.current;
    if (!held) return;
    const [kind, x, y] = latest.current[held.piece];
    if (kind < 0) return void (drag.current = null);
    if (held.from !== `${x},${y}`) Object.assign(held, { from: `${x},${y}`, tried: new Set(), asked: 0 });
    if (Date.now() - held.asked < patience) return;

    const across = held.column - x, down = held.row - y;
    const pushes = [
      { far: Math.abs(across), way: across > 0 ? 1 : 3 },
      { far: Math.abs(down), way: down > 0 ? 2 : 0 },
    ];
    const push = pushes.sort((one, other) => other.far - one.far).find(({ far, way }) => far > 0 && !held.tried.has(way));
    if (!push) return;
    held.tried.add(push.way);
    held.asked = Date.now();
    act.say(`push ${held.piece} ${push.way}`);
  };
  useEffect(chase, [pieces]);

  const grab = (event, piece) => {
    if (!playing || pieces[piece][0] === rock) return;
    event.currentTarget.setPointerCapture(event.pointerId);
    const [, x, y] = pieces[piece];
    drag.current = { piece, x: event.clientX, y: event.clientY, began: [x, y], column: x, row: y, from: '', tried: new Set(), asked: 0 };
  };
  const move = event => {
    const held = drag.current;
    if (!held) return;
    // A cell past the edge is what pushes a piece out through its gate.
    const cell = board.current.clientWidth / size;
    const over = (began, moved) => Math.max(-1, Math.min(size, began + Math.round(moved / cell)));
    const column = over(held.began[0], event.clientX - held.x), row = over(held.began[1], event.clientY - held.y);
    if (column !== held.column || row !== held.row) Object.assign(held, { column, row, tried: new Set() });
    chase();
  };
  const drop = () => void (drag.current = null);

  const place = (x, y, wide, high) => ({ left: `${(x / size) * 100}%`, top: `${(y / size) * 100}%`, width: `${(wide / size) * 100}%`, height: `${(high / size) * 100}%` });
  return (
    <div className={`yard${art ? ' arted' : ''}`}>
      <div className="board" ref={board} style={{ '--size': size }}>
        {gates.map(([side, from, length, colour], which) => (
          <span key={`gate${which}`} className={`gate ${sides[side]} ${kinds[colour]}`} style={{ '--from': from / size, '--length': length / size, '--cells': length, backgroundImage: art ? `url(art/gate-${kinds[colour]}-${'nesw'[side]}.png)` : undefined }}>
            <i />
          </span>
        ))}
        {pieces.map(([kind, x, y, wide, high], which) =>
          kind < 0 ? null : (
            <span
              key={which}
              className={`piece ${kinds[kind]}${playing && kind !== rock ? ' mine' : ''}${which === now.picked ? (now.held ? ' held' : ' picked') : ''}`}
              style={{ ...place(x, y, wide, high), backgroundImage: art ? `url(art/${kinds[kind]}-${wide}x${high}.png)` : undefined }}
              onPointerDown={event => grab(event, which)}
              onPointerMove={move}
              onPointerUp={drop}
              onPointerCancel={drop}
            >
              <i />
            </span>
          ),
        )}
      </div>
    </div>
  );
}

function Play({ now, act }) {
  const big = now.display;
  const seated = !big && now.you >= 0;
  const done = now.phase === 'done';
  if (now.phase === 'ready') return <p className="instruction">Level {now.level} of {now.levels} is next.</p>;
  const moves = `${now.moves} ${now.moves === 1 ? 'move' : 'moves'}`;
  return (
    <div className="shoveoff">
      <p className="where">
        Level {now.level} of {now.levels}
        {!done && <span> · {moves}</span>}
      </p>
      {done && (
        <>
          <h2 className="headline">{now.level === now.levels ? 'All done!' : 'Shoved off!'}</h2>
          <p className="instruction">
            Level {now.level} in {moves}. {now.moves <= now.par ? 'That is the fewest there is.' : `It can be done in ${now.par}.`}
          </p>
          {seated && (
            <p className="next">
              {now.level < now.levels && (
                <button type="button" className="button beckon" onClick={() => act.say(`play ${now.level + 1}`)}>
                  Play level {now.level + 1}
                </button>
              )}
              <button type="button" className="button second" onClick={() => act.say(`play ${now.level}`)}>
                Play it again
              </button>
            </p>
          )}
          {!seated && <p className="note">A tap on the knob plays the next level.</p>}
        </>
      )}
      {!done && <Board now={now} act={act} playing={seated} />}
      {!done && seated && (
        <p className="next">
          <button type="button" className="button second small" disabled={!now.undo} onClick={() => act.say('undo')}>
            Take a move back
          </button>
        </p>
      )}
      {!done && !big && <p className="note">{seated ? 'Drag a piece with a finger. Every coloured piece leaves through the gate of its colour.' : 'Join the table to move the pieces from this phone.'}</p>}
    </div>
  );
}

function ShoveOff() {
  const [state, act] = useTable('shoveoff', mocks);
  // The table is heard from before the game is: until then there is nothing to show.
  const now = state?.phase ? state : null;
  return (
    <Page state={now} act={act} title="Shove Off" alone={now?.phase === 'playing'}>
      {now && <Play now={now} act={act} />}
    </Page>
  );
}

createRoot(document.getElementById('root')).render(<ShoveOff />);
