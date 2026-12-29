// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Who won, said loudly (owner, 2026-12-29, after a table on 2026-12-27 didn't know who had
// won a round or the game). <Podium> is a result on a page: whoever is first, large, and
// the rest under them. <Fanfare> is the end of a game, over the whole page in every game:
// the places are read out from the last to the first, and then it gets out of the way of
// the game's own page. <Page> puts it there, so a game has only to say its scores are final.
//
// A big screen plays a film behind each, where the console's pack has one (docs/
// fanfare-films-brief.md says what they are). Phones never fetch a film: twelve of them
// asking the knob for one at once is more than its Wi-Fi is for.
import { useContext, useEffect, useState } from 'react';
import { Leaderboard } from './Leaderboard.jsx';
import { Face, Table } from './Person.jsx';
import { beep } from './Play.jsx';

// When the winner is shown, which a fanfare's film is cut to, and how long the fanfare stays.
const WINNER_MS = 5000;
const STAYS_MS = 20000;

// A film from the kit's folder, fetched whole and once, because Safari plays nothing from a
// server that can't send part of a file, which the knob's can't. Nothing where there is no
// such film, or what came back is not one (a development server answers with a page).
const films = new Map();
function fetched(name) {
  if (!films.has(name)) {
    const film = fetch(`/kit/${name}.mp4`)
      .then(answer => (answer.ok ? answer.arrayBuffer() : null))
      .then(bytes => (bytes && new TextDecoder().decode(bytes.slice(4, 8)) === 'ftyp' ? URL.createObjectURL(new Blob([bytes], { type: 'video/mp4' })) : null))
      .catch(() => null);
    films.set(name, film);
  }
  return films.get(name);
}

// The film behind a result on a big screen, and nothing anywhere else. It is a backdrop
// only: what it is behind says everything, so a screen with no film has lost nothing.
function Backdrop({ film }) {
  const { display } = useContext(Table);
  const [source, setSource] = useState(null);
  useEffect(() => {
    let wanted = true;
    if (display && film) fetched(film).then(address => wanted && setSource(address));
    return () => void (wanted = false);
  }, [display, film]);
  return source ? <video className="backdrop" src={source} autoPlay muted playsInline aria-hidden="true" /> : null;
}

const worded = points => `${points} ${points === 1 ? 'point' : 'points'}`;

// A result: `rows` are a leaderboard's (a seat as `who`, a name, points), in any order.
// Whoever has the most is large at the top, all of them where they are level, and the rest
// are a leaderboard under them. With nothing scored, nobody is. `film` names the film a big
// screen plays behind it.
export function Podium({ rows, you = -1, headline, film }) {
  const placed = [...rows].sort((one, other) => other.points - one.points);
  const most = placed[0]?.points ?? 0;
  const first = most > 0 ? placed.filter(row => row.points === most) : [];
  const rest = placed.slice(first.length);
  return (
    <section className="podium" style={{ '--rest': rest.length }}>
      <Backdrop film={film} />
      {headline && <h2 className="headline">{headline}</h2>}
      {first.length === 0 && <p className="instruction">Nobody scored.</p>}
      {first.length > 0 && (
        <div className="first" style={{ '--firsts': first.length }}>
          {first.map((row, place) => (
            <figure key={place} className={you >= 0 && (row.who === you || row.also === you) ? 'mine' : undefined}>
              <span className="faces">
                <Face seat={row.who} name={row.name} large />
                {row.also >= 0 && <Face seat={row.also} large />}
              </span>
              <figcaption>{row.name}</figcaption>
            </figure>
          ))}
          <p className="score">
            {first.length > 1 && 'Level on '}
            {worded(most)}
          </p>
        </div>
      )}
      {rest.length > 0 && <Leaderboard rows={rest} you={you} />}
    </section>
  );
}

// The end of a game. It plays once, when the scores become final while this page is
// watching (`celebrate` in web/table.js), and not for a page loaded afterwards. A phone can
// put it away sooner. `playing` is for a page that shows one of its own making.
export function Fanfare({ playing }) {
  const { leaderboard, celebrate, you = -1, display } = useContext(Table);
  const [seen, setSeen] = useState(0);
  const due = playing ?? (Boolean(celebrate) && celebrate !== seen);
  const rows = leaderboard?.board ?? [];
  const show = due && rows.length > 1;

  // A big screen fetches the film as the page loads, so that it is there to start with the
  // fanfare and the winner arrives on its beat.
  useEffect(() => {
    if (display) fetched('fanfare');
  }, [display]);

  useEffect(() => {
    if (!show) return undefined;
    const timers = [setTimeout(() => setSeen(celebrate), STAYS_MS)];
    // Only a big screen makes a noise, as with a countdown: a tick as each place is read
    // out, and three rising notes for the winner.
    if (display) {
      for (let place = 1; place < rows.length; place += 1) timers.push(setTimeout(() => beep(440, 0.08), (WINNER_MS * place) / rows.length));
      [523, 659, 784, 1047].forEach((pitch, note) => timers.push(setTimeout(() => beep(pitch, note === 3 ? 0.9 : 0.18), WINNER_MS + note * 160)));
    }
    return () => timers.forEach(clearTimeout);
  }, [show, celebrate]);

  if (!show) return null;
  return (
    <div className="fanfare" role="dialog" aria-label="The final scores" style={{ '--winner': `${WINNER_MS}ms` }}>
      <Podium rows={rows} you={you} headline="And the winner is…" film="fanfare" />
      {!display && playing === undefined && (
        <button type="button" className="button second" onClick={() => setSeen(celebrate)}>
          Done
        </button>
      )}
    </div>
  );
}
