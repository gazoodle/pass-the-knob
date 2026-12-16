// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The web server of tools/sim: it stands in for Knob OS's (os/main/phones.cpp), serving the
// phones' pages out of the packs and carrying their WebSockets to the engine, which runs as
// the program beside it (tools/sim.cpp). It also serves /dial, the knob's screen as a page:
// click the screen to tap, and use the buttons or the arrow keys to turn.
//
// Run by tools/sim: node tools/sim.mjs <the sim program> <the folder of packs>
//
// A driver, such as tools/playtest, works the knob through /dial/ws as the page does, with the
// same words as tools/sim.cpp takes, and hears every line the engine says but what it sends
// to phones. Besides those it may say:
//   power cut | power cut saving   The plug comes out (tools/sim.cpp says what `saving` adds).
//                                  The phones lose the knob, as they lose its Wi-Fi.
//   power on                       It goes back in. The knob starts again, with what was saved.
// The environment chooses:
//   SEED=<n>        The engine's random numbers, so a run can be played again. One more for
//                   each power cut, as a real knob's would differ. Otherwise new each time.
//   CLOCK=driver    The engine's time moves only when the driver says `time <ms>`, so a driver
//                   that takes a while to decide doesn't run out of time. Wakes are told to it.
//   CARD=<folder>   Where what the engine writes is kept. Otherwise a new folder each run.
//   WIFI=<name>     The knob is its own Wi-Fi, as one out of the box is, and shows its Wi-Fi
//                   code. A driver says `wifi <n>` when n phones have joined it.
//   HIDDEN=no       Leaves hidden games out, as a knob does.
import { spawn } from 'node:child_process';
import { createHash } from 'node:crypto';
import { existsSync, mkdtempSync, readFileSync, readdirSync, watch } from 'node:fs';
import { createServer } from 'node:http';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { createInterface } from 'node:readline';

const [program, packs] = process.argv.slice(2);
const port = Number(process.env.PORT || 8080);
const picture = join(tmpdir(), `pass-the-knob-dial-${port}.bmp`);
const seed = process.env.SEED;
const driven = process.env.CLOCK === 'driver';
const folder = process.env.CARD || mkdtempSync(join(tmpdir(), 'pass-the-knob-card-'));

// Where a pack is on the card: the console's at the top, the rest in games/.
const onCard = file => (file === 'console.pack' ? file : `games/${file}`);
const card = Object.fromEntries(readdirSync(packs).filter(file => file.endsWith('.pack')).map(file => [onCard(file), join(packs, file)]));

// The files in a pack: a tar archive, as engine/pack.h reads it.
function filesIn(pack) {
  const tar = readFileSync(pack);
  const files = {};
  for (let at = 0; at + 512 <= tar.length && tar[at] !== 0; ) {
    const text = (from, length) => tar.toString('latin1', at + from, at + from + length).replace(/\0.*$/s, '');
    const size = parseInt(text(124, 12), 8) || 0;
    const folder = text(345, 155);
    const type = text(156, 1);
    if (type === '0' || type === '') files[((folder ? `${folder}/` : '') + text(0, 100)).replace(/^\.\//, '')] = tar.subarray(at + 512, at + 512 + size);
    at += 512 + Math.ceil(size / 512) * 512;
  }
  return files;
}

const types = { html: 'text/html', js: 'text/javascript', css: 'text/css', json: 'application/json', png: 'image/png', jpg: 'image/jpeg', webp: 'image/webp', svg: 'image/svg+xml', bmp: 'image/bmp' };

// A WebSocket, as much of one as a phone's page and the dial's need: text frames each way.
function accept(request, socket, heard, closed) {
  const key = createHash('sha1').update(`${request.headers['sec-websocket-key']}258EAFA5-E914-47DA-95CA-C5AB0DC85B11`).digest('base64');
  socket.write(`HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ${key}\r\n\r\n`);
  let waiting = Buffer.alloc(0);
  socket.on('data', chunk => {
    waiting = Buffer.concat([waiting, chunk]);
    while (waiting.length >= 2) {
      let length = waiting[1] & 127;
      let header = 2;
      if (length === 126) [length, header] = [waiting.readUInt16BE(2), 4];
      else if (length === 127) [length, header] = [Number(waiting.readBigUInt64BE(2)), 10];
      if (waiting.length < header + 4 + length) return;
      const mask = waiting.subarray(header, header + 4);
      const payload = Buffer.from(waiting.subarray(header + 4, header + 4 + length).map((byte, index) => byte ^ mask[index % 4]));
      const kind = waiting[0] & 15;
      waiting = waiting.subarray(header + 4 + length);
      if (kind === 1) heard(payload.toString());
      if (kind === 8) socket.end();
    }
  });
  socket.on('close', closed);
  socket.on('error', () => socket.destroy());
  return text => {
    const payload = Buffer.from(text);
    const header = payload.length < 126 ? Buffer.from([129, payload.length]) : Buffer.from([129, 126, payload.length >> 8, payload.length & 255]);
    if (payload.length > 65535) throw new Error('A message too long for this server');
    socket.write(Buffer.concat([header, payload]));
  };
}

let engine = null; // The program, while the knob has power.
let boots = 0; // How many times it has started. A phone belongs to one of them.
let started = 0; // When it last started: a knob's clock starts again at power-up.
let serving = {}; // The files in the pack the pages come from now.
let steps = '[]'; // The knob's first instructions, for /help.
const phones = new Map(); // Each phone's way of being sent to, by its number.
const opening = []; // Phones that have connected and not yet been given their number.
const dials = new Set();
let wake = null;

// Each thing that happens is told with the time it happened, unless the driver keeps the time.
const tell = line => engine?.stdin.write(driven ? `${line}\n` : `time ${Date.now() - started}\n${line}\n`);

const told = {
  seed: n => console.log(`The engine's seed is ${n}`),
  steps: json => (steps = json),
  opened: number => opening.shift()(Number(number)),
  send: rest => {
    const space = rest.indexOf(' ');
    phones.get(Number(rest.slice(0, space)))?.send(rest.slice(space + 1));
  },
  drop: number => phones.get(Number(number))?.socket.end(),
  frame: () => {
    // The first frame says the engine is up, with its screen drawn and its pages chosen.
    if (!server.listening) server.listen(port, () => console.log(`The knob is at http://localhost:${port}/dial and a phone's page at http://localhost:${port}/`));
  },
  serve: pack => {
    serving = card[pack] ? filesIn(card[pack]) : {};
    console.log(`Pages come from ${pack}`);
  },
  wake: at => {
    clearTimeout(wake);
    // The wake is told as happening no earlier than it was asked for. A timer here may fire a
    // millisecond early, and the engine, told a time before its wake, did nothing and asked
    // for no other: a game stood still until a phone next spoke (two games in four, 2026-12-15).
    if (!driven && at !== 'never') wake = setTimeout(() => engine?.stdin.write(`time ${Math.max(Date.now() - started, Number(at))}\n\n`), Math.max(0, Number(at) - (Date.now() - started)));
  },
  log: sentence => console.log(sentence),
};

// The plug goes in. The card is the folder, and whatever packs are in build/packs now.
function powerOn() {
  if (engine) return;
  const life = ++boots;
  const options = ['--card', folder, ...(seed === undefined ? [] : ['--seed', String(Number(seed) + life - 1)]), ...(process.env.WIFI ? ['--wifi', process.env.WIFI] : []), ...(process.env.HIDDEN ? ['--hidden', process.env.HIDDEN] : [])];
  started = Date.now();
  const program_ = spawn(program, [...options, picture, ...Object.entries(card).map(([path, file]) => `${path}=${file}`)], { stdio: ['pipe', 'pipe', 'inherit'] });
  engine = program_;
  let cut = false;
  createInterface({ input: program_.stdout }).on('line', line => {
    const space = (line + ' ').indexOf(' ');
    const word = line.slice(0, space);
    // The power is off as soon as the engine says so, before its process has gone: a driver
    // that hears `off` may say `power on` straight away, and that must start a new engine.
    if (word === 'off') {
      cut = true;
      powerOff();
    }
    told[word]?.(line.slice(space + 1));
    // The drivers hear everything but what is for the phones.
    if (word !== 'send' && word !== 'opened') dials.forEach(send => send(line));
  });
  program_.on('exit', code => {
    if (cut) return;
    console.error(`The engine stopped (${code}).`);
    process.exit(1);
  });
}

// The power went: every phone has lost the knob, and the knob has forgotten them.
function powerOff() {
  engine = null;
  clearTimeout(wake);
  opening.length = 0;
  for (const { socket } of phones.values()) socket.destroy();
  phones.clear();
  console.log('The power is off');
}
powerOn();

// The heartbeat, as a knob's board has it (os/main/board.cpp): every page hears from the knob
// every five seconds, with a number that is new at each power-up and each new pack.
let puts = 0;
const run = Date.now();
const beat = () => JSON.stringify({ beat: `${run}-${boots}-${puts}` });
const beatAll = () => phones.forEach(phone => phone.send(beat()));
setInterval(beatAll, 5000);

// A pack that is built again is sent to the engine again, as a fetched pack is on a knob.
const settling = new Map();
watch(packs, (event, file) => {
  if (!file?.endsWith('.pack')) return;
  clearTimeout(settling.get(file));
  // The file is written in pieces: wait for the last.
  settling.set(file, setTimeout(() => {
    card[onCard(file)] = join(packs, file);
    tell(`put ${onCard(file)} ${card[onCard(file)]}`);
    puts++;
    beatAll();
  }, 300));
});

const dial = `<!doctype html><meta name=viewport content="width=device-width"><title>The knob</title>
<style>body{background:#222;color:#ccc;font:16px system-ui;text-align:center}
img{width:360px;height:360px;border-radius:50%;border:14px solid #555;cursor:pointer;display:block;margin:1em auto}
img.off{opacity:.15}button{font-size:1.5em;margin:.3em;padding:.3em 1em}</style>
<img id=glass src=/dial.bmp draggable=false><div><button id=left>&#8634; left</button><button id=right>right &#8635;</button></div>
<p>Click the screen to tap, press it for half a second to hold, or drag across it to swipe. The arrow keys turn the knob.</p>
<p><button id=plug>Pull the plug</button></p>
<script>const ws=new WebSocket('ws://'+location.host+'/dial/ws');
ws.onmessage=e=>{if(e.data==='frame'){glass.src='/dial.bmp?'+Date.now();glass.className='';plug.textContent='Pull the plug'}
if(e.data==='off'){glass.className='off';plug.textContent='Plug it in'}};
plug.onclick=()=>ws.send(glass.className?'power on':'power cut');
left.onclick=()=>ws.send('turn -1');right.onclick=()=>ws.send('turn 1');
let held=false,swiped=false,holding,from;const at=e=>Math.round(e.offsetX)+' '+Math.round(e.offsetY);
glass.onpointerdown=e=>{held=swiped=false;from=at(e);holding=setTimeout(()=>{held=true;ws.send('hold '+at(e));holding=setTimeout(()=>ws.send('longhold '+at(e)),1500)},500)};
glass.onpointermove=e=>{if(from&&!held&&at(e)!==from)clearTimeout(holding)};
glass.onpointerup=e=>{clearTimeout(holding);const[x,y]=(from||at(e)).split(' ');
if(!held&&Math.hypot(e.offsetX-x,e.offsetY-y)>30){swiped=true;ws.send('swipe '+from+' '+at(e))}from=null};
glass.onpointerleave=()=>clearTimeout(holding);
glass.onclick=e=>held||swiped||ws.send('tap '+at(e));
onkeydown=e=>{if(e.key==='ArrowLeft')ws.send('turn -1');if(e.key==='ArrowRight')ws.send('turn 1')}</script>`;

const server = createServer((request, response) => {
  let path = request.url.split('?')[0];
  const send = (type, body, more = {}) => response.writeHead(200, { 'Content-Type': type, ...more }).end(body);
  if (path === '/dial') return send('text/html', dial);
  if (path === '/dial.bmp') return send('image/bmp', readFileSync(picture), { 'Cache-Control': 'no-store' });
  // A knob with no power serves nothing.
  if (!engine) return request.socket.destroy();

  // The help page, as Knob OS serves it (os/main/settings.cpp): a skin from the console's pack,
  // or else the firmware's own. /config/state, which it also asks for, is the OS's and isn't here.
  if (path === '/help/steps') return send('application/json', steps);
  if (path === '/help' || path.startsWith('/help/')) {
    const skin = filesIn(card['console.pack'])[`web${path === '/help' ? '/help/index.html' : path}`];
    if (skin && !request.url.includes('plain')) return send(types[path.split('.').pop()] || 'text/html', skin);
    if (path === '/help') return send('text/html', readFileSync(new URL('../os/main/help.html', import.meta.url)));
  }

  // A seat's picture, from where the engine wrote it on the card, as Knob OS serves it
  // (os/main/phones.cpp).
  if (/^\/face\/(big-)?[0-9a-f]{8}\.jpg$/.test(path)) {
    const file = join(folder, 'tmp/faces', path.slice(6));
    if (!existsSync(file)) return response.writeHead(404).end('No such picture');
    return send('image/jpeg', readFileSync(file), { 'Cache-Control': 'max-age=31536000, immutable' });
  }

  // A page from the pack, compressed if the pack keeps it so. React and the kit, at /kit/,
  // are the console's pack's whatever game is running (os/main/settings.cpp).
  if (path === '/') path = '/index.html';
  const name = `web${path}`;
  const type = types[path.split('.').pop()] || 'application/octet-stream';
  const from = path.startsWith('/kit/') ? filesIn(card['console.pack']) : serving;
  if (from[`${name}.gz`]) return send(type, from[`${name}.gz`], { 'Content-Encoding': 'gzip' });
  if (from[name]) return send(type, from[name]);
  // Knob OS serves /about and /config itself, and there is no such knob here. The answer has
  // a way back, as those pages have: in a playtest on 2026-12-14 someone opened About and was
  // out of the game for the rest of the evening.
  response.writeHead(404, { 'Content-Type': 'text/html' }).end('<p>Not in the pack. Only a real knob has this page.</p><p><a href="/">Back to the table</a></p>');
});

const power = { 'power cut': () => tell('cut'), 'power cut saving': () => tell('cut saving'), 'power on': powerOn };

server.on('upgrade', (request, socket) => {
  if (request.url === '/dial/ws') {
    const send = accept(request, socket, text => (power[text] ? power[text]() : tell(text)), () => dials.delete(send));
    dials.add(send);
    return;
  }
  if (!engine) return socket.destroy();

  // A phone. What it says before the engine has numbered it waits. It belongs to this power-up
  // only: after a cut the knob that numbered it is gone.
  const life = boots;
  let number = null;
  let gone = false;
  const early = [];
  const close = () => {
    if (life !== boots) return; // The number is another phone's now.
    phones.delete(number);
    tell(`close ${number}`);
  };
  const send = accept(
    request,
    socket,
    text => {
      if (life !== boots) return;
      if (number === null) early.push(text);
      else tell(`say ${number} ${text}`);
    },
    () => {
      gone = true;
      if (number !== null) close();
    },
  );
  opening.push(given => {
    number = given;
    if (gone) return close();
    phones.set(number, { send, socket });
    send(beat());
    early.forEach(text => tell(`say ${number} ${text}`));
  });
  tell('open');
});
