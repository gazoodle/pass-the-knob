import react from '@vitejs/plugin-react';
import { defineConfig } from 'vite';

// `npm run dev` serves the page from this computer and passes the game's calls on to the knob,
// so the page can be worked on without flashing. The computer's Wi-Fi must be on the knob's network.
const knob = 'http://192.168.4.1';

export default defineConfig({
  plugins: [react()],
  server: {
    proxy: Object.fromEntries(['/state', '/join', '/ready', '/stuck', '/vote', '/nudge'].map(path => [path, knob])),
  },
});
