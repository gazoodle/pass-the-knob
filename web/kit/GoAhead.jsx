// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import { useContext, useState } from 'react';
import { giver } from '../table.js';
import { Nudge } from './Nudge.jsx';
import { Table } from './Person.jsx';

// A button that asks twice: pressed once it says `sure`, and pressed again it does it.
export function Sure({ children, sure, onSure, className = 'button second' }) {
  const [asked, setAsked] = useState(false);
  return (
    <button
      type="button"
      className={className}
      onClick={() => {
        if (asked) onSure();
        setAsked(!asked);
      }}
    >
      {asked ? sure : children}
    </button>
  );
}

// The bar at the top of a player's page while a game waits for a go-ahead (engine/table.h):
// everyone's "I'm ready", and for the marshal the button that gives it and the one that takes
// the game back a step. It stays at the top as the page is moved, so that it is seen without
// looking for it and covers none of a game's own buttons. Page puts it there.
export function GoAhead() {
  const state = useContext(Table);
  const { you, marshal, table: names, gate, act } = state;
  if (!(you >= 0) || !gate) return null;

  const mine = marshal === you;
  const late = gate.waiting ?? [];
  const who = late.map(seat => names[seat]).join(', ');
  let words = '';
  let press = null;
  if (gate.what && mine) {
    words = gate.warned ? `Not ready: ${who}. Press again to go anyway.` : who ? `Not ready yet: ${who}.` : '';
    press = (
      <button type="button" className="button" onClick={() => act.tell('go')}>
        {gate.what}
      </button>
    );
  } else if (gate.what) {
    const wanted = gate.what[0].toLowerCase() + gate.what.slice(1);
    const from = giver(state);
    if (!gate.everyone) {
      words = `${from} says when to ${wanted}.`;
    } else {
      const ready = !late.includes(you);
      words = ready ? `You are ready. ${from} says when to ${wanted}.` : gate.warned ? `Everyone is waiting for you to be ready to ${wanted}.` : `Say when you are ready to ${wanted}.`;
      press = (
        <button type="button" className={ready ? 'button second' : 'button'} onClick={() => act.tell(`ready ${ready ? 0 : 1}`)}>
          {ready ? 'Not ready after all' : 'I’m ready'}
        </button>
      );
    }
  }
  // A new go-ahead makes a new button, so one pressed once for the last doesn't stay sure.
  const back = gate.back && mine && (
    <Sure key={JSON.stringify(gate)} sure="Sure? Take it back" onSure={() => act.tell('back')}>
      Back a step
    </Sure>
  );
  if (!words && !press && !back) return null;

  return (
    <div className="goahead">
      {words && <p>{words}</p>}
      {press}
      {/* Anyone may nudge those a go-ahead for everyone is waiting for. */}
      {gate.what && gate.everyone && late.filter(seat => seat !== you).map(seat => <Nudge key={seat} seat={seat} named />)}
      {back}
    </div>
  );
}
