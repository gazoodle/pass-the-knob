// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// People, as every page shows them (docs/look-and-feel.md). Their looks are in kit.css.
import { createContext, useContext } from 'react';
import { badge, picture } from '../table.js';

// The table as the knob last told it (web/table.js): `table` is the names by seat and `faces`
// each seat's selfie. Whatever shows a page provides it, so that anything on the page can draw
// a person from their seat alone.
export const Table = createContext({ table: [], faces: [] });

// The face of whoever is in a seat: their selfie, or else their initials on a colour of their
// own. `name` is for someone who has no seat, such as whoever holds the knob. `large` is
// for a face shown big: a big screen then shows the selfie's larger picture, where it has one.
export function Face({ seat = -1, name, large = false }) {
  const { table, faces, display } = useContext(Table);
  const selfie = (large && display && picture(faces?.[seat], true)) || picture(faces?.[seat]);
  if (selfie) return <img className="face" src={selfie} alt="" />;

  const { hue, letters } = badge(table[seat] ?? name ?? '');
  return (
    <span className="face" style={{ '--hue': hue }} aria-hidden="true">
      <span>{letters}</span>
    </span>
  );
}

// A person: their face and their name on one line, which never wraps. `also` is the other
// seat of a pair, whose face goes beside the first, and `name` is then both their names.
// `mine` marks the chip as the phone's own. `note` is a few quiet words after the name, such
// as an age. Someone whose phone has no page open (engine/table.h) is shown dimmed.
export function Person({ seat = -1, name, also = -1, mine = false, note = '' }) {
  const { table, away = [] } = useContext(Table);
  const whose = name ?? table[seat] ?? '';
  const classes = ['person', mine && 'mine', away.includes(seat) && 'away'].filter(Boolean).join(' ');
  return (
    <span className={classes} title={whose} style={{ '--letters': Math.min(4, [...whose].length) }}>
      <Face seat={seat} name={whose} />
      {also >= 0 && <Face seat={also} />}
      <span className="name">{whose}</span>
      {note && <span className="aside">{note}</span>}
    </span>
  );
}

// Several people, the phone's own chip marked. On one line, where they would not all fit
// they are faces alone. With `all`, every name is shown and the chips take as many lines as
// they need, for a page that is saying who is at the table. `notes` is a note for each seat.
export function People({ seats, all = false, notes = [] }) {
  const { you } = useContext(Table);
  const chips = seats.map(seat => <Person key={seat} seat={seat} mine={you >= 0 && seat === you} note={notes[seat]} />);
  return all ? <div className="everyone">{chips}</div> : (
    <div className="people">
      <div>{chips}</div>
    </div>
  );
}
