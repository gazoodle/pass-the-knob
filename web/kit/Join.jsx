// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import { useContext, useState } from 'react';
import { snap } from '../table.js';
import { Sure } from './GoAhead.jsx';
import { Face, Table } from './Person.jsx';

// Taking a seat: a phone with none gives a name, and one with a seat is greeted and may take
// a selfie for it, from its camera or its pictures, or take it away. A big screen has no
// seat to take. `children` go under the greeting.
//
// A phone with no seat is first asked whether it is one of the people whose pages are
// closed (docs/style/phone.md; owner, 2026-12-24), and a tap on one, and a second to be
// sure, takes that seat back. Why: a phone that came back in another browser or a private
// tab was a stranger, typed its name a little differently and became a second player. The
// knob gives a seat back to whoever says its name (Table::join(), engine/table/table.cpp).
export function Join({ children }) {
  const { you, name, table = [], away = [], faces = [], display, act } = useContext(Table);
  const [typed, setTyped] = useState('');
  const [refused, setRefused] = useState(false);
  const [unusable, setUnusable] = useState(false);
  if (display) return null;

  if (!(you >= 0)) {
    const join = async event => {
      event.preventDefault();
      if (typed.trim()) setRefused(!(await act.join(typed.trim())));
    };
    return (
      <section className="card">
        {away.length > 0 && <h2 className="headline">Are you one of these?</h2>}
        {away.length > 0 && (
          <div className="returning">
            {away.map(seat => (
              <Sure key={seat} className="choice" sure={`Sure? Sit down as ${table[seat]}`} onSure={async () => setRefused(!(await act.join(table[seat])))}>
                <Face seat={seat} />
                <span>{table[seat]}</span>
              </Sure>
            ))}
          </div>
        )}
        <h2 className="headline">{away.length > 0 ? 'Or pull up a chair' : 'Pull up a chair'}</h2>
        <form className="row" onSubmit={join}>
          <input className="field" value={typed} placeholder="Your name" maxLength={16} enterKeyHint="go" autoComplete="off" aria-label="Your name" onChange={event => setTyped(event.target.value)} />
          <button className="button">Join</button>
        </form>
        {refused && <p className="bad">That didn&rsquo;t work. Try another name.</p>}
      </section>
    );
  }

  const selfie = async () => {
    const picture = await snap();
    if (picture !== null) setUnusable(!picture || !(await act.selfie(picture)));
  };
  return (
    <section className="card">
      <h2 className="headline">Hello, {name}</h2>
      <div className="row">
        <span className="portrait">
          <Face seat={you} />
        </span>
        <button type="button" className="button" onClick={selfie}>
          {faces[you] ? 'Change your selfie' : 'Take a selfie'}
        </button>
        {faces[you] && (
          <button type="button" className="button plain" onClick={() => act.selfie('')}>
            Remove it
          </button>
        )}
      </div>
      {unusable && <p className="bad">That picture couldn&rsquo;t be used. Try another.</p>}
      {children}
    </section>
  );
}
