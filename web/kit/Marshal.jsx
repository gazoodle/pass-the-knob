// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import { useContext, useEffect, useRef, useState } from 'react';
import { snap } from '../table.js';
import { role } from '../table/role.js';
import { Sure } from './GoAhead.jsx';
import { Face, Table } from './Person.jsx';

// A seat's row in the marshal's controls: its face and its name, to put right, a selfie for
// someone with no phone to send their own, or one taken away, and a way to take the seat
// away. Once a controller has connected, a choice of which plays as the seat
// (engine/table.h), from those connected and the one it has.
function Seat({ seat }) {
  const { table: names, faces = [], away = [], pads = [], controllers = [], page, act } = useContext(Table);
  const [name, setName] = useState(names[seat]);
  const [bad, setBad] = useState(false);
  const pad = pads[seat] ?? -1;

  const selfie = async () => {
    const picture = await snap();
    if (picture === null) return;
    setBad(!picture || !(await act.selfie(picture, seat)));
  };

  return (
    <div className="seat">
      <div className="row">
        <Face seat={seat} />
        <input className="field" value={name} maxLength={16} autoComplete="off" aria-label={`The name of seat ${seat + 1}`} onChange={event => setName(event.target.value)} />
      <button type="button" className="button second" onClick={() => name.trim() && act.tell(`rename ${seat} ${name.trim()}`)}>
        Rename
      </button>
      </div>
      <div className="row">
      <button type="button" className="button second" onClick={selfie}>
        {bad ? 'That picture couldn’t be used' : faces[seat] ? 'New selfie' : 'Selfie'}
      </button>
      {faces[seat] && (
        <button type="button" className="button second" onClick={() => act.selfie('', seat)}>
          Remove selfie
        </button>
      )}
      {(controllers.includes(true) || pad >= 0) && (
        <select className="field" value={pad} aria-label={`The controller of seat ${seat + 1}`} onChange={event => act.tell(`pad ${seat} ${event.target.value}`)}>
          <option value={-1}>No controller</option>
          {[0, 1, 2, 3].map(
            n =>
              (controllers[n] || pad === n) && (
                <option key={n} value={n}>
                  Controller {n + 1}
                  {controllers[n] ? '' : ' (off)'}
                </option>
              ),
          )}
        </select>
      )}
      {/* Someone whose page is closed may have gone home, and a game that waits for phones
          will wait for theirs: the marshal can take their seat away between games. */}
      {away.includes(seat) && (
        <p className="note">
          {names[seat]}&rsquo;s page is closed.{page === '' ? ' If they have gone, take their seat away.' : ''}
        </p>
      )}
      {page === '' && (
        <Sure sure="Sure? Take it away" onSure={() => act.tell(`unseat ${seat}`)}>
          Take seat away
        </Sure>
      )}
      </div>
    </div>
  );
}

// The marshal's part of every player's page: who the marshal is, a way to ask to be, and for
// the marshal the controls that put the table right (engine/table.h). Page puts it at the
// foot of the page, so that the marshal has them in every game.
export function Marshal() {
  const told = useContext(Table);
  const { you, marshal, asking, table: names, page, act, power } = told;
  const low = power && !power.usb && power.bars <= 1;
  const secret = useRef({ at: 0, taps: 0 });
  const [steam, setSteam] = useState(false);
  function uncover() {
    const now = performance.now();
    const key = secret.current;
    if (now - key.at > 800) key.taps = 0;
    key.at = now;
    if (++key.taps === 3) {
      setSteam(true);
      key.taps = 0;
    }
  }
  useEffect(() => {
    setSteam(false);
    secret.current.taps = 0;
  }, [page, marshal, you]);

  const [heir, setHeir] = useState('');

  // This phone asked and was not made the marshal, which the page says until the table next changes.
  // `told` is new each time the knob says anything.
  const asked = useRef(false);
  const [refused, setRefused] = useState(false);
  useEffect(() => {
    setRefused(asked.current && asking !== you && marshal !== you);
    asked.current = you >= 0 && asking === you;
  }, [told]);

  if (!(you >= 0)) return null;
  const said = role(told, refused);

  return (
    <section className="card marshal">
      <p className="instruction" style={{ touchAction: 'manipulation' }}
        onClick={marshal === you && page === '' ? uncover : undefined}>{said.words}</p>
      {/* The marshal is usually whose knob it is, and can't see its About page while people play
          (owner, 2026-12-20: "an underlying worry"). */}
      {marshal === you && power && (
        <p className={low ? 'note beckon gentle' : 'note'}>
          The knob: {power.words}{low && '. Plug it in soon.'}
        </p>
      )}
      {steam && marshal === you && page === '' && (
        <button type="button" className="button second" onClick={() => {
          setSteam(false);
          act.tell('steam');
        }}>Spring a leak</button>
      )}
      {said.button && (
        <button type="button" className="button second" onClick={() => act.tell(said.button.say)}>
          {said.button.words}
        </button>
      )}
      {marshal === you && (
        <details>
          <summary>Marshal&rsquo;s controls</summary>
          {/* A row is made again when its seat's name changes, so the box shows the new one. */}
          {names.map((name, seat) => (
            <Seat key={`${seat} ${name}`} seat={seat} />
          ))}
          {page !== '' && <p className="note">A seat can be taken away between games, not during one.</p>}
          {/* The end of the people, and the start of what is for the whole table. */}
          <hr />
          {/* Stops the game where it is, as a long hold on the knob does (engine/table.h). */}
          {page !== '' && (
            <div className="row">
              <Sure sure="Sure? Abandon it" onSure={() => act.tell('abandon')}>
                Abandon game
              </Sure>
            </div>
          )}
          <div className="row">
            <button type="button" className="button second" onClick={() => act.tell('codes')}>
              Show the joining codes on the knob
            </button>
          </div>
          <div className="row">
            <select className="field" value={heir} aria-label="Who to hand the role to" onChange={event => setHeir(event.target.value)}>
              <option value="">Hand the role to&hellip;</option>
              {names.map((name, seat) => seat !== you && <option key={seat} value={seat}>{name}</option>)}
            </select>
            <button type="button" className="button second" onClick={() => heir !== '' && act.tell(`marshal ${heir}`)}>
              Hand the role on
            </button>
          </div>
          <p className="note">It is theirs at once. They need their page open.</p>
        </details>
      )}
    </section>
  );
}
