// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import { useContext, useEffect, useRef, useState } from 'react';
import { Table } from './Person.jsx';

// How the game that is running is played, before it is: every phone and big screen shows the
// same few lines, and the marshal reads them out (owner, 2026-12-20, after a pub where
// "no one knew what to expect and I was no help either because neither did I"). The lines
// are the game's `how` file, a line each, which its pack serves at /how.txt (tools/pack).
//
// It is open until the first go-ahead this page sees given in the game, which is the game
// starting, and after that it is a line to open again. A table that plays the same game
// again is not shown it twice. Page puts it above the play while it is open and under it
// once it is shut, so that it is not in the way of a round.
export function useHow() {
  const { page, gate } = useContext(Table);
  const [lines, setLines] = useState([]);
  const [shutFor, setShutFor] = useState(() => sessionStorage.knobHow ?? ''); // The game it was last shut for.
  const open = Boolean(page) && shutFor !== page;
  useEffect(() => {
    if (!page) return;
    fetch('/how.txt')
      .then(answer => (answer.ok ? answer.text() : ''))
      .then(words => setLines(words.split('\n').map(line => line.trim()).filter(Boolean)))
      .catch(() => {}); // A game with nothing to say of itself is played without.
  }, [page]);

  // A go-ahead that was waited for and no longer is has been given.
  const waited = useRef(false);
  useEffect(() => {
    if (waited.current && !gate?.what) shut(true);
    waited.current = Boolean(gate?.what);
  }, [gate?.what]);
  const shut = now => {
    sessionStorage.knobHow = now ? page : '';
    setShutFor(now ? page : '');
  };

  return { lines: page ? lines : [], open, shut };
}

export function HowTo({ how, big = false }) {
  if (!how.lines.length) return null;
  const list = (
    <ol className="how">
      {how.lines.map(line => (
        <li key={line}>{line}</li>
      ))}
    </ol>
  );
  // A big screen has nothing to press, so it shows the lines or nothing.
  if (big) return <section className="card">{list}</section>;
  return (
    <details className="card howto" open={how.open} onToggle={event => event.target.open !== how.open && how.shut(!event.target.open)}>
      <summary>How to play</summary>
      {list}
    </details>
  );
}
