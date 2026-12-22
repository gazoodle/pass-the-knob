// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// What a phone or a big screen shows while Christmas Cracker is played: that it is on the
// knob, and what kind of cracker is out, so the table knows whether to guess, answer or
// groan. What is in the cracker is never told to a page (games/cracker/main.cpp). The page
// is here so that a phone keeps its place at the table, and the marshal their controls.
import { createRoot } from 'react-dom/client';
import { Page, useTable } from 'kit';
import { mocks } from './mock.js';

const out = {
  trivia: 'Whoever has the knob has a question to ask the table.',
  charade: 'Whoever has the knob is acting something out. Guess what it is.',
  describe: 'Whoever has the knob is describing something without saying it. Guess what it is.',
  joke: 'Whoever has the knob has a joke to read out.',
  fish: 'The fortune fish is telling the fortune of whoever has the knob.',
  crown: 'Whoever has the knob wears the paper crown, and has a rule for everyone.',
  vote: 'Would you rather…? On three, put one hand up for the first, or two for the second.',
};

function Cracker() {
  const [state, act] = useTable('cracker', mocks);
  return (
    <Page state={state} act={act} title="Christmas Cracker">
      <p className="headline">{out[state?.kind] ?? 'A cracker is being pulled.'}</p>
      <p className="instruction">This one is played on the knob, as it is passed along the table. Nobody needs a phone.</p>
    </Page>
  );
}

createRoot(document.getElementById('root')).render(<Cracker />);
