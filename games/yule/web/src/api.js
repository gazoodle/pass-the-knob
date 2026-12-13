import { useCallback, useEffect, useState } from 'react';
import { connect } from '../../../../web/table.js';

// In development, `?mock=briefing` (or any name in mock.js) shows that screen with made-up
// data, so every screen can be seen without a knob to tap. It is left out of the built page.
const mock = import.meta.env.DEV ? new URLSearchParams(location.search).get('mock') : null;

// The knob pushes the game to this phone whenever it changes: the phone's place at the table
// and what the game says its seat may see, as one object. The prototype asked for the same
// object once a second.
let game = null;
const watchers = new Set();
const table = mock
  ? null
  : connect('yule', state => {
      // The table speaks before the game does. Until both have, there is nothing to show.
      game = state.phase ? state : null;
      watchers.forEach(watch => watch(game));
    });

// What the page's buttons do, by the names the prototype's page gave them.
const actions = {
  '/ready': () => table.say('ready'),
  '/stuck': () => table.say('stuck'),
  '/vote': body => table.say(`vote ${body.s}`),
  '/nudge': body => table.nudge(body.s, body.p),
};

export async function post(path, body = {}) {
  if (!mock) actions[path](body);
}

// Makes a big screen a phone again (web/table.js).
export const stopDisplay = () => table?.display(false);

export async function join(name) {
  return mock ? true : table.join(name);
}

// The game as this phone may see it.
export function useGame() {
  const [state, setState] = useState(game);
  useEffect(() => {
    if (mock) {
      import('./mock.js').then(module => setState(module.states[mock]));
      return;
    }
    watchers.add(setState);
    setState(game);
    return () => watchers.delete(setState);
  }, []);
  // The page asks for the game again after each thing it does. It has no need to: the knob
  // sends every change.
  const refresh = useCallback(() => {}, []);
  return [state, refresh];
}
