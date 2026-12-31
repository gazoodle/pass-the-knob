// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Heads, Bodies and Legs on a phone and on a big screen (../../main.cpp says what each is
// told). A phone at the table draws the part that is out on the pad (Pad.jsx), and while it
// waits for the others it may doodle for the wall. Every page then sees each creature
// unrolled, the phones vote, and whoever started the best one is shown with their point.
import { useState } from 'react';
import { createRoot } from 'react-dom/client';
import { Context, Countdown, Page, People, Person, Podium, Sure, useTable } from 'kit';
import { mocks } from './mock.js';
import { Pad } from './Pad.jsx';
import { Sketch } from './Sketch.jsx';
import './play.css';

const PARTS = ['head', 'body', 'legs'];
const HOW = [
  'Take the neck all the way down through the shaded strip at the bottom. That strip is all the next person sees.',
  'The strip at the top is the bottom of the head. Draw over it to join on, and take the body all the way down through the shaded strip at the bottom.',
  'The strip at the top is the bottom of the body. Draw over it to join on. This is the last part.',
];
const article = word => (/^[aeiou]/.test(word) ? 'an' : 'a');

// The creatures this page has been shown whole, by their numbers. The vote names them and
// doesn't send them again, which would be a lot for the knob's Wi-Fi to carry to every phone.
const seen = new Map();

// A creature as far as it has been unrolled, with who drew each part beside it.
function Creature({ creature, names = false }) {
  return (
    <div className={names ? 'creature named' : 'creature'}>
      {PARTS.map((part, index) => (
        <div key={part} className={index < creature.parts.length ? 'part' : 'part folded'}>
          {index < creature.parts.length && <Sketch sketch={creature.parts[index]} />}
          {names && index < creature.parts.length && <Person seat={creature.by[index]} note={part} />}
        </div>
      ))}
    </div>
  );
}

function Wall({ wall }) {
  if (!wall?.length) return null;
  return (
    <div className="wall">
      {[...wall].reverse().map((doodle, index) => (
        <figure key={wall.length - index}>
          <Sketch sketch={doodle.sketch} />
          <figcaption><Person seat={doodle.seat} /></figcaption>
        </figure>
      ))}
    </div>
  );
}

// What a phone with nothing to draw may do meanwhile.
function Doodling({ now, act }) {
  const [open, setOpen] = useState(false);
  return (
    <section className="doodling">
      {open ? <Pad room={now.ink} again done="Put it on the wall" onSend={sketch => act.say(`post ${sketch}`)} />
        : <button type="button" className="button second wide" onClick={() => setOpen(true)}>Doodle something for the wall</button>}
      <Wall wall={now.wall} />
      {now.wipe && <Sure sure="Sure? Wipe it" onSure={() => act.say('wipe')} className="button plain">Wipe the wall</Sure>}
    </section>
  );
}

function Play({ now, act }) {
  const { phase, you = -1, display, drawers, part, theme } = now;
  const seated = you >= 0;
  const what = `${PARTS[part]} of ${article(theme)} ${theme}`;
  if (now.creature?.parts.length === PARTS.length) seen.set(now.creature.id, now.creature);
  if (now.best) seen.set(now.best.id, now.best);
  const owing = phase === 'drawing' ? drawers.filter(seat => !now.in.includes(seat)) : [];

  return (
    <div className="bodies">
      {now.round > 0 && <Context round={`Round ${now.round} · ${article(theme)} ${theme}`} />}
      {phase === 'waiting' && <p className="instruction">This takes two or more people, each with a phone to draw on.</p>}
      {phase === 'lobby' && <p className="instruction">Everyone draws part of a creature on their phone. When everyone is ready, the first part is a head.</p>}
      {(phase === 'waiting' || phase === 'lobby') && (seated ? <Doodling now={now} act={act} /> : <Wall wall={now.wall} />)}

      {phase === 'ready' && <p className="headline">Next: the {what}</p>}

      {phase === 'drawing' && now.draw && (
        <>
          <p className="headline">Draw the {what}</p>
          <p className="note">{HOW[part]}</p>
          <Countdown />
          <Pad key={`${now.round}-${part}`} room={now.ink} above={now.above} fold={part < PARTS.length - 1} hurry={now.hurry} onSend={sketch => act.say(`draw ${sketch}`)} />
        </>
      )}
      {phase === 'drawing' && !now.draw && (
        <>
          <p className="headline">{display ? `Everyone is drawing the ${what}` : drawers.includes(you) ? 'That is your part in' : `The table is drawing the ${what}`}</p>
          <Countdown />
          {owing.length > 0 && (
            <>
              <p className="note">Still drawing:</p>
              <People seats={owing} />
            </>
          )}
          {seated ? <Doodling now={now} act={act} /> : <Wall wall={now.wall} />}
        </>
      )}

      {phase === 'reveal' && (
        <>
          <p className="headline">Creature {now.creature.number} of {now.of}</p>
          <Creature creature={now.creature} names />
        </>
      )}

      {phase === 'voting' && (
        <>
          <p className="headline">Which is the best?</p>
          {seated && <p className="note">{now.mine === undefined ? 'Tap the one you like most.' : 'You can change your mind until the votes are counted.'}{now.own !== undefined && ' Not the one you started.'}</p>}
          <div className="gallery">
            {now.creatures.map((each, paper) => {
              const picture = seen.has(each.id) ? <Creature creature={seen.get(each.id)} /> : <div className="creature"><div className="part folded" /></div>;
              const label = <Person seat={each.head} />;
              return seated && paper !== now.own ? (
                <button key={each.id} type="button" className={now.mine === paper ? 'choice chosen' : now.mine === undefined ? 'choice beckon gentle' : 'choice'} aria-pressed={now.mine === paper} onClick={() => act.say(`vote ${paper}`)}>
                  {picture}{label}
                </button>
              ) : (
                <div key={each.id} className={paper === now.own ? 'choice own' : 'choice'}>{picture}{label}</div>
              );
            })}
          </div>
          {now.voted.length > 0 && (
            <>
              <p className="note">Voted:</p>
              <People seats={now.voted} />
            </>
          )}
        </>
      )}

      {phase === 'result' && (
        <>
          <Podium headline={now.winners.length ? 'The best creature was started by' : 'Nobody voted'} film="round" you={you}
            rows={now.winners.map(paper => ({ who: now.creatures[paper].head, name: now.table[now.creatures[paper].head], points: 1 }))} />
          {now.best && <Creature creature={now.best} names />}
          {now.end && <Sure sure="Sure? Show the final scores" onSure={() => act.say('end')} className="button plain">That's enough: final scores</Sure>}
        </>
      )}

      {phase === 'over' && <p className="headline">That's the game</p>}
    </div>
  );
}

function Bodies() {
  const [state, act] = useTable('bodies', mocks);
  // The table is heard from before the game is: until then there is nothing to show.
  const now = state?.phase ? state : null;
  return (
    <Page state={now} act={act} title="Heads, Bodies and Legs" alone={Boolean(now?.draw)}>
      {now && <Play now={now} act={act} />}
    </Page>
  );
}

createRoot(document.getElementById('root')).render(<Bodies />);
