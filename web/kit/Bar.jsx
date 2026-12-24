// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import { useContext, useState } from 'react';
import { Sure } from './GoAhead.jsx';
import { Join } from './Join.jsx';
import { Leaderboard } from './Leaderboard.jsx';
import { Shout } from './Lobby.jsx';
import { Marshal } from './Marshal.jsx';
import { Nudges } from './Nudge.jsx';
import { over, useOver } from './over.js';
import { Face, Table } from './Person.jsx';

// The bar at the top of every phone's page, the same in every game (docs/style/phone.md;
// owner, 2026-12-24): your face and name at the left, and Back, Home, Help and More at the
// right. Back shuts whatever is open over the job and Home shuts all of it, so they are
// dim while nothing is open. Help is the yellow "?" in a circle that people know.
//
// The icons are mdi:chevron-left, home, help-circle and dots-horizontal, from Material
// Design Icons (Apache-2.0), as the big screen's Full is.
const ICONS = {
  Back: 'M15.41,16.58L10.83,12L15.41,7.41L14,6L8,12L14,18L15.41,16.58Z',
  Home: 'M10,20V14H14V20H19V12H22L12,3L2,12H5V20H10Z',
  Help: 'M15.07,11.25L14.17,12.17C13.45,12.89 13,13.5 13,15H11V14.5C11,13.39 11.45,12.39 12.17,11.67L13.41,10.41C13.78,10.05 14,9.55 14,9C14,7.89 13.1,7 12,7A2,2 0 0,0 10,9H8A4,4 0 0,1 12,5A4,4 0 0,1 16,9C16,9.88 15.64,10.67 15.07,11.25M13,19H11V17H13M12,2A10,10 0 0,0 2,12A10,10 0 0,0 12,22A10,10 0 0,0 22,12C22,6.47 17.5,2 12,2Z',
  More: 'M16,12A2,2 0 0,1 18,10A2,2 0 0,1 20,12A2,2 0 0,1 18,14A2,2 0 0,1 16,12M10,12A2,2 0 0,1 12,10A2,2 0 0,1 14,12A2,2 0 0,1 12,14A2,2 0 0,1 10,12M4,12A2,2 0 0,1 6,10A2,2 0 0,1 8,12A2,2 0 0,1 6,14A2,2 0 0,1 4,12Z',
};

function Go({ name, on = false, disabled = false, onClick }) {
  return (
    <button type="button" className={on ? `go ${name.toLowerCase()} on` : `go ${name.toLowerCase()}`} aria-pressed={on} disabled={disabled} onClick={onClick}>
      <svg viewBox="0 0 24 24" aria-hidden="true">
        <path d={ICONS[name]} />
      </svg>
      {name}
    </button>
  );
}

// `shown` is which page is over the job, if one is. `beside` is a tablet or a phone on its
// side, where More is open at the right all the time and so has nothing to open.
export function Bar({ title, shown, beside }) {
  const { you, name } = useContext(Table);
  const nothing = !shown;
  return (
    <div className="bar">
      <span className="who">
        {you >= 0 && <Face seat={you} />}
        <span className="name">{you >= 0 ? name : title || 'Pass the Knob'}</span>
      </span>
      <nav aria-label="Getting about">
        <Go name="Back" disabled={nothing} onClick={over.back} />
        <Go name="Home" disabled={nothing} onClick={over.home} />
        <Go name="Help" on={shown === 'help'} onClick={() => over.toggle('help')} />
        <Go name="More" on={shown === 'more' || beside} disabled={beside} onClick={() => over.toggle('more')} />
      </nav>
    </div>
  );
}

// The maker's line, at the foot of More and of Help and not under the job (owner,
// 2026-12-24). The maker's name is not a link: on the knob's own Wi-Fi there is no internet
// for it to lead to, and in a playtest on 2026-12-14 it took a player out of the game to a
// page that never loaded.
//
// A game's page has no link that leaves it (owner, 2026-12-24), so the two here are links on
// the knob's own page alone.
function Credit() {
  const own = useContext(Table).page === '';
  return (
    <footer className="credit">
      Made with &#x2764;&#xFE0F; by @gazoodle &copy; 2026{own && <> &middot; <a href="/about">About</a></>}
      <br />
      {own ? <a href="/about#licence">PolyForm Noncommercial 1.0.0</a> : 'PolyForm Noncommercial 1.0.0'}
    </footer>
  );
}

// Leaving the table: the phone's own seat goes, with its points, as when the marshal takes
// one away. A game that holds its seats keeps it until it is over, and the page says so.
function Leave() {
  const { act } = useContext(Table);
  const [kept, setKept] = useState(false);
  return (
    <section className="card leave">
      <Sure className="button plain" sure="Sure? Leave the table" onSure={async () => ((await act.leave()) ? over.home() : setKept(true))}>
        Leave the table
      </Sure>
      {kept && <p className="note">This game keeps your seat until it is over. You can leave then.</p>}
    </section>
  );
}

// Everything that is not the job (docs/style/phone.md, "Behind More"): the marshal's part,
// what the page adds of its own, your name and selfie, a nudge, a shout, the scores, and
// leaving the table.
export function More({ marshal, side }) {
  const { you, leaderboard } = useContext(Table);
  return (
    <>
      {marshal && <Marshal />}
      {side}
      {you >= 0 && <Join />}
      <Nudges />
      <Shout />
      {leaderboard?.board?.length > 0 && (
        <section className="card">
          <h2 className="headline">Scores</h2>
          <Leaderboard rows={leaderboard.board} you={you} />
        </section>
      )}
      {leaderboard?.evening?.length > 0 && (
        <section className="card">
          <h2 className="headline">Today</h2>
          <Leaderboard rows={leaderboard.evening} you={you} />
        </section>
      )}
      {you >= 0 && <Leave />}
      <Credit />
    </>
  );
}

// Help: how the game that is running is played (HowTo.jsx), and how to get back to your
// seat, which is the same as joining. Only the knob's own page has a link out to the rest,
// because a page in play has no link that leaves it.
export function Help({ how }) {
  const { page } = useContext(Table);
  return (
    <>
      {how.lines.length > 0 && (
        <section className="card">
          <h2 className="headline">How to play</h2>
          <ol className="how">
            {how.lines.map(line => (
              <li key={line}>{line}</li>
            ))}
          </ol>
        </section>
      )}
      <section className="card">
        <h2 className="headline">Lost your place?</h2>
        <p className="instruction">Press and hold the knob&rsquo;s screen and choose Joining codes. Scan them with this phone&rsquo;s camera and you are back in your own seat.</p>
      </section>
      {page === '' && (
        <a className="button second wide" href="/help">
          All of the knob&rsquo;s help
        </a>
      )}
      <Credit />
    </>
  );
}
