// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import { useContext, useState } from 'react';
import { snap } from '../table.js';
import { Face, Table } from './Person.jsx';

// Taking a seat: a phone with none gives a name, and one with a seat is greeted and may take
// a selfie for it, from its camera or its pictures, or take it away. A big screen has no
// seat to take. `children` go under the greeting.
export function Join({ children }) {
  const { you, name, faces = [], display, act } = useContext(Table);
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
        <h2 className="headline">Pull up a chair</h2>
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
