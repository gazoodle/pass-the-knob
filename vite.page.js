// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// How every page is built: the console's and each game's. A page's own vite.config.js is
// `export default page()`, or `page({ ... })` with whatever it adds.
//
// React and the kit are the system's (docs/look-and-feel.md): a page is built without them
// and asks the knob for them at /kit/kit.js, where the one copy on the card is served
// whatever game is running. So a phone fetches them once, and a pack stays small. What that
// file exports is in web/kit/index.js.
//
// `npm run dev` in a page's folder serves it from this computer with the kit's source, so
// both can be worked on without making a pack: with `?mock=<name>` for one of the page's
// made-up states, or else with its connection passed on to a knob, which must be showing
// that page. KNOB names the knob, and otherwise it is the one at its own Wi-Fi's address.
import { existsSync, readFileSync } from 'node:fs';
import { join } from 'node:path';
import react from '@vitejs/plugin-react';
import { defineConfig, mergeConfig } from 'vite';

const kit = '/kit/kit.js';
const fromTheKnob = ['react', 'react/jsx-runtime', 'react-dom/client', 'kit'];
const knob = process.env.KNOB || 'http://192.168.4.1';

const stalled = `(function check(wait) {
  setTimeout(function () {
    if (window.knobPage || window.knobTooOld) return;
    var again = function () { check(5000); };
    fetch(location.href, { cache: 'no-store' }).then(function (answer) { answer.ok ? location.reload() : again(); }, again);
  }, wait);
})(20000);`;

// What a page says of itself when it is blank because something failed: a script or a
// stylesheet that didn't arrive, or an error that stopped it. It is said only while the
// page shows nothing, a second after the failure, so an error in a page that goes on working
// puts nothing on the screen. Its styles are its own because the kit's stylesheet may be
// what didn't arrive. Why: the owner's iPad showed a blank blue page on 2026-12-17 and
// nothing said what had failed.
//
// A browser too old for the pages is told so at once, and nothing else: no script of the
// page's will ever start there, so "open it again" was wrong, and the check above, which
// fetches, was itself the error shown. It is one with no fetch, no modules or none of the
// syntax a page is built with. Why: a television's own browser, on 2026-12-31. It is
// written as such a browser can read it, which is why it is not in a file of its own.
const faults = `(function () {
  var said = [];
  var old = !window.fetch || !('noModule' in document.createElement('script'));
  try { new Function('a', 'a ??= 1; return a?.b'); } catch (e) { old = true; }
  window.knobTooOld = old;
  function show() {
    var root = document.getElementById('root');
    if (root && root.firstChild) return;
    var note = document.getElementById('knob-fault') || document.body.appendChild(document.createElement('pre'));
    note.id = 'knob-fault';
    note.setAttribute('role', 'alert');
    note.style.cssText = 'margin:1em;padding:1em;border-radius:0.5em;background:#7a1020;color:#fff;font:1rem/1.4 system-ui,sans-serif;white-space:pre-wrap;overflow-wrap:anywhere';
    // Read from a sofa on a television and from a hand on a phone: a thirty-sixth of the
    // screen's width, and never under a phone's own size. In script, since such a browser has no max().
    note.style.fontSize = Math.max(16, Math.round(innerWidth / 36)) + 'px';
    note.textContent = old
      ? 'This browser is too old to show Pass the Knob.\\n\\nOpen ' + location.href + ' on a phone, a tablet or a computer instead. To see it on a television, show that screen on it.'
      : 'This page could not start. Close it and open it again.\\n\\nWhat went wrong:\\n' + said.join('\\n');
  }
  if (old) addEventListener('DOMContentLoaded', show);
  function say(what) {
    if (said.indexOf(what) < 0 && said.length < 8) said.push(what);
    setTimeout(show, 1000);
  }
  addEventListener('error', function (event) {
    var from = event.target;
    if (from && from !== window) {
      if (from.tagName === 'SCRIPT' || from.tagName === 'LINK') say((from.src || from.href) + ' did not arrive');
    } else say((event.message || 'An error') + (event.filename ? ' (' + event.filename.replace(/^.*\\//, '') + ' line ' + event.lineno + ')' : ''));
  }, true);
  addEventListener('unhandledrejection', function (event) {
    say(String((event.reason && (event.reason.stack || event.reason.message)) || event.reason));
  });
})();`;

export const page = (more = {}) =>
  defineConfig(({ command }) =>
    mergeConfig(
      command === 'serve'
        ? {
            plugins: [
              react(),
              {
                // What tools/pack puts beside a game's page, served from the game's folder: its
                // briefing and its picture (web/kit/HowTo.jsx). The picture is the painting as
                // it is, a PNG under a JPEG's name, which a browser shows all the same.
                name: 'pack-files',
                configureServer(server) {
                  const files = { '/how.txt': '../how', '/art.jpg': '../art.png' };
                  server.middlewares.use((request, response, next) => {
                    const file = files[request.url.split('?')[0]];
                    const path = file && join(server.config.root, file);
                    if (!path || !existsSync(path)) return next();
                    response.end(readFileSync(path));
                  });
                },
              },
            ],
            resolve: { alias: { kit: new URL('web/kit/index.js', import.meta.url).pathname } },
            server: { proxy: { '/ws': { target: knob, ws: true }, '/face': knob } },
          }
        : {
            plugins: [
              react(),
              {
                // The kit's stylesheet, ahead of the page's own so that a page's styles for its play
                // win. Then what an iPad or an iPhone reads when the page is added to its Home
                // Screen, from whatever game it was showing: the knob's icon, and the manifest
                // (web/kit/public/), which opens the icon as the big screen, on its own with no
                // Safari round it (Lobby.jsx: HomeScreen).
                //
                // First, what a blank page says of itself (faults, above). Then a check on the
                // page itself. A page whose scripts didn't all arrive is
                // blank and has nothing in it to try again, and one on a Home Screen has no
                // reload button either: an iPad big screen was left so by an update on
                // 2026-12-17. So a page that hasn't started in 20 seconds (web/table.js says
                // when it has) loads itself again, once the knob answers, and asks every 5
                // seconds until it does. It is 20 because a reload on a slow connection
                // throws away what has arrived.
                name: 'kit-head',
                transformIndexHtml: () =>
                  [
                    { tag: 'script', children: faults },
                    { tag: 'script', children: stalled },
                    { tag: 'link', attrs: { rel: 'stylesheet', href: '/kit/kit.css' } },
                    { tag: 'link', attrs: { rel: 'manifest', href: '/kit/manifest.json' } },
                    { tag: 'link', attrs: { rel: 'apple-touch-icon', href: '/kit/icon.png' } },
                    { tag: 'meta', attrs: { name: 'apple-mobile-web-app-title', content: 'Pass the Knob' } },
                    { tag: 'meta', attrs: { name: 'apple-mobile-web-app-capable', content: 'yes' } },
                  ].map(tag => ({ ...tag, injectTo: 'head-prepend' })),
              },
            ],
            build: {
              rollupOptions: {
                external: fromTheKnob,
                output: { paths: Object.fromEntries(fromTheKnob.map(name => [name, kit])) },
              },
            },
          },
      more,
    ),
  );
