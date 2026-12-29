// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import { Person } from './Person.jsx';

const medals = row =>
  [['\u{1F947}', row.gold], ['\u{1F948}', row.silver], ['\u{1F949}', row.bronze]]
    .filter(([, count]) => count)
    .map(([medal, count]) => medal + (count > 1 ? `×${count}` : ''))
    .join(' ');

// The leaderboard, which is the same in every game (engine/scores.h). `rows` is the game's
// board (state.leaderboard.board: a name and its points) or the evening's
// (state.leaderboard.evening: a name and its medals). `you` is the phone's seat, whose row is
// marked.
export function Leaderboard({ rows, you = -1 }) {
  return (
    <ol className="leaderboard">
      {rows.map((row, place) => {
        // A seat is 0 or more. Whoever holds the knob is -1, which is also a phone with no
        // seat. A pair's row is both of theirs (`also` is the other seat).
        const mine = you >= 0 && (row.who === you || row.also === you);
        return (
          <li key={place} style={{ '--place': place }}>
            <Person seat={row.who} name={row.name} also={row.also} mine={mine} />
            <span className="score">{'points' in row ? row.points : medals(row)}</span>
          </li>
        );
      })}
    </ol>
  );
}
