// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import { useContext, useEffect, useState } from 'react';
import { Nudge, People, Person, Table } from 'kit';

// The game's own lines for whoever is keeping the table waiting, which go after the kit's
// (<Page taunts>).
export const taunts = [
  name => `Come on ${name}, what’re you playing at?`,
  name => `Any time this year, ${name}.`,
  name => `${name}, we haven’t got all night.`,
  name => `${name} is thinking. Dangerous.`,
  name => `The sprouts are going cold, ${name}.`,
  name => `Has anyone checked ${name} is still awake?`,
  name => `${name}! It’s not the Christmas cryptic crossword.`,
  name => `${name} has gone to ask the King.`,
  name => `Somebody poke ${name} with a breadstick.`,
  name => `${name}, the turkey was quicker than this.`,
  name => `We could have had pudding by now, ${name}.`,
  name => `${name} is consulting their lawyer.`,
];

// How far the table has got and who it is waiting for: `done` of them `have`, such as "are
// ready". It says who has yet to vote, never how anyone voted. With `act`, which a phone
// that has done its own part gives, each of the others can be nudged, with a taunt.
export default function Laggards({ now, done, have, act }) {
  const waiting = now.waiting || [];
  const [beat, setBeat] = useState(() => Math.floor(Date.now() / 4000));
  const lines = useContext(Table).taunts; // The kit's and then the game's.
  useEffect(() => {
    const timer = setInterval(() => setBeat(Math.floor(Date.now() / 4000)), 1000);
    return () => clearInterval(timer);
  }, []);

  const target = waiting.length ? waiting[beat % waiting.length] : -1;
  // Everyone sees the same line at the same time, because it is chosen from the clock. A
  // nudge takes the line on screen, so the victim reads what was said about them.
  const line = beat % lines.length;

  return (
    <section className="card">
      <p className="instruction">
        <span className="score">{done}</span> of <span className="score">{now.players}</span> {have}
      </p>
      {act && target >= 0 && <p className="taunt">{target === now.you ? `Everyone is waiting for you, ${now.table[target]}.` : lines[line](now.table[target])}</p>}
      {waiting.length > 0 && <p className="note">Waiting for</p>}
      {act ? (
        waiting.map(seat => (
          <div className="beside" key={seat}>
            <Person seat={seat} mine={seat === now.you} />
            {seat !== now.you && <Nudge seat={seat} line={line} />}
          </div>
        ))
      ) : (
        <People seats={waiting} all />
      )}
    </section>
  );
}
