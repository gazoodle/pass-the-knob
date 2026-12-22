// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import { useContext } from 'react';
import { Table } from './Person.jsx';

// The practice round, as every page shows it (engine/practice.h, which says what one is).
// <Page> puts it there, so no game's page has any of its own. The knob asks "Practice round
// first?" before a game that has one, says what each step is until someone says "Got it",
// and asks what next at the end. A tap on the knob answers each, and so do the marshal's
// buttons here. While the game practises and the knob is saying nothing, a tag at the top
// says that nothing counts. `practice` is for a page that shows one of its own making, as
// the specimen does.
export function Practice({ practice }) {
  const { you, marshal, act, display, ...table } = useContext(Table);
  practice ??= table.practice;
  if (!practice) return null;

  const mine = !display && you >= 0 && you === marshal;
  const say = answer => () => act.tell(`practice ${answer}`);
  const knob = mine ? 'Or tap the knob.' : 'A tap on the knob says so.';

  if (practice.stage === 'ask') {
    return (
      <div className="practice" role="dialog" aria-label="Practice round first?">
        <h2 className="headline">Practice round first?</h2>
        <p className="instruction">One round where the knob shows everyone what to do, and nothing counts.</p>
        {mine && (
          <div className="answers">
            <button type="button" className={practice.yes ? 'button beckon' : 'button second'} onClick={say('yes')}>
              Yes, show us how
            </button>
            <button type="button" className={practice.yes ? 'button second' : 'button beckon'} onClick={say('no')}>
              No, play for real
            </button>
          </div>
        )}
        <p className="note">{mine ? 'Or twist the knob to choose, and tap it.' : 'Whoever holds the knob twists it to choose, and taps.'}</p>
      </div>
    );
  }

  if (practice.stage === 'over') {
    return (
      <div className="practice" role="dialog" aria-label="That was the practice">
        <h2 className="headline">That was the practice</h2>
        <p className="instruction">Nothing in it counted.</p>
        {mine && (
          <div className="answers">
            <button type="button" className="button beckon" onClick={say('real')}>
              Play for real
            </button>
            <button type="button" className="button second" onClick={say('again')}>
              Practise again
            </button>
            <button type="button" className="button second" onClick={say('leave')}>
              Leave
            </button>
          </div>
        )}
        <p className="note">{mine ? 'Or twist the knob to choose, and tap it.' : 'Whoever holds the knob twists it to choose, and taps.'}</p>
      </div>
    );
  }

  if (!practice.coach) {
    return (
      <p className="practice-tag" role="status">
        Practice: nothing counts
      </p>
    );
  }
  return (
    <div className="practice" role="dialog" aria-label="Practice">
      <p className="note">Practice</p>
      <h2 className="headline">{practice.coach}</h2>
      {mine && (
        <div className="answers">
          <button type="button" className="button beckon" onClick={say('got')}>
            Got it
          </button>
        </div>
      )}
      <p className="note">Nothing starts until everyone has read this. {knob}</p>
    </div>
  );
}
