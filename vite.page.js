// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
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
import react from '@vitejs/plugin-react';
import { defineConfig, mergeConfig } from 'vite';

const kit = '/kit/kit.js';
const fromTheKnob = ['react', 'react/jsx-runtime', 'react-dom/client', 'kit'];
const knob = process.env.KNOB || 'http://192.168.4.1';

export const page = (more = {}) =>
  defineConfig(({ command }) =>
    mergeConfig(
      command === 'serve'
        ? {
            plugins: [react()],
            resolve: { alias: { kit: new URL('web/kit/index.js', import.meta.url).pathname } },
            server: { proxy: { '/ws': { target: knob, ws: true }, '/face': knob } },
          }
        : {
            plugins: [
              react(),
              {
                // The kit's stylesheet, ahead of the page's own so that a page's styles for its play win.
                name: 'kit-stylesheet',
                transformIndexHtml: () => [{ tag: 'link', attrs: { rel: 'stylesheet', href: '/kit/kit.css' }, injectTo: 'head-prepend' }],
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
