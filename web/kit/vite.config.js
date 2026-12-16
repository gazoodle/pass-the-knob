// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Builds the kit, with React inside it, into dist/kit, which the knob serves at /kit/ from
// the console's pack (os/main/settings.cpp). The built files have names that change when they
// do, under assets/, so a phone keeps them for good. Pages ask for /kit/kit.js and
// /kit/kit.css, whose names never change: each is one line that names the built file, and is
// asked for every time.
import react from '@vitejs/plugin-react';
import { defineConfig } from 'vite';

const named = {
  name: 'kit-named',
  enforce: 'post',
  generateBundle(_, bundle) {
    const built = Object.values(bundle);
    const script = built.find(file => file.type === 'chunk' && file.isEntry);
    const sheet = built.find(file => file.fileName.endsWith('.css'));
    if (!script || !sheet) this.error('The kit built no script or no stylesheet');
    this.emitFile({ type: 'asset', fileName: 'kit.js', source: `export * from './${script.fileName}';\n` });
    this.emitFile({ type: 'asset', fileName: 'kit.css', source: `@import './${sheet.fileName}';\n` });
  },
};

export default defineConfig({
  root: import.meta.dirname,
  base: '/kit/',
  plugins: [react(), named],
  build: {
    outDir: '../dist/kit',
    emptyOutDir: true,
    rollupOptions: {
      input: 'index.js',
      preserveEntrySignatures: 'strict',
      output: { entryFileNames: 'assets/kit-[hash].js', assetFileNames: 'assets/kit-[hash][extname]' },
    },
  },
});
