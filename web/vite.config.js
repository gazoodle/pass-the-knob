// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

// The console's pages: its own, shown while no game is running, and the kit's specimen.
import { page } from '../vite.page.js';

export default page({ build: { rollupOptions: { input: ['index.html', 'specimen.html'] } } });
