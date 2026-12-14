// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A phone's end of the table (engine/table.h says what is sent each way). Every page the knob
// serves uses this: the console's own page beside it, and each game's page, which builds it in.
// It holds the connection open, says who the phone is, and hands the page one object: the
// phone's place at the table and what the game last told its seat, together, with the scores
// as `leaderboard`.
//
// The knob pushes every change, so nothing here asks for anything on a timer. If the
// connection drops, the page keeps showing what it had and this connects again.

// The seat's token. One for the whole table, so it is the same phone in every game.
const stored = { get: () => localStorage.knobSeat || '', set: token => (localStorage.knobSeat = token) };

// Whether this is a big screen: a television, a cast tab or an iPad for the room to watch,
// which takes no seat (engine/table.h). It is chosen on the console's page, or by opening the
// knob's page at /?big-screen, which suits a bookmark. It is kept, as the seat is, so every
// game's page is a big screen too until it is turned off.
if (new URLSearchParams(location.search).has('big-screen')) localStorage.knobDisplay = '1';
const display = localStorage.knobDisplay === '1';

// The line at the foot of every player's page, which a big screen doesn't have. It is here so
// that every game's page has the same one without doing anything.
// ponytail: the link goes to the maker's GitHub home until the console's repository is public.
function credit() {
  const foot = document.createElement('footer');
  foot.style.cssText = 'margin:2rem 1rem 1.2rem;text-align:center;font:13px/1.6 system-ui,sans-serif;color:inherit;opacity:.7';
  foot.innerHTML =
    'Made with \u2764\uFE0F by <a href="https://github.com/gazoodle" style="color:inherit">@gazoodle</a> \u00A9 2026 GPLv3' +
    ' \u00B7 <a href="/about" style="color:inherit">About</a>';
  document.body.append(foot);
}

// The standard leaderboard, for a page that wants the scores without a look of its own
// (engine/scores.h). Fills a list with a row for each of `rows`, which is the game's board
// (state.leaderboard.board: a name and its points) or the evening's (state.leaderboard.evening:
// a name and its medals). `you` is the phone's seat, whose row is in bold.
export function leaderboard(list, rows, you = -1) {
  const medals = row =>
    [['\u{1F947}', row.gold], ['\u{1F948}', row.silver], ['\u{1F949}', row.bronze]]
      .filter(([, count]) => count)
      .map(([medal, count]) => medal + (count > 1 ? `\u00D7${count}` : ''))
      .join(' ');
  list.style.cssText = 'margin:0;padding:0;list-style:none;display:block';
  list.replaceChildren(
    ...rows.map(row => {
      const item = document.createElement('li');
      // A seat is 0 or more. Whoever holds the knob is -1, which is also a phone with no seat.
      // A pair's row is both of theirs (`also` is the other seat).
      const mine = you >= 0 && (row.who === you || row.also === you);
      item.style.cssText = `display:flex;justify-content:space-between;gap:1em;padding:.3em 0;border:0;font-weight:${mine ? 700 : 400}`;
      const name = document.createElement('span');
      name.textContent = row.name;
      const score = document.createElement('span');
      score.style.whiteSpace = 'nowrap';
      score.textContent = 'points' in row ? row.points : medals(row);
      item.append(name, score);
      return item;
    }),
  );
}

// Connects, and calls `show` with the state each time it changes. `page` is the name of the
// page doing the asking: a game's name, or '' for the console's. Returns what the page can do.
export function connect(page, show) {
  let socket = null;
  let table = null; // The phone's place at the table. Nothing until the knob has said.
  let game = {}; // What the game last told this seat.
  let scores = { board: [], final: false, evening: [] }; // The leaderboards (engine/scores.h).
  let joining = null; // Settles the join() under way.
  let seating = null; // Settles the seat() under way, and how many were at the table before it.
  let retry = 500;

  // `display` is true on a big screen, whose page shows the room's view and no buttons.
  const publish = () => table && show({ ...game, ...table, display, leaderboard: scores });

  // The knob is running a different page from this one: load it. Once in a few seconds at the
  // most, so a knob that keeps serving the wrong page can't spin the phone.
  const follow = () => {
    const last = Number(sessionStorage.knobFollowed || 0);
    if (Date.now() - last < 3000) return;
    sessionStorage.knobFollowed = Date.now();
    location.replace('/');
  };

  if (!display) credit();

  const open = () => {
    socket = new WebSocket(`${location.protocol === 'https:' ? 'wss' : 'ws'}://${location.host}/ws`);
    socket.onopen = () => {
      retry = 500;
      socket.send(display ? 'display' : `hello ${stored.get()}`);
    };
    socket.onmessage = event => {
      const message = JSON.parse(event.data);
      if (message.table) {
        if (message.table.page !== page) return follow();
        table = message.table;
        if (seating && table.count > seating.count) {
          seating.settle(true);
          seating = null;
        }
        publish();
      } else if (message.game) {
        game = message.game;
        publish();
      } else if (message.leaderboard) {
        scores = message.leaderboard;
        publish();
      } else if (message.token) {
        stored.set(message.token);
        joining?.(true);
        joining = null;
      } else if (message.refused) {
        joining?.(false);
        joining = null;
        seating?.settle(false);
        seating = null;
      }
    };
    socket.onclose = () => {
      joining?.(false);
      joining = null;
      // Out of range, or the knob is restarting. Try again, a little later each time.
      setTimeout(open, retry);
      retry = Math.min(retry * 2, 4000);
    };
  };
  open();

  const send = text => socket.readyState === WebSocket.OPEN && socket.send(text);
  return {
    // Takes a seat, or takes back the seat with this name. Resolves to whether it worked.
    join: name => new Promise(resolve => {
      joining = resolve;
      if (!send(`join ${name}`)) resolve(false);
    }),
    // Nudges a seat. `line` is which of the page's taunts goes with it.
    nudge: (seat, line) => send(`nudge ${seat} ${line}`),
    // Says something to the game.
    say: text => send(`game ${text}`),
    // Says who is holding the knob, who plays with no phone. Only the first at the table may.
    holder: name => send(`knob ${name}`),
    // Gives a seat to someone with no phone. Only the first at the table may. Resolves to
    // whether it worked.
    seat: name => new Promise(resolve => {
      seating = { settle: resolve, count: table?.count ?? 0 };
      if (!send(`seat ${name}`)) resolve(false);
    }),
    // Says how old whoever is in a seat is: the phone's own, or any for the first at the table.
    age: (seat, years) => send(`age ${seat} ${years}`),
    // Makes this a big screen, or a phone again, and starts the page afresh as that.
    display: on => {
      localStorage.knobDisplay = on ? '1' : '';
      location.replace('/');
    },
  };
}
