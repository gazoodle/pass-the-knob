// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import { useContext } from 'react';
import { Table } from './Person.jsx';

// The game standing still while the knob's menu is open over it (docs/style/knob.md,
// "Hold"; Engine::pause()). <Page> puts it there, over the play, so nothing in a game can be
// pressed while its clock is stopped. Shutting the menu on the knob carries on, and so does
// the marshal's button here, so that whoever holds the knob can't keep a game stopped.
// `paused` is for a page that shows one of its own making, as a made-up state does.
export function Paused({ paused }) {
  const { you, marshal, act, display, ...table } = useContext(Table);
  if (!(paused ?? table.paused)) return null;

  const mine = !display && you >= 0 && you === marshal;
  return (
    <div className="practice paused" role="dialog" aria-label="Paused">
      <h2 className="headline">Paused</h2>
      <p className="instruction">The menu is open on the knob. The game carries on from here when it is shut.</p>
      {mine && (
        <div className="answers">
          <button type="button" className="button beckon" onClick={() => act.tell('resume')}>
            Carry on
          </button>
        </div>
      )}
    </div>
  );
}
