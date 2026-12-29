// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What the knob serves at /kit/kit.js: React and the kit, one copy for every page
// (docs/look-and-feel.md). A page is built without them (vite.page.js) and imports them by
// their usual names, 'react', 'react-dom/client' and 'kit'.
//
// This list is a contract between a page and a knob that arrive separately, as the engine's
// natives are for a game's module: it may grow, and nothing in it changes meaning or goes.
import './kit.css';

export {
  createContext,
  useCallback,
  useContext,
  useEffect,
  useId,
  useLayoutEffect,
  useMemo,
  useReducer,
  useRef,
  useState,
  useSyncExternalStore,
} from 'react';
export { Fragment, jsx, jsxs } from 'react/jsx-runtime';
export { createRoot } from 'react-dom/client';

export { Face, People, Person, Table } from './Person.jsx';
export { Leaderboard } from './Leaderboard.jsx';
export { Fanfare, Podium } from './Fanfare.jsx';
export { GoAhead, Sure } from './GoAhead.jsx';
export { Join } from './Join.jsx';
export { Floor, Lobby, Portrait, Shout } from './Lobby.jsx';
export { Marshal } from './Marshal.jsx';
export { Nudge, Nudges } from './Nudge.jsx';
export { over } from './over.js';
export { Page } from './Page.jsx';
export { Paused } from './Paused.jsx';
export { Practice } from './Practice.jsx';
export { Context, Countdown, Dispute, GetReady, Pause, Raise, Sound, TimeBar, Turn, Vote, Watching } from './Play.jsx';
export { Choice, Field, Said } from './Said.jsx';
export { useTable } from './useTable.js';
export { giver, snap } from '../table.js';
