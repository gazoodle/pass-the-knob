// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Colossal Cave on a phone and on a big screen (../main.cpp says what each is told): the
// painting of where the adventurer is, with what lies there, and the game's words. Someone
// at the table can type a command. The painting and the words are the game's own play
// (play.css). The paintings are files in the pack, beside this page.
import { useState } from 'react';
import { createRoot } from 'react-dom/client';
import { Join, Page, useTable } from 'kit';
import './play.css';

const hundredths = value => `${value / 3.6}%`; // A painting is 360 units each way.

// Where a thing lies in the painting, cut off where it would go under the painting's foot.
function placed(layer) {
  const under = Math.max(0, layer.y + layer.height - layer.clip);
  return {
    left: hundredths(layer.x),
    top: hundredths(layer.y),
    width: hundredths(layer.width),
    height: hundredths(layer.height),
    clipPath: under ? `inset(0 0 ${(100 * under) / layer.height}% 0)` : undefined,
  };
}

// The game breaks its lines for a terminal. Only a blank line is a real break.
const paragraphs = text => text.trim().split(/\n\s*\n/).map(part => part.replace(/\s+/g, ' '));

function Command({ act }) {
  const [typed, setTyped] = useState('');
  const send = event => {
    event.preventDefault();
    if (typed.trim()) act.say(typed.trim());
    setTyped('');
  };
  return (
    <form className="row" onSubmit={send}>
      <input className="field" value={typed} maxLength={60} placeholder="Type a command" autoComplete="off" autoCapitalize="none" spellCheck={false} aria-label="A command" onChange={event => setTyped(event.target.value)} />
      <button className="button">Send</button>
    </form>
  );
}

function Cave({ now, act }) {
  const lit = now.scene && !now.dark;
  return (
    <div className="cave">
      <div className="scene" aria-hidden="true">
        {lit && <img src={`scenes/${encodeURIComponent(now.scene)}.webp`} alt="" />}
        {lit && now.layers.map(layer => <img key={layer.id} src={`sprites/${encodeURIComponent(layer.id)}.webp`} alt="" style={placed(layer)} />)}
      </div>
      <section aria-live="polite">
        <h2 className="headline">{now.title}</h2>
        {paragraphs(now.text).map((words, place) => (
          <p className="words" key={place}>
            {words}
          </p>
        ))}
        {/* A phone types what it has a seat for: a command, or else a name to sit down with. */}
        {now.you >= 0 ? <Command act={act} /> : <Join />}
      </section>
    </div>
  );
}

function ColossalCave() {
  const [state, act] = useTable('colossal-cave');
  // The table is heard from before the game is: until then there is nothing to show.
  const now = typeof state?.scene === 'string' ? state : null;
  return (
    <Page state={now} act={act} title="Colossal Cave">
      {now && <Cave now={now} act={act} />}
    </Page>
  );
}

createRoot(document.getElementById('root')).render(<ColossalCave />);
