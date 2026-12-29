// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A phone's end of the table (engine/table.h says what is sent each way). Every page the knob
// serves uses this, through the kit (web/kit/useTable.js), which the knob serves it in.
// It holds the connection open, says who the phone is, and hands the page one object: the
// phone's place at the table and what the game last told its seat, together, with the scores
// as `leaderboard`. `marshal` in it is the marshal's seat, which a page compares with `you`.
//
// The knob pushes every change, so nothing here asks for anything on a timer. If the
// connection drops, or the knob goes quiet, the page keeps showing what it had, says it has
// lost the knob, and this connects again.

// What a phone keeps is kept by the browser, which every tab and window of it shares, so two
// tabs are one player. `?player=<anything>` in the address makes a tab a phone of its own,
// with its own seat, selfie and choice of being a big screen: for trying a table of several
// on one computer, or two children sharing a tablet. The tab remembers it, through a reload
// and from one game's page to the next.
// That this has run says the page's scripts all arrived: the check in every page's head
// (vite.page.js) loads the page again if they haven't.
window.knobPage = true;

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

// A page fetches the selfies it lacks one at a time, and asks again for one that failed. Why:
// the knob has few connections to give, and a table of phones each asking for twelve pictures
// at once, six at a time as a browser does, had most of them refused (measured 2026-12-14),
// which a browser leaves as a broken picture. Until one has come, its initials are shown. One
// that has come is the browser's to keep, since its name changes when the picture does.
//
// A selfie may have a larger picture, "big-" and its name (engine/faces.h), which a big screen
// asks for. Nothing says whether a seat has one, so it is asked for once and not again: the
// knob's refusal is the answer, and the selfie is shown in its place.
const fetched = new Set(); // The pictures this page has, by name.
const lacking = new Set(); // The larger ones the knob hasn't.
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
    if (name.startsWith('big-')) return lacking.add(name), onwards();
    if (tries < 5) return setTimeout(() => fetching(tries + 1), 1000 * (tries + 1));
    console.warn(`The knob didn't give the selfie ${name}, asked six times`);
    onwards();
  };
  image.src = `/face/${name}`;
}

// The address of a selfie once this page has it. Until then it is nothing, and the selfie is
// asked for. A made-up table's selfies (web/kit/worst.js) are whole pictures in themselves and
// need no knob. With `large` it is the selfie's larger picture, or nothing if it has none.
export function picture(selfie, large = false) {
  if (!selfie || selfie.startsWith('data:')) return selfie || null;
  const name = large ? `big-${selfie}` : selfie;
  if (!fetched.has(name) && !lacking.has(name) && !wanted.includes(name) && wanted.push(name) === 1) fetching();
  return fetched.has(name) ? `/face/${name}` : null;
}

// What stands for someone with no selfie: their initials, and a colour of their own.
export function badge(name) {
  let hue = 0;
  for (const letter of name) hue = (hue * 31 + letter.codePointAt(0)) % 360;
  return { hue, letters: name.trim().split(/\s+/).slice(0, 2).map(word => [...word][0] ?? '').join('').toUpperCase() };
}

// Asks for a picture, which a phone offers to take with its camera or find in its library, and
// makes a selfie of it: the middle of it as a small square JPEG, in base64, which is what the
// knob keeps (engine/faces.h). After it, and a space, is the same square larger, for a big
// screen's lobby, unless the picture is too busy to fit. The phone makes both because it has
// the power to, and the knob only keeps them. Resolves to nothing if no picture was chosen,
// and to '' if the one chosen couldn't be used.
export function snap() {
  // Pixels each way, and the most letters of base64. The knob takes a little more. The small
  // one is plenty for a face beside a name, and 10 to 15 KB.
  const small = { side: 256, most: 20 * 1024 * 4 / 3 };
  const large = { side: 512, most: 60 * 1024 * 4 / 3 };
  const square = (image, { side, most }) => {
    const canvas = Object.assign(document.createElement('canvas'), { width: side, height: side });
    const pen = canvas.getContext('2d');
    const cut = Math.min(image.naturalWidth, image.naturalHeight);
    pen.imageSmoothingQuality = 'high';
    pen.drawImage(image, (image.naturalWidth - cut) / 2, (image.naturalHeight - cut) / 2, cut, cut, 0, 0, side, side);
    // A busy picture is squeezed harder until it fits.
    return [0.85, 0.7, 0.55, 0.4].map(quality => canvas.toDataURL('image/jpeg', quality).split(',')[1]).find(jpeg => jpeg.length <= most) ?? '';
  };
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
        const selfie = square(image, small);
        done(selfie && `${selfie} ${square(image, large)}`.trim());
      } catch {
        done('');
      } finally {
        URL.revokeObjectURL(image.src);
      }
    };
    input.click();
  });
}

// Who gives the go-ahead a game waits for, as the start of a sentence: "A tap on the knob",
// or the marshal by name if one is there (engine/table.h). For a page's own words, on a big
// screen as well, which has no bar.
export function giver(state) {
  return state.gate && !state.gate.knob ? `${state.table[state.marshal]}, the marshal,` : 'A tap on the knob';
}

// Connects, and calls `show` with the state each time it changes. `page` is the name of the
// page doing the asking: a game's name, or '' for the console's. Returns what the page can do.
// Nothing here makes any part of a page: the kit (web/kit) shows it all.
export function connect(page, show) {
  let socket = null;
  let table = null; // The phone's place at the table. Nothing until the knob has said.
  let game = {}; // What the game last told this seat.
  let countdown = null; // The game's time, if it is running one: `starts`, `left` and `total` in milliseconds, and `ready` if a Get Ready comes before it.
  let go = 0; // When the knob last said "Go", by this page's clock.
  let scores = { board: [], final: false, evening: [] }; // The leaderboards (engine/scores.h).
  let scored = false; // Whether the knob has said its scores since this page loaded.
  let celebrate = 0; // When a game's scores last became final while this page watched, for the kit's fanfare.
  let joining = null; // Settles the join() under way.
  let leaving = null; // Settles the leave() under way.
  let seating = null; // Settles the seat() under way, and how many were at the table before it.
  let retry = 500;
  let fresh = false; // The seat was taken just now, by a join, so the selfie this phone keeps goes with it.
  let shouts = {}; // On a big screen, what each seat is saying or thinking for the room, by seat.
  let paused = false; // Whether the game stands still under the knob's menu (Engine::pause()).

  // A game's page is not left by a swipe from the edge of a phone, or by the browser's Back
  // (docs/style/phone.md; owner, 2026-12-24): going back lands on this page again. A
  // browser honours it only once the page has been touched.
  if (page && window === top) {
    history.pushState(null, '');
    addEventListener('popstate', () => history.pushState(null, ''));
  }
  let practice = null; // The practice round, while a game is asked about one or has one (engine/practice.h).
  let power = null; // The knob's power, once it has said: `words`, `bars` of 4 on its battery, and `usb` (engine/power.h).
  let recording = null; // Settles the records() under way.
  let voiceListener = null;
  let sending = null; // The selfie on its way to the knob: whether it is this phone's own, the picture, and what settles it.

  // `display` is true on a big screen, whose page shows the room's view and no buttons.
  const publish = () => {
    if (!table) return;
    show({ ...game, ...table, display, leaderboard: scores, celebrate, countdown, go, lost, shouts, power, practice, paused });
  };
  repaint = publish;

  // The knob is running a different page from this one: load it. Once in a few seconds at the
  // most, so a knob that keeps serving the wrong page can't spin the phone.
  // One that comes too soon is put off until then, not dropped: a game started and left again
  // within three seconds left every page on the game's page, saying "Looking for the knob",
  // because nothing asked again (on the knob, 2026-12-16).
  let behind = false; // Whether the knob's page was not this one when it last said.
  let following = null;
  const follow = () => {
    const wait = Number(sessionStorage.knobFollowed || 0) + 3000 - Date.now();
    if (wait > 0) {
      following ??= setTimeout(() => {
        following = null;
        if (behind) follow();
      }, wait);
      return;
    }
    sessionStorage.knobFollowed = Date.now();
    if (window === top && (document.fullscreenElement ?? document.webkitFullscreenElement)) frame();
    else location.replace('/');
  };

  // A browser takes the whole screen back from a page that is replaced, so a big screen left
  // it at every change of game (owner, 2026-12-20, on a television and an iPad). A page that
  // has the screen is therefore not replaced: it stops, hides what it showed and puts the
  // knob's page in a frame over itself. Every later change of game replaces the page in the
  // frame, and this one goes on holding the screen. The kit's Full chip works the outer
  // page's screen from in there (web/kit/Page.jsx).
  const frame = () => {
    clearTimeout(quiet);
    socket.onclose = null;
    socket.close();
    // Only the new page should be playing the big screen's film.
    document.querySelector('video.screen-film')?.pause();
    for (const part of document.body.children) part.style.display = 'none';
    const inner = Object.assign(document.createElement('iframe'), { src: '/', title: 'Pass the Knob', allowFullscreen: true });
    inner.style.cssText = 'position:fixed;inset:0;width:100%;height:100%;border:0';
    document.body.append(inner);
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

  // The knob says something every five seconds at least (its heartbeat, os/main/board.cpp).
  // A page that hears nothing for twelve has lost the knob: it says so and connects again. A
  // knob that restarts closes no connection, so without this a page waited on one that was
  // dead (2026-12-15). `lost` in what a page is shown says the knob is not being heard.
  let lost = false;
  let quiet = null; // The wait for the knob's next word.
  let again = null; // The wait before the next try at connecting.
  let first = ''; // The number in the first beat heard: this run of the knob, and its packs.
  let latest = ''; // The number in the last beat heard,
  let since = 0; // and when it was first heard.
  const settled = 4000; // How long a new number must have stood before the page acts on it.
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
    recording?.(null);
    recording = null;
    // Out of range, or the knob is restarting. Try again, a little later each time.
    again = setTimeout(open, retry);
    retry = Math.min(retry * 2, 4000);
  };

  const open = () => {
    socket = new WebSocket(`${location.protocol === 'https:' ? 'wss' : 'ws'}://${location.host}/ws`);
    // The wait starts here and not when the socket opens. A knob that has hung, or is part way
    // through starting, takes the connection and never answers it, and a socket that never
    // opens never closes either: every page sat on "Looking for the knob" after the owner's
    // knob hung on 2026-12-21, with nothing trying again, until the browser was restarted.
    wait();
    socket.onopen = () => {
      retry = 500;
      socket.send(display ? 'display' : `hello ${stored.get()}`);
      // The knob has no clock of its own that keeps the time, and dates what it records by a
      // phone's (clock() in engine/engine.h).
      socket.send(`time ${Date.now()} ${-new Date().getTimezoneOffset()}`);
      wait();
    };
    socket.onmessage = event => {
      const message = JSON.parse(event.data);
      wait();
      if (lost) lost = false, publish();
      if (message.beat) {
        // A number other than the first is a knob that has restarted, or has new pages, and
        // the page loads itself again for it, but only once that number has been heard again
        // after standing for four seconds. An update's packs arrive one after another, each
        // with a new number, and the knob then restarts: a page that loaded itself again at
        // the first of them was left half loaded, a blank page with nothing in it to try
        // again (an iPad big screen, 2026-12-17).
        if (message.beat !== latest) latest = message.beat, since = Date.now();
        else if (latest !== first && Date.now() - since >= settled) location.reload();
        first ||= message.beat;
        return;
      }
      if (message.table) {
        behind = message.table.page !== page;
        if (behind) return follow();
        table = message.table;
        if (!(table.you >= 0)) leaving?.(true), leaving = null;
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
        if (message.go) go ||= performance.now();
        else go = 0;
        publish();
      } else if ('paused' in message) {
        paused = message.paused;
        publish();
      } else if ('practice' in message) {
        practice = message.practice;
        publish();
      } else if (message.power) {
        power = message.power;
        publish();
      } else if ('voice' in message || 'voices' in message) {
        voiceListener?.(message);
      } else if (message.records) {
        recording?.(message.records);
        recording = null;
      } else if (message.leaderboard) {
        // A game has just ended, unless this is the first the page has heard of the scores.
        if (scored && message.leaderboard.final && !scores.final) celebrate = Date.now();
        scored = true;
        scores = message.leaderboard;
        publish();
      } else if (message.said) {
        // A shout, a thought or a nudge, for a big screen's lobby (engine/table.h). The knob
        // says it once, and it is shown for 20 seconds unless the seat says another first.
        const { seat } = message.said;
        shouts = { ...shouts, [seat]: message.said };
        setTimeout(() => {
          if (shouts[seat] !== message.said) return;
          shouts = { ...shouts };
          delete shouts[seat];
          publish();
        }, 20000);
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
        leaving?.(false);
        leaving = null;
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
    // Tries for the knob again now, while it is lost, without waiting for the next try.
    retry: () => {
      if (!lost || socket.readyState === WebSocket.CONNECTING) return;
      clearTimeout(again);
      retry = 500;
      open();
    },
    onVoice: listener => { voiceListener = listener; },
    // Takes a seat, or takes back the seat with this name. Resolves to whether it worked.
    join: name => new Promise(resolve => {
      joining = resolve;
      if (!send(`join ${name}`)) resolve(false);
    }),
    // Gives this phone's seat up. Resolves to whether the game let it go.
    leave: () => new Promise(resolve => {
      leaving = resolve;
      if (!send('leave')) resolve(false);
    }),
    // Nudges a seat. `line` is which of the page's taunts goes with it.
    nudge: (seat, line) => send(`nudge ${seat} ${line}`),
    // Says something to the game.
    say: text => send(`game ${text}`),
    // Names the knob, for what is scored on its dial where that is a way to play beside the
    // phones (`knob::holder` in games/sdk/knob.h). Only the marshal may.
    holder: name => send(`knob ${name}`),
    // Asks for the finished games the knob has kept (engine/records.h), the newest first,
    // after the newest `skip`. Only the marshal may. Resolves to `from`, `games` and whether
    // there are `more`, or to nothing if the knob didn't answer.
    records: skip => new Promise(resolve => {
      recording?.(null);
      recording = resolve;
      if (!send(`records ${skip}`)) recording = null, resolve(null);
    }),
    // Gives a seat to someone with no phone. Only the marshal may. Resolves to
    // whether it worked.
    seat: name => new Promise(resolve => {
      seating = { settle: resolve, count: table?.count ?? 0 };
      if (!send(`seat ${name}`)) resolve(false);
    }),
    // Gives a seat a selfie: the phone's own, or any for the marshal. No picture takes it away.
    selfie,
    // Says something for the room, or thinks it: a bubble on the big screens.
    shout: (words, think = false) => send(`${think ? 'think' : 'shout'} ${words}`),
    // Says how old whoever is in a seat is: the phone's own, or any for the marshal.
    age: (seat, years) => send(`age ${seat} ${years}`),
    // Makes this a big screen, or a phone again, and starts the page afresh as that.
    display: on => {
      kept.set('knobDisplay', on ? '1' : '');
      // The outer page, where this one is in a frame (frame(), above): that gives the screen back.
      top.location.replace('/');
    },
  };
}
