import { useCallback, useEffect, useState } from 'react';

// In development, `?mock=briefing` (or any name in mock.js) shows that screen with made-up
// data, so every screen can be seen without a knob to tap. It is left out of the built page.
const mock = import.meta.env.DEV ? new URLSearchParams(location.search).get('mock') : null;

const token = () => localStorage.yule || '';

async function fetchState() {
  if (mock) return (await import('./mock.js')).states[mock];
  return (await fetch(`/state?t=${token()}`)).json();
}

// Every call carries the phone's token, which is how the knob knows whose seat it is.
export async function post(path, body = {}) {
  if (mock) return { ok: true, json: async () => ({ t: 'mock' }) };
  return fetch(path, { method: 'POST', body: new URLSearchParams({ t: token(), ...body }) });
}

export async function join(name) {
  const response = await post('/join', { name });
  if (response.ok) localStorage.yule = (await response.json()).t;
  return response.ok;
}

// The game as this phone may see it, asked for every second.
// The knob's web server has too few connections to hold one open for each phone and push.
export function useGame() {
  const [game, setGame] = useState(null);
  const refresh = useCallback(async () => {
    try {
      setGame(await fetchState());
    } catch {
      // Out of range or the knob is restarting. Keep what is on screen and ask again.
    }
  }, []);
  useEffect(() => {
    refresh();
    const timer = setInterval(refresh, 1000);
    return () => clearInterval(timer);
  }, [refresh]);
  return [game, refresh];
}
