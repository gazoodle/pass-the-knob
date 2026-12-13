import react from '@vitejs/plugin-react';
import { defineConfig } from 'vite';

// `npm run dev` serves the page from this computer and passes its connection on to the knob,
// so the page can be worked on without sending a pack. The computer's Wi-Fi must be on the
// knob's network, and the knob must be running the game.
const knob = 'http://192.168.4.1';

export default defineConfig({
  plugins: [react()],
  server: {
    proxy: { '/ws': { target: knob, ws: true } },
  },
});
