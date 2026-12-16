// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What a phone or a big screen shows while noughts and crosses is played on the knob: that it
// is, and nothing else, because the game is all on the knob. The page is here so that a
// phone keeps its place at the table, and the marshal their controls, and so that it follows
// the knob back to the console's page when the game is left.
import { createRoot } from 'react-dom/client';
import { Page, useTable } from 'kit';

function NoughtsAndCrosses() {
  const [state, act] = useTable('tictactoe');
  return (
    <Page state={state} act={act} title="Noughts and crosses">
      <p className="instruction">Someone is playing the knob at noughts and crosses. This page changes when they have finished.</p>
    </Page>
  );
}

createRoot(document.getElementById('root')).render(<NoughtsAndCrosses />);
