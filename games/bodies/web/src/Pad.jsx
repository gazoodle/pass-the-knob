// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The pad: a panel to draw on with a finger, in eight inks, and to put emoji on, each of
// which is dragged into place, or sent to where the panel is tapped, and sized with a
// slider. Undo takes the last thing away. It holds `room` characters of sketch.
//
// `above` is the part above this one. Its bottom strip lies under the top of this panel,
// as it will when the creature is unrolled, so that this part is drawn over it to join on.
// `fold` shades this part's own strip, which is what the next person is shown. `hurry`
// sends what there is at once, when time is up. `again` clears the pad once it has sent,
// for the wall. Done is at the top, where a phone's own bar at the bottom can't cover it
// (owner, 2026-12-31).
import { useEffect, useMemo, useRef, useState } from 'react';
import { Marks } from './Sketch.jsx';
import { decode, EMOJI, encode, HEIGHT, INKS, STRIP, WIDTH } from './sketch.js';

const clamp = (value, most) => Math.max(0, Math.min(most, Math.round(value)));

export function Pad({ room, above, fold = false, hurry = false, again = false, done = 'Done', onSend }) {
  const [items, setItems] = useState([]);
  const [stroke, setStroke] = useState(null);  // The points of the line being drawn.
  const [ink, setInk] = useState(0);
  const [stamping, setStamping] = useState(false);
  const [picked, setPicked] = useState(-1);
  const panel = useRef(null);
  const drag = useRef(null);

  const all = stroke ? [...items, { c: ink, points: stroke }] : items;
  const used = encode(all).length;
  const latest = useRef(all);
  latest.current = all;

  const send = () => {
    onSend(encode(latest.current));
    if (again) setItems([]), setStroke(null), setPicked(-1);
  };
  useEffect(() => {
    if (hurry) send();
    // Only time running out sends it, and once.
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [hurry]);

  const where = event => {
    const box = panel.current.getBoundingClientRect();
    return [clamp(((event.clientX - box.left) / box.width) * WIDTH, WIDTH - 1), clamp(((event.clientY - box.top) / box.height) * HEIGHT, HEIGHT - 1)];
  };
  const down = event => {
    const [x, y] = where(event);
    panel.current.setPointerCapture(event.pointerId);
    if (!stamping) return void (used + 5 <= room && setStroke([[x, y]]));
    // The emoji on top of the ones under the finger, or else the one last picked, which
    // goes to where the finger is.
    const hit = items.findLastIndex(item => item.e !== undefined && Math.hypot(item.x - x, item.y - y) <= 24 + item.s * 3.6);
    if (hit >= 0) {
      setPicked(hit);
      drag.current = { x: items[hit].x - x, y: items[hit].y - y };
    } else if (items[picked]?.e !== undefined) {
      setItems(items.map((item, index) => (index === picked ? { ...item, x, y } : item)));
      drag.current = { x: 0, y: 0 };
    }
  };
  const move = event => {
    const [x, y] = where(event);
    if (stroke) {
      const [lastX, lastY] = stroke[stroke.length - 1];
      if (Math.hypot(x - lastX, y - lastY) >= 4 && used + 3 <= room) setStroke([...stroke, [x, y]]);
    } else if (drag.current && picked >= 0) {
      setItems(items.map((item, index) => (index === picked ? { ...item, x: clamp(x + drag.current.x, WIDTH - 1), y: clamp(y + drag.current.y, HEIGHT - 1) } : item)));
    }
  };
  const up = () => {
    if (stroke) setItems([...items, { c: ink, points: stroke }]), setStroke(null);
    drag.current = null;
  };

  const stamp = e => {
    if (used + 7 > room) return;
    setItems([...items, { e, x: WIDTH / 2, y: HEIGHT / 2, s: 12 }]);
    setPicked(items.length);
  };
  const drawn = useMemo(() => <Marks items={items} picked={stamping ? picked : -1} />, [items, picked, stamping]);
  const joined = useMemo(() => above !== undefined && <Marks items={decode(above)} />, [above]);
  const full = used + 5 > room;

  return (
    <div className="pad">
      <button type="button" className={items.length ? 'button wide beckon' : 'button wide'} disabled={!items.length} onClick={send}>{done}</button>
      <svg
        ref={panel}
        className="sketch panel"
        viewBox={`0 0 ${WIDTH} ${HEIGHT}`}
        onPointerDown={down}
        onPointerMove={move}
        onPointerUp={up}
        onPointerCancel={up}
        role="img"
        aria-label="Your drawing"
      >
        {above !== undefined && (
          <>
            <rect className="zone" width={WIDTH} height={STRIP} />
            <svg width={WIDTH} height={STRIP} viewBox={`0 ${HEIGHT - STRIP} ${WIDTH} ${STRIP}`}>{joined}</svg>
          </>
        )}
        {fold && (
          <>
            <rect className="zone" y={HEIGHT - STRIP} width={WIDTH} height={STRIP} />
            <text className="zoned" x={WIDTH / 2} y={HEIGHT - 8} textAnchor="middle">The next person sees only this strip: draw right down to the edge</text>
          </>
        )}
        {drawn}
        {stroke && <Marks items={[{ c: ink, points: stroke }]} />}
      </svg>

      {stamping && (
        <>
          <div className="stamps">
            {EMOJI.map((emoji, index) => (
              <button key={emoji} type="button" onClick={() => stamp(index)}>{emoji}</button>
            ))}
          </div>
          {items[picked]?.e !== undefined ? (
            <label className="size">
              Size
              <input type="range" min="0" max="63" value={items[picked].s} onChange={event => setItems(items.map((item, index) => (index === picked ? { ...item, s: Number(event.target.value) } : item)))} />
            </label>
          ) : (
            <p className="note">Tap one to put it on the drawing. Then drag it, or tap where it should go.</p>
          )}
        </>
      )}
      <div className="inks">
        {INKS.map((colour, index) => (
          <button key={colour} type="button" className={!stamping && ink === index ? 'ink chosen' : 'ink'} style={{ background: colour }} aria-label={`Ink ${index + 1}`} aria-pressed={!stamping && ink === index}
            onClick={() => (setInk(index), setStamping(false))} />
        ))}
      </div>
      <div className="tools">
        <button type="button" className={stamping ? 'button small' : 'button second small'} aria-pressed={stamping} onClick={() => setStamping(!stamping)}>😀 Emoji</button>
        <button type="button" className="button second small" disabled={!items.length} onClick={() => (setItems(items.slice(0, -1)), setPicked(-1))}>Undo</button>
        {(full || used > room * 0.8) && <span className="note">{full ? 'You are out of ink.' : 'Not much ink left.'}</span>}
      </div>
    </div>
  );
}
