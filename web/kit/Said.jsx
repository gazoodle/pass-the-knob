// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What a player put in, as every page shows it and takes it (docs/look-and-feel.md).
import { useId } from 'react';
import { Person } from './Person.jsx';

// Something a player wrote or chose, shown back: who, if `who` is their seat, and what, on
// paper. With nothing put in it says `nothing`. `note` is what became of it, in a few words,
// and `tone` whether that is 'good' or 'bad'. `mine` marks it as the phone's own. `children`
// are what can be said about it, such as <Raise> buttons, and go under it.
export function Said({ who, words, nothing = 'nothing', note = '', tone = '', mine = false, children }) {
  return (
    <div className="saying">
      <div>
        {who !== undefined && <Person seat={who} mine={mine} />}
        <span className={words ? 'said' : 'said nothing'}>{words || nothing}</span>
        {note && <span className={`became ${tone}`}>{note}</span>}
      </div>
      {children && <div className="row">{children}</div>}
    </div>
  );
}

// A box to type in, with the game's words for it above and a hint under it, such as what is
// wrong with what was typed. Everything else given goes to the box itself.
export function Field({ label, hint = '', ...box }) {
  const id = useId();
  return (
    <div className="asked">
      <label htmlFor={id}>{label}</label>
      <input id={id} className="field" autoComplete="off" {...box} />
      {hint && <p className="hint">{hint}</p>}
    </div>
  );
}
