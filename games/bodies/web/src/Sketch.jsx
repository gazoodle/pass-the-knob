// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// A sketch shown: its lines and emoji on paper, at whatever size it is given.
import { useMemo } from 'react';
import { decode, EMOJI, HEIGHT, INKS, sized, STRIP, WIDTH } from './sketch.js';

// The items of a sketch, inside an <svg> of the panel's size. `picked` is the emoji being
// moved, which the pad rings.
export function Marks({ items, picked = -1 }) {
  return items.map((item, index) =>
    item.e === undefined ? (
      <polyline
        key={index}
        // One point is a dot, which a line of two points in one place draws.
        points={(item.points.length === 1 ? [item.points[0], item.points[0]] : item.points).map(([x, y]) => `${x},${y}`).join(' ')}
        fill="none"
        stroke={INKS[item.c]}
        strokeWidth="5"
        strokeLinecap="round"
        strokeLinejoin="round"
      />
    ) : (
      <g key={index}>
        {index === picked && <circle cx={item.x} cy={item.y} r={sized(item.s) * 0.62} fill="none" stroke="#2b6fd6" strokeWidth="2" strokeDasharray="6 6" />}
        <text x={item.x} y={item.y} fontSize={sized(item.s)} textAnchor="middle" dominantBaseline="central">
          {EMOJI[item.e]}
        </text>
      </g>
    ),
  );
}

// `strip` shows only the bottom of it, as whoever draws the next part sees it.
export function Sketch({ sketch = '', strip = false }) {
  const items = useMemo(() => decode(sketch), [sketch]);
  return (
    <svg className="sketch" viewBox={strip ? `0 ${HEIGHT - STRIP} ${WIDTH} ${STRIP}` : `0 0 ${WIDTH} ${HEIGHT}`} aria-hidden="true">
      <Marks items={items} />
    </svg>
  );
}
