// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A phone's end of the table (engine/table.h says what is sent each way). Every page the knob
// serves uses this: the console's own page beside it, and each game's page, which builds it in.
// It holds the connection open, says who the phone is, and hands the page one object: the
// phone's place at the table and what the game last told its seat, together, with the scores
// as `leaderboard`. `marshal` in it is the marshal's seat, which a page compares with `you`.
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

// The marshal's part of every player's page, above that line: who the marshal is, a way to ask
// to be, and for the marshal the controls that put the table right (engine/table.h). It is
// here so that the marshal has them in every game without the game's page doing anything.
// Its controls carry their own look, because each game's page styles its buttons its own way.
// Returns what shows a new state of the table. `page` is '' between games, which is the only
// time a seat can be taken away.
//
// It also makes the bar at the top of the page while a game waits for a go-ahead
// (engine/table.h): everyone's "I'm ready", and for the marshal the button that gives it and
// the one that takes the game back a step. It is at the top, and stays there as the page is
// moved, so that it is seen without looking for it and covers none of a game's own buttons.
function marshalling(page, send) {
  const make = (tag, style, text = '') => {
    const made = document.createElement(tag);
    made.style.cssText = style;
    made.textContent = text;
    return made;
  };
  const control = 'font:inherit;color:inherit;background:transparent;border:1px solid currentColor;border-radius:.5em;padding:.35em .7em;margin:0;width:auto;min-width:0;box-shadow:none;';
  const button = (text, press) => {
    const made = make('button', control + 'cursor:pointer;white-space:nowrap', text);
    made.type = 'button';
    made.onclick = () => press(made);
    return made;
  };
  const row = 'display:flex;flex-wrap:wrap;gap:.4em;align-items:center;margin:.5em 0';

  const box = make('section', 'margin:2rem 1rem 0;font:15px/1.5 system-ui,sans-serif;color:inherit;text-align:left');
  const status = make('p', 'margin:0 0 .5em;overflow-wrap:anywhere');
  const ask = button('', () => send('marshal'));
  const controls = make('details', 'margin-top:.6em');
  const seats = make('div', '');
  const note = make('p', 'margin:.5em 0;opacity:.7', 'A seat can be taken away between games, not during one.');
  const heir = make('select', control + 'flex:1 1 12em');
  const hand = make('div', row);
  hand.append(heir, button('Hand the role on', () => heir.value !== '' && send(`marshal ${heir.value}`)));
  const handing = make('p', 'margin:.5em 0;opacity:.7', 'Whoever holds the knob taps it to agree. They need their page open.');
  controls.append(
    make('summary', 'cursor:pointer;font-weight:700', 'Marshal\u2019s controls'),
    seats,
    note,
    make('div', row),
    hand,
    handing,
  );
  controls.children[3].append(button('Show the joining codes on the knob', () => send('codes')));
  box.append(status, ask, controls);
  box.id = 'marshal';  // A page may move it to where it wants it.
  box.hidden = true;
  document.body.append(box);

  const bar = make('div', 'position:sticky;top:0;z-index:50;display:flex;flex-wrap:wrap;gap:.5em;align-items:center;justify-content:center;' +
    'padding:.6em .8em;font:15px/1.4 system-ui,sans-serif;color:#fff;background:rgba(12,14,24,.94);border-bottom:1px solid rgba(255,255,255,.25);text-align:center');
  bar.style.display = 'none';
  document.body.prepend(bar);
  const solid = 'background:#ffc440;color:#1a1300;border-color:#ffc440;font-weight:700;';
  let gated = ''; // The go-ahead the bar was made for.
  let sure = false; // "Back a step" has been pressed once, and asks to be pressed again.

  // The bar for this go-ahead, or nothing if this phone has no part in it.
  const gate = ({ you, marshal, table: names, gate: now }) => {
    const mine = marshal === you;
    const late = now?.waiting ?? [];
    const who = late.map(seat => names[seat]).join(', ');
    const parts = [];
    const words = text => parts.push(make('span', 'flex:1 1 100%;overflow-wrap:anywhere', text));
    if (now?.what && mine) {
      if (now.warned) words(`Not ready: ${who}. Press again to go anyway.`);
      else if (who) words(`Not ready yet: ${who}.`);
      const go = button(now.what, () => send('go'));
      go.style.cssText += solid;
      parts.push(go);
    } else if (now?.what) {
      const from = giver({ gate: now, table: names, marshal });
      const wanted = now.what[0].toLowerCase() + now.what.slice(1);
      if (!now.everyone) {
        words(`${from} says when to ${wanted}.`);
      } else {
        const ready = !late.includes(you);
        words(ready ? `You are ready. ${from} says when to ${wanted}.` : now.warned ? `Everyone is waiting for you to be ready to ${wanted}.` : `Say when you are ready to ${wanted}.`);
        const press = button(ready ? 'Not ready after all' : 'I\u2019m ready', () => send(`ready ${ready ? 0 : 1}`));
        if (!ready) press.style.cssText += solid;
        parts.push(press);
      }
    }
    if (now?.back && mine)
      parts.push(button(sure ? 'Sure? Take it back' : 'Back a step', () => {
        if (sure) send('back');
        sure = !sure;
        gate({ you, marshal, table: names, gate: now });
      }));
    bar.replaceChildren(...parts);
    bar.style.display = you < 0 || parts.length === 0 ? 'none' : 'flex';  // `hidden` would lose to the bar's own display.
  };

  let drawn = ''; // The names the rows were made for, so typing in one is not lost to a redraw.
  let asked = false; // This phone was waiting for the knob's answer.
  let refused = false; // And the knob said no, which the page says until the table next changes.

  return table => {
    const { you, marshal, asking, table: names } = table;
    if (gated !== JSON.stringify(table.gate ?? null)) sure = false;
    gated = JSON.stringify(table.gate ?? null);
    gate(table);
    box.hidden = you < 0;
    if (you < 0) return;

    refused = asked && asking !== you && marshal !== you;
    asked = asking === you;
    status.textContent =
      asking === you ? 'You have asked to be the marshal. Whoever holds the knob taps it to agree.'
      : asking >= 0 ? `${names[asking]} has asked to be the marshal. A tap on the knob agrees, and a twist refuses.`
      : marshal === you ? 'You are the marshal: you keep the table in order.'
      : refused ? 'The knob refused. You can ask again in a little while.'
      : marshal >= 0 ? `${names[marshal]} is the marshal, who keeps the table in order.`
      : 'Nobody is the marshal yet. The marshal keeps the table in order: seats people with no phone, puts names right and picks the game.';
    ask.textContent = marshal >= 0 ? 'Ask to be the marshal instead' : 'Be the marshal';
    ask.hidden = marshal === you || asking >= 0 || refused;
    controls.hidden = marshal !== you;
    note.hidden = page === '';
    if (marshal !== you || drawn === JSON.stringify([names, page])) return;

    // A row for each seat: its name, to put right, and a way to take the seat away, which
    // asks twice.
    drawn = JSON.stringify([names, page]);
    seats.replaceChildren(
      ...names.map((name, seat) => {
        const line = make('div', row);
        const input = make('input', control + 'flex:1 1 8em');
        input.value = name;
        input.maxLength = 32;
        input.autocomplete = 'off';
        input.setAttribute('aria-label', `The name of seat ${seat + 1}`);
        line.append(input, button('Rename', () => input.value.trim() && send(`rename ${seat} ${input.value.trim()}`)));
        if (page === '')
          line.append(button('Take seat away', pressed => {
            if (pressed.dataset.sure) return send(`unseat ${seat}`);
            pressed.dataset.sure = '1';
            pressed.textContent = 'Sure? Take it away';
          }));
        return line;
      }),
    );
    heir.replaceChildren(
      Object.assign(document.createElement('option'), { value: '', textContent: 'Hand the role to\u2026' }),
      ...names.flatMap((name, seat) => (seat === you ? [] : [Object.assign(document.createElement('option'), { value: seat, textContent: name })])),
    );
  };
}

// Who gives the go-ahead a game waits for, as the start of a sentence: "A tap on the knob",
// or the marshal by name if one is there (engine/table.h). For a page's own words, on a big
// screen as well, which has no bar.
export function giver(state) {
  return state.gate && !state.gate.knob ? `${state.table[state.marshal]}, the marshal,` : 'A tap on the knob';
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
  let marshal = null; // Shows the marshal's part of the page. Nothing on a big screen.

  // `display` is true on a big screen, whose page shows the room's view and no buttons.
  const publish = () => {
    if (!table) return;
    marshal?.(table);
    show({ ...game, ...table, display, leaderboard: scores });
  };

  // The knob is running a different page from this one: load it. Once in a few seconds at the
  // most, so a knob that keeps serving the wrong page can't spin the phone.
  const follow = () => {
    const last = Number(sessionStorage.knobFollowed || 0);
    if (Date.now() - last < 3000) return;
    sessionStorage.knobFollowed = Date.now();
    location.replace('/');
  };

  const send = text => socket.readyState === WebSocket.OPEN && socket.send(text);
  if (!display) {
    marshal = marshalling(page, text => send(text));
    credit();
  }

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
    // Says who is holding the knob, who plays with no phone. Only the marshal may.
    holder: name => send(`knob ${name}`),
    // Gives a seat to someone with no phone. Only the marshal may. Resolves to
    // whether it worked.
    seat: name => new Promise(resolve => {
      seating = { settle: resolve, count: table?.count ?? 0 };
      if (!send(`seat ${name}`)) resolve(false);
    }),
    // Says how old whoever is in a seat is: the phone's own, or any for the marshal.
    age: (seat, years) => send(`age ${seat} ${years}`),
    // Makes this a big screen, or a phone again, and starts the page afresh as that.
    display: on => {
      localStorage.knobDisplay = on ? '1' : '';
      location.replace('/');
    },
  };
}
