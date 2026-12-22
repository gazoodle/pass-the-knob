// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The people, on the marshal's page (web/kit/Marshal.jsx): a line each that says who they are
// and how they play, and opens, one at a time, to what the marshal can put right. Above them
// is the way to seat someone with no phone, who shares the knob or has a controller.
import { useContext, useRef, useState } from 'react';
import { snap } from '../../table.js';
import { Sure } from '../GoAhead.jsx';
import { Face, Table } from '../Person.jsx';

// The controllers a seat may be given: those connected, and the one it has though it is off.
function Controllers({ value, label, none, onChange }) {
  const { controllers = [] } = useContext(Table);
  if (!controllers.includes(true) && value < 0) return null;
  return (
    <select className="field" value={value} aria-label={label} onChange={event => onChange(Number(event.target.value))}>
      <option value={-1}>{none}</option>
      {[0, 1, 2, 3].map(n => (controllers[n] || value === n) && (
        <option key={n} value={n}>
          Controller {n + 1}
          {controllers[n] ? '' : ' (off)'}
        </option>
      ))}
    </select>
  );
}

// Someone with no phone is given a seat. The box keeps the keyboard, so a table of them is a
// name and Enter each (owner, 2026-12-21: one knob, one marshal and six people sharing it).
// Their age and their selfie are on their line afterwards.
function Add() {
  const { table: names, act } = useContext(Table);
  const [name, setName] = useState('');
  const [pad, setPad] = useState(-1);
  const [failed, setFailed] = useState(false);
  const box = useRef(null);

  const add = async event => {
    event.preventDefault();
    const whose = name.trim();
    if (!whose) return;
    const seat = names.length; // The new seat is the last.
    const added = await act.seat(whose);
    setFailed(!added);
    if (!added) return;
    if (pad >= 0) act.tell(`pad ${seat} ${pad}`);
    setName('');
    setPad(-1);
    box.current?.focus();
  };

  return (
    <>
      <p className="note">Someone with no phone? Give them a seat. They share the knob, or play with a controller once one is connected.</p>
      <form className="row" onSubmit={add}>
        <input ref={box} className="field" value={name} placeholder="Their name" maxLength={16} enterKeyHint="done" autoComplete="off" aria-label="Their name" onChange={event => setName(event.target.value)} />
        <Controllers value={pad} label="How they play" none="On the knob" onChange={setPad} />
        <button className="button">Add</button>
      </form>
      {failed && <p className="bad">That didn&rsquo;t work. The table is full, or won&rsquo;t have that name, or the game isn&rsquo;t taking anyone now.</p>}
    </>
  );
}

// What the marshal can put right for one seat.
function Actions({ seat }) {
  const { you, table: names, ages = [], faces = [], pads = [], away = [], phoneless = [], page, act } = useContext(Table);
  const [name, setName] = useState(names[seat]);
  const [years, setYears] = useState(ages[seat] || '');
  const [bad, setBad] = useState(false);

  const selfie = async () => {
    const picture = await snap();
    if (picture === null) return;
    setBad(!picture || !(await act.selfie(picture, seat)));
  };
  const rename = event => {
    event.preventDefault();
    if (name.trim()) act.tell(`rename ${seat} ${name.trim()}`);
  };
  const age = event => {
    event.preventDefault();
    act.age(seat, String(years).trim() || 0);
    document.activeElement.blur();
  };
  // The role goes only to someone whose page is open (engine/role.h).
  const heir = seat !== you && !phoneless.includes(seat) && !away.includes(seat);

  return (
    <div className="actions">
      <form className="row" onSubmit={rename}>
        <input className="field" value={name} maxLength={16} enterKeyHint="done" autoComplete="off" aria-label={`The name of seat ${seat + 1}`} onChange={event => setName(event.target.value)} />
        <button className="button second">Rename</button>
      </form>
      <form className="row" onSubmit={age}>
        <input className="field short" value={years} type="number" inputMode="numeric" min="0" max="120" placeholder="Age" aria-label={`The age of seat ${seat + 1}`} onChange={event => setYears(event.target.value)} />
        <button className="button second">Set age</button>
        <p className="note">Some games go easier on a child.</p>
      </form>
      <div className="row">
        <button type="button" className="button second" onClick={selfie}>
          {bad ? 'That picture couldn’t be used' : faces[seat] ? 'New selfie' : 'Selfie'}
        </button>
        {faces[seat] && (
          <button type="button" className="button second" onClick={() => act.selfie('', seat)}>
            Remove selfie
          </button>
        )}
        <Controllers value={pads[seat] ?? -1} label={`The controller of seat ${seat + 1}`} none="No controller" onChange={pad => act.tell(`pad ${seat} ${pad}`)} />
      </div>
      <div className="row">
        {heir && (
          <Sure sure="Sure? It is theirs at once" onSure={() => act.tell(`marshal ${seat}`)}>
            Make them the marshal
          </Sure>
        )}
        {/* Someone whose page is closed may have gone home, and a game that waits for phones
            will wait for theirs: the marshal can take their seat away between games. */}
        {page === '' ? (
          <Sure sure="Sure? Take it away" onSure={() => act.tell(`unseat ${seat}`)}>
            Take seat away
          </Sure>
        ) : (
          <p className="note">A seat can be taken away between games, not during one.</p>
        )}
      </div>
    </div>
  );
}

export function People() {
  const { you, marshal, table: names, ages = [], pads = [], away = [], phoneless = [] } = useContext(Table);
  const [opened, setOpened] = useState(''); // The name of whoever's line is open, which a seat that moves keeps.

  return (
    <>
      <Add />
      {names.map((name, seat) => {
        const pad = pads[seat] ?? -1;
        const plays = pad >= 0 ? `Controller ${pad + 1}` : phoneless.includes(seat) ? 'Knob' : away.includes(seat) ? 'Page closed' : 'Phone';
        const on = opened === name;
        return (
          <div key={name} className="seat">
            <button type="button" className="line" aria-expanded={on} onClick={() => setOpened(on ? '' : name)}>
              <Face seat={seat} />
              <span className="name">{name}</span>
              {seat === marshal && <span className="tag gold">{seat === you ? 'You' : 'Marshal'}</span>}
              {ages[seat] > 0 && <span className="tag">{ages[seat]}</span>}
              <span className={plays === 'Page closed' ? 'tag bad' : 'tag'}>{plays}</span>
            </button>
            {on && <Actions seat={seat} />}
          </div>
        );
      })}
    </>
  );
}
