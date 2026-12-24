// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import { useContext, useEffect, useLayoutEffect, useRef, useState } from 'react';
import { Table } from './Person.jsx';

// How the game that is running is played, before it is: every phone and big screen shows the
// same few lines, and the marshal reads them out (owner, 2026-12-20, after a pub where
// "no one knew what to expect and I was no help either because neither did I"). The lines
// are the game's `how` file, a line each, which its pack serves at /how.txt (tools/pack).
//
// It is open until the first go-ahead this page sees given in the game, which is the game
// starting, or the first time it sees running, and after that it is a line to open again. A table that plays the same game
// again is not shown it twice. Page puts it above the play while it is open and under it
// once it is shut, so that it is not in the way of a round.
export function useHow() {
  const { page, gate, countdown } = useContext(Table);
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
  // A time that is running says the game is under way, whatever this page saw of its start.
  // Why: a big screen opened part way through a game had the lines over the question until
  // the next go-ahead, which in Trivia is a round away.
  const timed = Boolean(countdown);
  useEffect(() => {
    if (open && timed) shut(true);
  }, [open, timed]);

  return { lines: page ? lines : [], open, shut };
}

// The largest type at which the lines fit the space they are given, so that a big screen's
// briefing nearly fills it whether a game has much to say or little (owner, 2026-12-21: "the
// instructions should nearly fill the space"). The space is the page's to decide (shell.css),
// and it changes as people sit down under it, so it is watched.
function useFit(lines) {
  const list = useRef(null);
  useLayoutEffect(() => {
    const fit = () => {
      let size = 4;
      do list.current.style.fontSize = `${(size -= 0.1)}em`;
      while (size > 1 && list.current.scrollHeight > list.current.clientHeight);
    };
    fit();
    const watch = new ResizeObserver(fit);
    watch.observe(list.current);
    return () => watch.disconnect();
  }, [lines]);
  return list;
}

// A big screen's briefing: the game's picture, which its pack serves at /art.jpg (tools/pack),
// beside the lines. Page gives it the screen, under the game's name (shell.css: `briefing`).
function Brief({ lines }) {
  const list = useFit(lines);
  return (
    <section className="brief">
      {/* A pack with no picture has none here. */}
      <img src="/art.jpg" alt="" onError={event => (event.target.hidden = true)} />
      <ol className="how" ref={list}>
        {lines.map(line => (
          <li key={line}>{line}</li>
        ))}
      </ol>
    </section>
  );
}

export function HowTo({ how, big = false }) {
  if (!how.lines.length) return null;
  // A big screen has nothing to press, so it shows the lines or nothing.
  if (big) return <Brief lines={how.lines} />;
  const list = (
    <ol className="how">
      {how.lines.map(line => (
        <li key={line}>{line}</li>
      ))}
    </ol>
  );
  return (
    <details className="card howto" open={how.open} onToggle={event => event.target.open !== how.open && how.shut(!event.target.open)}>
      <summary>How to play</summary>
      {list}
    </details>
  );
}
