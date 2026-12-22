// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The finished games the knob has kept (engine/records.h), on the marshal's page
// (web/kit/Marshal.jsx): the newest first under the day each was played, each opening to its
// scores. They are asked for when this is shown and when "Older games" is pressed, and at no
// other time.
import { useContext, useEffect, useState } from 'react';
import { Leaderboard } from '../Leaderboard.jsx';
import { Table } from '../Person.jsx';

// A game is dated by the clock of the phone that told the knob the time, `zone` minutes ahead
// of UTC, so it is shown as that phone's clock had it, wherever this one is.
const local = game => new Date(game.at + game.zone * 60000);
const day = game => (game.at ? local(game).toLocaleDateString('en-GB', { timeZone: 'UTC', weekday: 'long', day: 'numeric', month: 'long', year: 'numeric' }) : 'Date not known');
const time = game => (game.at ? local(game).toLocaleTimeString('en-GB', { timeZone: 'UTC', hour: '2-digit', minute: '2-digit' }) : '');

// The seats were that day's, and are other people's now, so a row is a name alone.
const rows = game => game.scores.board.map(({ name, points }) => ({ who: -1, name, points }));

export function Records() {
  const { act } = useContext(Table);
  const [games, setGames] = useState([]);
  const [more, setMore] = useState(false);
  const [state, setState] = useState('asking'); // Or 'here', or 'failed'.

  const ask = async from => {
    setState('asking');
    const told = await act.records(from);
    if (!told) return setState('failed');
    setGames(had => [...had.slice(0, told.from), ...told.games]);
    setMore(told.more);
    setState('here');
  };
  useEffect(() => {
    ask(0);
  }, []);

  return (
    <>
      {state === 'here' && games.length === 0 && <p className="note">No game has been finished on this knob yet. Each one that is will be kept here, with its scores.</p>}
      {games.map((game, index) => {
        const winner = game.scores.board.find(row => row.points > 0);
        return (
          <div key={index}>
            {(index === 0 || day(game) !== day(games[index - 1])) && <h2 className="day">{day(game)}</h2>}
            <details className="record">
              <summary>
                <span className="name">{game.game}</span>
                {winner && <span className="tag gold">{winner.name}</span>}
                <span className="tag">{time(game) || `${game.scores.board.length} played`}</span>
              </summary>
              <Leaderboard rows={rows(game)} />
            </details>
          </div>
        );
      })}
      {state === 'asking' && <p className="note">Asking the knob&hellip;</p>}
      {state === 'failed' && <p className="bad">The knob didn&rsquo;t answer.</p>}
      {state !== 'asking' && (more || state === 'failed') && (
        <div className="row">
          <button type="button" className="button second" onClick={() => ask(state === 'failed' ? 0 : games.length)}>
            {state === 'failed' ? 'Try again' : 'Older games'}
          </button>
        </div>
      )}
    </>
  );
}
