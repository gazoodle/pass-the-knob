// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The marshal's part of every page (engine/table.h). At a page's foot is a card that says who
// the marshal is, with the way to ask to be. The marshal also has a chip at the top right of
// every page, which opens the marshal's page over whatever is showing (owner, 2026-12-21: "a
// proper management page", in place of a fold-out at the foot with every button of every
// seat). The game goes on underneath, and Close goes back to it.
import { Fragment, useContext, useEffect, useRef, useState, useSyncExternalStore } from 'react';
import { role } from '../table/role.js';
import { Sure } from './GoAhead.jsx';
import { People } from './marshal/People.jsx';
import { Records } from './marshal/Records.jsx';
import { Table } from './Person.jsx';
import { Choice } from './Said.jsx';

// Whether the marshal's page is open, which the chip and the card's button both work.
let open = false;
const watchers = new Set();
const watch = watcher => (watchers.add(watcher), () => watchers.delete(watcher));
const show = on => {
  open = on;
  watchers.forEach(watcher => watcher());
};
const useOpen = () => useSyncExternalStore(watch, () => open);

// The knob's battery as its own About page draws it (`draw_power()` in engine/power.h): bars
// in a case, the last one amber, the case red when empty, and a bolt alone on USB power,
// where the cell can't be read (owner, 2026-12-21: "Why isn't it using a battery icon?").
function Battery({ bars, usb }) {
  const outline = !usb && bars <= 0 ? '#ff5c50' : 'currentColor';
  return (
    <svg className="battery" viewBox="0 0 31 15" role="img" aria-hidden="true">
      <rect x="0.5" y="0.5" width="28" height="14" rx="2" fill="none" stroke={outline} />
      <rect x="29" y="4" width="2" height="7" fill={outline} />
      {usb
        ? <path d="M16 2 L10 8 H14 L13 13 L19 6.5 H15 Z" fill="#ffcc34" />
        : [0, 1, 2, 3].slice(0, bars).map((bar) => (
          <rect key={bar} x={3 + bar * 6} y="3" width="5" height="9" fill={bars === 1 ? '#ffae30' : '#4ede94'} />
        ))}
    </svg>
  );
}

// The marshal is usually whose knob it is, and can't see its About page while people play
// (owner, 2026-12-20: "an underlying worry").
function Power() {
  const { power } = useContext(Table);
  if (!power) return null;
  const low = !power.usb && power.bars <= 1;
  return (
    <p className={low ? 'note beckon gentle' : 'note'}>
      <Battery bars={power.bars} usb={power.usb} /> {power.words}{low && '. Plug the knob in soon.'}
    </p>
  );
}

// The card at the foot of every player's page, where Page puts it.
export function Marshal() {
  const told = useContext(Table);
  const { you, marshal, asking, page, act } = told;
  const secret = useRef({ at: 0, taps: 0 });
  const [steam, setSteam] = useState(false);
  function uncover() {
    const now = performance.now();
    const key = secret.current;
    if (now - key.at > 800) key.taps = 0;
    key.at = now;
    if (++key.taps === 3) {
      setSteam(true);
      key.taps = 0;
    }
  }
  useEffect(() => {
    setSteam(false);
    secret.current.taps = 0;
  }, [page, marshal, you]);

  // This phone asked and was not made the marshal, which the page says until the table next changes.
  // `told` is new each time the knob says anything.
  const asked = useRef(false);
  const [refused, setRefused] = useState(false);
  useEffect(() => {
    setRefused(asked.current && asking !== you && marshal !== you);
    asked.current = you >= 0 && asking === you;
  }, [told]);

  if (!(you >= 0)) return null;
  const said = role(told, refused);

  return (
    <section className="card marshal">
      <p className="instruction" style={{ touchAction: 'manipulation' }}
        onClick={marshal === you && page === '' ? uncover : undefined}>{said.words}</p>
      {marshal === you && <Power />}
      {steam && marshal === you && page === '' && (
        <button type="button" className="button second" onClick={() => {
          setSteam(false);
          act.tell('steam');
        }}>Spring a leak</button>
      )}
      {said.button && (
        <button type="button" className="button second" onClick={() => act.tell(said.button.say)}>
          {said.button.words}
        </button>
      )}
      {marshal === you && (
        <button type="button" className="button second" onClick={() => show(true)}>
          Open the marshal&rsquo;s page
        </button>
      )}
    </section>
  );
}

// The game: which is played next, while none is, and the way out of one that is. Only the
// knob's own page is told the games (engine/navigator.h), so one is picked between games.
function Game() {
  const { page, games = [], picked, act } = useContext(Table);
  return (
    <>
      {page === '' && games.length > 0 && (
        <>
          <p className="note">Pick a game and the knob offers only that one. Start it here, or whoever holds the knob starts it with a tap. Or leave it to be chosen on the knob.</p>
          <div className="games">
            {games.map(game => {
              const chosen = game.name === picked?.name;
              return (
                <Fragment key={game.name}>
                  <Choice chosen={chosen} onChoose={() => act.say(chosen ? 'pick' : `pick ${game.name}`)}>
                    {game.title}
                    {game.description && <small>{game.description}</small>}
                  </Choice>
                  {/* Started from here as abandoned from here (owner, 2026-12-22), under the
                      game itself, because the list is longer than a phone. The marshal's page
                      closes, for the game that is coming. */}
                  {chosen && (
                    <button type="button" className="button" onClick={() => {
                      act.say('start');
                      show(false);
                    }}>
                      Start {game.title}
                    </button>
                  )}
                </Fragment>
              );
            })}
          </div>
        </>
      )}
      {/* Stops the game where it is, as a long hold on the knob does (engine/table.h). */}
      {page !== '' && (
        <>
          <p className="note">A game is picked between games. This one can be stopped where it is, and nobody gets a medal for it.</p>
          <div className="row">
            <Sure sure="Sure? Abandon it" onSure={() => act.tell('abandon')}>
              Abandon game
            </Sure>
          </div>
        </>
      )}
      <hr />
      <p className="note">For someone who arrives late: the knob&rsquo;s screen shows its joining codes again.</p>
      <div className="row">
        <button type="button" className="button second" onClick={() => act.tell('codes')}>
          Show the joining codes on the knob
        </button>
      </div>
    </>
  );
}

// The knob itself: its battery, and the name its own scores go under. Where the dial is a
// way to play beside the phones, as it is in Trivia and the horse race, whatever is scored on
// it is the knob's (`knob::holder` in games/sdk/knob.h), under this name on the leaderboards.
function Knob() {
  const { knob = '', act } = useContext(Table);
  const [name, setName] = useState(knob === 'The Knob' ? '' : knob);
  const set = event => {
    event.preventDefault();
    act.holder(name.trim());
    document.activeElement.blur();
  };
  return (
    <>
      <Power />
      <hr />
      <p className="note">In a game that can be played on the dial as well as on phones, such as Trivia or the horse race, the dial&rsquo;s score goes on the leaderboard under this name.</p>
      <form className="row" onSubmit={set}>
        <input className="field" value={name} placeholder="The Knob" maxLength={16} enterKeyHint="done" autoComplete="off" aria-label="The knob's name on the leaderboards" onChange={event => setName(event.target.value)} />
        <button className="button second">Set</button>
      </form>
      <hr />
      <div className="row">
        <a className="button second" href="/about">About this knob</a>
        <a className="button second" href="/help">Help</a>
      </div>
    </>
  );
}

function Voice() {
  const { act, screens, lost } = useContext(Table);
  const [lists, setLists] = useState({});
  useEffect(() => {
    setLists({});
    if (lost) return;
    act.onVoice(({ screen, voices }) => {
      // The browser on the other end supplied this list.
      let list;
      try {
        list = JSON.parse(voices);
      } catch {
        return;
      }
      if (!Array.isArray(list) || typeof list[0] !== 'string' || !Array.isArray(list[1])) return;
      if (!list[1].every(pair => Array.isArray(pair) && typeof pair[0] === 'string' && typeof pair[1] === 'string')) return;
      setLists(previous => ({ ...previous, [screen]: list }));
    });
    act.tell('voice');
    return () => act.onVoice(null);
  }, [act, screens, lost]);
  return (
    <>
      <p className="note">Choose the voice for spoken nudges. If you hear nothing, tap Test voice on the big screen first.</p>
      {Object.entries(lists).map(([screen, [selected, options]], i) => (
        <section key={screen} className="card">
          <label>
            Big screen{screens > 1 ? ` ${i + 1}` : ''}
            <select className="field nudge-voice" value={selected} onChange={event => act.tell(`voice ${screen} set ${event.target.value}`)}>
              <option value="">Auto voice</option>
              {options.map(([uri, name]) => <option key={uri} value={uri}>{name}</option>)}
            </select>
          </label>
          <button className="button second" type="button" onClick={() => act.tell(`voice ${screen} test`)}>Test voice</button>
        </section>
      ))}
      {Object.keys(lists).length < screens && (
        <>
          <p className="note">Waiting for a big screen to report its voices. Some browsers don’t support speech.</p>
          <button className="button second" type="button" onClick={() => act.tell('voice')}>Ask for voices again</button>
        </>
      )}
    </>
  );
}

const TABS = { People, Game, Knob, Records };
const WITH_SCREEN = { ...TABS, Voice };

// The marshal's chip, and their page when it is open. Page puts it on every player's page,
// and it is nothing on anyone else's. Someone who stops being the marshal loses the page.
export function MarshalPage() {
  const { you, marshal, knob, screens } = useContext(Table);
  const on = useOpen();
  const [tab, setTab] = useState('People');
  const mine = you >= 0 && marshal === you;
  useEffect(() => {
    if (!mine) show(false);
  }, [mine]);
  if (!mine) return null;
  if (!on) {
    return (
      <button type="button" className="command-chip marshal-chip" onClick={() => show(true)}>
        Marshal
      </button>
    );
  }

  const tabs = screens ? WITH_SCREEN : TABS;
  const current = tabs[tab] ? tab : 'People';
  const Shown = tabs[current];
  return (
    <div className="marshal-page" role="dialog" aria-label="The marshal's page">
      <div className="beside">
        <h1 className="headline">Marshal</h1>
        <button type="button" className="command-chip tab" onClick={() => show(false)}>
          Close
        </button>
      </div>
      <div className="tabs" role="tablist">
        {Object.keys(tabs).map(name => (
          <button key={name} type="button" role="tab" aria-selected={name === current} className={name === current ? 'command-chip tab on' : 'command-chip tab'} onClick={() => setTab(name)}>
            {name}
          </button>
        ))}
      </div>
      {/* The knob's name box is made again when the knob's answer changes. */}
      <Shown key={current === 'Knob' ? knob : current} />
    </div>
  );
}
