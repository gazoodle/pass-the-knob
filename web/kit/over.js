// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import { useSyncExternalStore } from 'react';

// What is open over the job on a phone's page (docs/style/phone.md): More, Help or the
// marshal's page, one opened from another. The page shows the last of them, Back shuts it
// and Home shuts them all, so that Home is always the thing to do now.
let open = [];
const watchers = new Set();
const watch = watcher => (watchers.add(watcher), () => watchers.delete(watcher));
const set = next => {
  open = next;
  watchers.forEach(watcher => watcher());
};

export const over = {
  open: name => set([...open.filter(other => other !== name), name]),
  shut: name => set(open.filter(other => other !== name)),
  back: () => set(open.slice(0, -1)),
  home: () => set([]),
  // A button in the bar opens its page, and shuts it if it is the one showing.
  toggle: name => (open.at(-1) === name ? over.back() : over.open(name)),
};
export const useOver = () => useSyncExternalStore(watch, () => open);
