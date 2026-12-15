// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
import { useEffect } from 'react';
import { GoAhead } from './GoAhead.jsx';
import { Marshal } from './Marshal.jsx';
import { Nudged, taunts as plain, useSound } from './Nudge.jsx';
import { Table } from './Person.jsx';

// Every page's shell. `state` and `act` are what useTable() gave the page, and everything
// inside can then draw people and reach the knob (Table, whose `act` is what the page can do). A player's page has the go-ahead's
// bar at its top, and at its foot the marshal's part and the maker's line. A big screen has
// none of them and takes the kit's big-screen sizes. `title` is the game's, and may be left
// out where a big screen needs the room. A page that puts
// the marshal's part somewhere of its own says `marshal={false}` and uses <Marshal />.
// A player's page also shows a nudge when one comes. `taunts` are the game's own lines for
// one, each a function of the victim's name, which go after the kit's.
export function Page({ state, act, title, marshal = true, taunts = [], children }) {
  const big = Boolean(state?.display);
  const lines = [...plain, ...taunts];
  useSound();
  useEffect(() => {
    document.documentElement.classList.toggle('big', big);
  }, [big]);

  return (
    <Table.Provider value={state ? { ...state, act, taunts: lines } : { table: [], faces: [], act, taunts: lines }}>
      {state?.lost && <p className="lost" role="status">Lost touch with the knob. Trying again&hellip;</p>}
      {!big && <GoAhead />}
      <main className="page">
        {title && <h1 className="headline">{title}</h1>}
        {state ? children : <p className="note">Looking for the knob&hellip;</p>}
        {state && !big && marshal && <Marshal />}
      </main>
      {/* The maker's name is not a link: on the knob's own Wi-Fi there is no internet for it
          to lead to, and in a playtest on 2026-12-14 it took a player out of the game to a
          page that never loaded. */}
      {state && !big && <Nudged />}
      {!big && (
        <footer className="credit">
          Made with &#x2764;&#xFE0F; by @gazoodle &copy; 2026 GPLv3 &middot; <a href="/about">About</a>
        </footer>
      )}
    </Table.Provider>
  );
}
