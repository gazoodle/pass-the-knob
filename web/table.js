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
// connection drops, or the knob goes quiet, the page keeps showing what it had, says it has
// lost the knob, and this connects again.

import { role } from './table/role.js';

// What a phone keeps is kept by the browser, which every tab and window of it shares, so two
// tabs are one player. `?player=<anything>` in the address makes a tab a phone of its own,
// with its own seat, selfie and choice of being a big screen: for trying a table of several
// on one computer, or two children sharing a tablet. The tab remembers it, through a reload
// and from one game's page to the next.
const asked = new URLSearchParams(location.search);
if (asked.has('player')) sessionStorage.knobPlayer = asked.get('player');
const mine = name => (sessionStorage.knobPlayer ? `${name}:${sessionStorage.knobPlayer}` : name);
const kept = {
  get: name => localStorage[mine(name)] || '',
  set: (name, value) => (localStorage[mine(name)] = value),
  forget: name => delete localStorage[mine(name)],
};

// The seat's token. One for the whole table, so it is the same phone in every game.
const stored = { get: () => kept.get('knobSeat'), set: token => kept.set('knobSeat', token) };

// Whether this is a big screen: a television, a cast tab or an iPad for the room to watch,
// which takes no seat (engine/table.h). It is chosen on the console's page, or by opening the
// knob's page at /?big-screen, which suits a bookmark. It is kept, as the seat is, so every
// game's page is a big screen too until it is turned off.
if (asked.has('big-screen')) kept.set('knobDisplay', '1');
const display = kept.get('knobDisplay') === '1';

// Who is at the table and each seat's selfie, as the knob last said (engine/table.h). Kept
// here so that anything on a page can draw a person from their seat alone.
let seen = { table: [], faces: [], away: [] };

// Whether the seat's phone has no page open now: it has locked, or its owner has gone home
// (engine/table.h). For a page to say so beside a name, as the marshal's controls do.
export const closed = seat => seen.away.includes(seat);

// A page fetches the selfies it lacks one at a time, and asks again for one that failed. Why:
// the knob has few connections to give, and a table of phones each asking for twelve pictures
// at once, six at a time as a browser does, had most of them refused (measured 2026-12-14),
// which a browser leaves as a broken picture. Until one has come, its initials are shown. One
// that has come is the browser's to keep, since its name changes when the picture does.
const fetched = new Set(); // The selfies this page has, by name.
const wanted = []; // Those it is waiting for, the first being fetched now.
let repaint = () => {}; // Draws the page again, when one has come.
function fetching(tries = 0) {
  const name = wanted[0];
  if (!name) return;
  const image = new Image();
  const onwards = () => {
    wanted.shift();
    fetching();
  };
  image.onload = () => {
    fetched.add(name);
    repaint();
    onwards();
  };
  image.onerror = () => {
    if (tries < 5) return setTimeout(() => fetching(tries + 1), 1000 * (tries + 1));
    console.warn(`The knob didn't give the selfie ${name}, asked six times`);
    onwards();
  };
  image.src = `/face/${name}`;
}

// The address of a selfie once this page has it. Until then it is nothing, and the selfie is
// asked for. A made-up table's selfies (web/kit/worst.js) are whole pictures in themselves and
// need no knob.
export function picture(selfie) {
  if (!selfie || selfie.startsWith('data:')) return selfie || null;
  if (!fetched.has(selfie) && !wanted.includes(selfie) && wanted.push(selfie) === 1) fetching();
  return fetched.has(selfie) ? `/face/${selfie}` : null;
}

// What stands for someone with no selfie: their initials, and a colour of their own.
export function badge(name) {
  let hue = 0;
  for (const letter of name) hue = (hue * 31 + letter.codePointAt(0)) % 360;
  return { hue, letters: name.trim().split(/\s+/).slice(0, 2).map(word => [...word][0] ?? '').join('').toUpperCase() };
}

// The face of whoever is in a seat: their selfie, or else their initials on a colour of their
// own. `name` is for someone who has no seat, such as whoever holds the knob. It is `size`
// times as tall as the text it is put in.
export function face(seat, name = '', size = 1.7) {
  const round = 'display:inline-block;flex:none;border-radius:50%;vertical-align:middle;';
  const selfie = picture(seen.faces[seat]);
  if (selfie) {
    const made = document.createElement('img');
    made.src = selfie;
    made.alt = '';
    made.style.cssText = `${round}width:${size}em;height:${size}em;object-fit:cover`;
    return made;
  }

  const { hue, letters } = badge(seen.table[seat] ?? name);
  const made = document.createElement('span');
  made.textContent = letters;
  made.setAttribute('aria-hidden', 'true');
  // The letters are smaller than the text around them, so the circle is measured in theirs.
  made.style.cssText = `${round}font-size:${size * 0.42}em;width:${1 / 0.42}em;line-height:${1 / 0.42}em;text-align:center;font-weight:700;color:#fff;background:hsl(${hue},45%,38%)`;
  return made;
}

// A person: their face and their name. Every page shows people with this, so a selfie is
// everywhere at once.
export function person(seat, name = seen.table[seat] ?? '', size) {
  const made = document.createElement('span');
  made.style.cssText = 'display:inline-flex;align-items:center;gap:.4em;min-width:0;vertical-align:middle;text-align:left';
  const text = document.createElement('span');
  text.style.cssText = 'min-width:0;overflow-wrap:anywhere';
  text.textContent = name;
  made.append(face(seat, name, size), text);
  return made;
}

// Asks for a picture, which a phone offers to take with its camera or find in its library, and
// makes a selfie of it: the middle of it as a small square JPEG, in base64, which is what the
// knob keeps (engine/faces.h). Resolves to nothing if no picture was chosen, and to '' if the
// one chosen couldn't be used.
export function snap() {
  const side = 256;  // Pixels each way: plenty for a face beside a name, and 10 to 15 KB.
  const most = 20 * 1024 * 4 / 3;  // Letters of base64. The knob takes a little more.
  return new Promise(resolve => {
    const input = Object.assign(document.createElement('input'), { type: 'file', accept: 'image/*', hidden: true });
    document.body.append(input);  // Some phones open nothing for one that is not on the page.
    const done = picture => {
      input.remove();
      resolve(picture);
    };
    input.oncancel = () => done(null);
    input.onchange = async () => {
      const image = new Image();
      image.src = URL.createObjectURL(input.files[0]);
      try {
        await image.decode();
        const canvas = Object.assign(document.createElement('canvas'), { width: side, height: side });
        const pen = canvas.getContext('2d');
        const cut = Math.min(image.naturalWidth, image.naturalHeight);
        pen.imageSmoothingQuality = 'high';
        pen.drawImage(image, (image.naturalWidth - cut) / 2, (image.naturalHeight - cut) / 2, cut, cut, 0, 0, side, side);
        // A busy picture is squeezed harder until it fits.
        const fits = [0.85, 0.7, 0.55, 0.4].map(quality => canvas.toDataURL('image/jpeg', quality).split(',')[1]).find(jpeg => jpeg.length <= most);
        done(fits ?? '');
      } catch {
        done('');
      } finally {
        URL.revokeObjectURL(image.src);
      }
    };
    input.click();
  });
}

// The line at the foot of every player's page, which a big screen doesn't have. It is here so
// that every game's page has the same one without doing anything.
// The maker's name is not a link: on the knob's own Wi-Fi there is no internet for it to lead
// to, and in a playtest on 2026-12-14 it took a player out of the game to a page that never
// loaded. It can be one again when a knob's page can tell it is on a home network.
function credit() {
  const foot = document.createElement('footer');
  foot.style.cssText = 'margin:2rem 1rem 1.2rem;text-align:center;font:13px/1.6 system-ui,sans-serif;color:inherit;opacity:.7';
  foot.innerHTML =
    'Made with \u2764\uFE0F by @gazoodle \u00A9 2026 GPLv3' +
    ' \u00B7 <a href="/about" style="color:inherit">About</a>';
  document.body.append(foot);
}

// The marshal's part of every player's page, above that line: who the marshal is, a way to ask
// to be, and for the marshal the controls that put the table right (engine/table.h). It is
// here so that the marshal has them in every game without the game's page doing anything.
// Its controls carry their own look, because each game's page styles its buttons its own way.
// Returns what shows a new state of the table. `page` is '' between games, which is the only
// time a seat can be taken away. `selfie` gives a seat a picture, or takes its picture away.
//
// It also makes the bar at the top of the page while a game waits for a go-ahead
// (engine/table.h): everyone's "I'm ready", and for the marshal the button that gives it and
// the one that takes the game back a step. It is at the top, and stays there as the page is
// moved, so that it is seen without looking for it and covers none of a game's own buttons.
function marshalling(page, send, selfie) {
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
  let wanted = 'marshal'; // What the button says to the knob: it asks for the role, or is for whoever asks.
  const ask = button('', () => send(wanted));
  const controls = make('details', 'margin-top:.6em');
  const seats = make('div', '');
  const note = make('p', 'margin:.5em 0;opacity:.7', 'A seat can be taken away between games, not during one.');
  const heir = make('select', control + 'flex:1 1 12em');
  const hand = make('div', row);
  hand.append(heir, button('Hand the role on', () => heir.value !== '' && send(`marshal ${heir.value}`)));
  const handing = make('p', 'margin:.5em 0;opacity:.7', 'It is theirs at once. They need their page open.');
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
  let refused = false; // And was not made the marshal, which the page says until the table next changes.

  return table => {
    const { you, marshal, asking, table: names } = table;
    if (gated !== JSON.stringify(table.gate ?? null)) sure = false;
    gated = JSON.stringify(table.gate ?? null);
    gate(table);
    box.hidden = you < 0;
    if (you < 0) return;

    refused = asked && asking !== you && marshal !== you;
    asked = asking === you;
    const said = role(table, refused);
    status.textContent = said.words;
    ask.textContent = said.button?.words ?? '';
    ask.hidden = !said.button;
    wanted = said.button?.say;
    controls.hidden = marshal !== you;
    note.hidden = page === '';
    const pads = table.pads ?? names.map(() => -1), controllers = table.controllers ?? [];
    if (marshal !== you || drawn === JSON.stringify([names, page, seen.faces, fetched.size, pads, controllers, seen.away])) return;

    // A row for each seat: its face and its name, to put right, a selfie for someone with no
    // phone to send their own, or one taken away, and a way to take the seat away, which
    // asks twice. Once a controller has connected, a choice of which plays as the seat
    // (engine/table.h), from those connected and the one it has.
    drawn = JSON.stringify([names, page, seen.faces, fetched.size, pads, controllers, seen.away]);
    seats.replaceChildren(
      ...names.map((name, seat) => {
        const line = make('div', row);
        const input = make('input', control + 'flex:1 1 8em');
        input.value = name;
        input.maxLength = 16;
        input.autocomplete = 'off';
        input.setAttribute('aria-label', `The name of seat ${seat + 1}`);
        line.append(face(seat, name, 2), input, button('Rename', () => input.value.trim() && send(`rename ${seat} ${input.value.trim()}`)));
        line.append(button(seen.faces[seat] ? 'New selfie' : 'Selfie', async pressed => {
          const picture = await snap();
          if (picture === null) return;
          if (!picture || !(await selfie(picture, seat))) pressed.textContent = 'That picture couldn\u2019t be used';
        }));
        if (seen.faces[seat]) line.append(button('Remove selfie', () => selfie('', seat)));
        if (controllers.includes(true) || pads[seat] >= 0) {
          const pad = make('select', control);
          pad.setAttribute('aria-label', `The controller of seat ${seat + 1}`);
          pad.append(Object.assign(document.createElement('option'), { value: -1, textContent: 'No controller' }));
          for (let n = 0; n < 4; n++)
            if (controllers[n] || pads[seat] === n)
              pad.append(Object.assign(document.createElement('option'), { value: n, textContent: `Controller ${n + 1}${controllers[n] ? '' : ' (off)'}` }));
          pad.value = pads[seat];
          pad.onchange = () => send(`pad ${seat} ${pad.value}`);
          line.append(pad);
        }
        // Someone whose page is closed may have gone home, and a game that waits for phones
        // will wait for theirs: the marshal can take their seat away between games.
        if (closed(seat)) line.append(make('span', 'flex:1 1 100%;opacity:.7', `${name}\u2019s page is closed.${page === '' ? ' If they have gone, take their seat away.' : ''}`));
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
      const name = person(row.who, row.name);
      if (row.also >= 0) name.firstChild.after(face(row.also));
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
// A page on the kit (web/kit) says so with `kit`: the kit shows the marshal's part, the
// go-ahead and the maker's line itself, and nothing is made for them here.
export function connect(page, show, kit = false) {
  let socket = null;
  let table = null; // The phone's place at the table. Nothing until the knob has said.
  let game = {}; // What the game last told this seat.
  let countdown = null; // The game's time, if it is running one: `starts`, `left` and `total` in milliseconds.
  let scores = { board: [], final: false, evening: [] }; // The leaderboards (engine/scores.h).
  let joining = null; // Settles the join() under way.
  let seating = null; // Settles the seat() under way, and how many were at the table before it.
  let retry = 500;
  let marshal = null; // Shows the marshal's part of the page. Nothing on a big screen.
  let fresh = false; // The seat was taken just now, by a join, so the selfie this phone keeps goes with it.
  let sending = null; // The selfie on its way to the knob: whether it is this phone's own, the picture, and what settles it.

  // `display` is true on a big screen, whose page shows the room's view and no buttons.
  const publish = () => {
    if (!table) return;
    marshal?.(table);
    show({ ...game, ...table, display, leaderboard: scores, countdown, lost });
    if (banner) banner.hidden = !lost;
  };
  repaint = publish;

  // The knob is running a different page from this one: load it. Once in a few seconds at the
  // most, so a knob that keeps serving the wrong page can't spin the phone.
  const follow = () => {
    const last = Number(sessionStorage.knobFollowed || 0);
    if (Date.now() - last < 3000) return;
    sessionStorage.knobFollowed = Date.now();
    location.replace('/');
  };

  // Whether it was sent.
  const send = text => socket.readyState === WebSocket.OPEN && (socket.send(text), true);

  // Gives a seat a selfie, as snap() makes one, or with no picture takes the seat's away.
  // Resolves to whether the knob kept it.
  const selfie = (picture, seat = table.you) => {
    if (!picture) {
      if (seat === table.you) kept.forget('knobFace');
      return Promise.resolve(send(`selfie ${seat}`));
    }
    return new Promise(resolve => {
      sending?.settle(false);
      sending = { mine: seat === table.you, picture, settle: resolve };
      if (!send(`selfie ${seat} ${picture}`)) {
        sending = null;
        resolve(false);
      }
    });
  };

  // The phone keeps its own selfie, and sends it with a seat it has just taken, so that nobody
  // takes theirs again each evening. If its seat has none at any other time, the marshal took
  // it away, and the phone forgets it too.
  const keep = () => {
    if (table.you < 0) return;
    if (kept.get('knobFace') && !sending && !table.faces?.[table.you]) {
      if (fresh) selfie(kept.get('knobFace'));
      else kept.forget('knobFace');
    }
    fresh = false;
  };

  if (!display && !kit) {
    marshal = marshalling(page, text => send(text), selfie);
    credit();
  }

  // The knob says something every five seconds at least (its heartbeat, os/main/board.cpp).
  // A page that hears nothing for twelve has lost the knob: it says so and connects again. A
  // knob that restarts closes no connection, so without this a page waited on one that was
  // dead (2026-12-15). `lost` in what a page is shown says the knob is not being heard.
  let lost = false;
  let quiet = null; // The wait for the knob's next word.
  let first = ''; // The number in the first beat heard: this run of the knob, and its packs.
  // ponytail: the pages not yet on the kit get this line, with its own style. It goes in step 5.
  const banner = kit ? null : document.body.appendChild(Object.assign(document.createElement('p'), {
    hidden: true, textContent: 'Lost touch with the knob. Trying again\u2026',
    style: 'position:fixed;top:0;left:0;right:0;margin:0;padding:.5em;text-align:center;background:#ff7864;color:#1b1300;z-index:9',
  }));
  const wait = () => {
    clearTimeout(quiet);
    quiet = setTimeout(() => {
      socket.onclose = null;
      socket.close();
      closed();
    }, 12000);
  };
  const closed = () => {
    clearTimeout(quiet);
    lost = true;
    publish();
    joining?.(false);
    joining = null;
    sending?.settle(false);
    sending = null;
    // Out of range, or the knob is restarting. Try again, a little later each time.
    setTimeout(open, retry);
    retry = Math.min(retry * 2, 4000);
  };

  const open = () => {
    socket = new WebSocket(`${location.protocol === 'https:' ? 'wss' : 'ws'}://${location.host}/ws`);
    socket.onopen = () => {
      retry = 500;
      socket.send(display ? 'display' : `hello ${stored.get()}`);
      wait();
    };
    socket.onmessage = event => {
      const message = JSON.parse(event.data);
      wait();
      if (lost) lost = false, publish();
      if (message.beat) {
        // A number other than the first is a knob that has restarted, or has new pages.
        if (first && message.beat !== first) location.reload();
        first = message.beat;
        return;
      }
      if (message.table) {
        if (message.table.page !== page) return follow();
        table = message.table;
        seen = { table: table.table, faces: table.faces ?? [], away: table.away ?? [] };
        if (!display) keep();
        if (seating && table.count > seating.count) {
          seating.settle(true);
          seating = null;
        }
        publish();
      } else if (message.game) {
        game = message.game;
        publish();
      } else if ('countdown' in message) {
        // The game's time, as the knob says it each second (engine/countdown.h).
        countdown = message.countdown;
        publish();
      } else if (message.leaderboard) {
        scores = message.leaderboard;
        publish();
      } else if ('selfie' in message) {
        // The knob's answer to the selfie on its way: kept, or not.
        if (sending?.mine && message.selfie) kept.set('knobFace', sending.picture);
        else if (sending?.mine) kept.forget('knobFace');
        sending?.settle(message.selfie);
        sending = null;
      } else if (message.token) {
        fresh = true;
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
    socket.onclose = closed;
  };
  open();

  return {
    // Says anything to the table, in its own words (engine/table.h).
    tell: send,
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
    // Gives a seat a selfie: the phone's own, or any for the marshal. No picture takes it away.
    selfie,
    // Says how old whoever is in a seat is: the phone's own, or any for the marshal.
    age: (seat, years) => send(`age ${seat} ${years}`),
    // Makes this a big screen, or a phone again, and starts the page afresh as that.
    display: on => {
      kept.set('knobDisplay', on ? '1' : '');
      location.replace('/');
    },
  };
}
