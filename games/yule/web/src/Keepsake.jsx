// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

import { useEffect, useRef, useState } from 'react';
import Tree from './Tree.jsx';

// A picture for each player to take home: the tree with everyone's bauble, their name, what
// they did and an award for it. It is drawn on the phone, so nothing extra is asked of the knob.

// What this player has done so far, counted on their own phone as each reveal arrives. A phone
// that reloads the page in the middle of a reveal misses that round. A new game starts it again.
export function useTally(game) {
  const before = useRef(null);
  const phase = game?.phase ?? null;
  useEffect(() => {
    const was = before.current;
    before.current = phase;
    if (phase === 'lobby') delete localStorage.yuleTally;
    if (phase !== 'reveal' || was === null || was === 'reveal' || game.verdict === 'none') return;
    const tally = read();
    tally.rounds++;
    if (game.verdict === 'right') tally.right++;
    if (game.verdict === 'bluffer') {
      tally.bluffs++;
      tally.fooled += game.fooled;
    }
    localStorage.yuleTally = JSON.stringify(tally);
  }, [phase]);
}

const read = () => ({ rounds: 0, right: 0, bluffs: 0, fooled: 0, ...JSON.parse(localStorage.yuleTally || '{}') });

const plural = (count, word) => `${count} ${word}${count === 1 ? '' : 's'}`;

// The award is for whatever stands out most.
function award(place, last, tally, nudges) {
  if (place === 1) return 'Champion of Christmas';
  if (tally.fooled >= 2 && tally.fooled >= tally.right) return 'Master of Lies';
  if (tally.right >= 2) return 'Human Lie Detector';
  if (nudges >= 3) return 'Most Nudged at the Table';
  if (last) return 'Keeper of the Wooden Spoon';
  return 'Mostly Honest Guest';
}

// The tree as a still picture. The page's stylesheet doesn't go with it, so the name tags get
// their lettering here, and the circling toys are put where they look good and shown once.
async function treePicture(svg, width, height) {
  const copy = svg.cloneNode(true);
  copy.setAttribute('xmlns', 'http://www.w3.org/2000/svg');
  copy.setAttribute('width', width);
  copy.setAttribute('height', height);
  copy.querySelectorAll('.behind').forEach(far => far.remove());
  const places = [-118, 112];
  copy.querySelectorAll('.infront .orbit').forEach((toy, index) => toy.setAttribute('transform', `translate(${places[index % places.length]})`));
  const style = document.createElementNS('http://www.w3.org/2000/svg', 'style');
  style.textContent = '.tag{font:700 8.5px sans-serif;text-anchor:middle;fill:#3a2413}';
  copy.prepend(style);
  const image = new Image();
  image.src = `data:image/svg+xml;charset=utf-8,${encodeURIComponent(new XMLSerializer().serializeToString(copy))}`;
  await image.decode();
  return image;
}

// The scores are the engine's leaderboard, which has a row for each seat.
const points = game => game.leaderboard.board.find(row => row.who === game.you)?.points;

async function draw(svg, game) {
  const scores = game.leaderboard.board.map(row => row.points);
  const mine = points(game);
  const place = 1 + scores.filter(other => other > mine).length;
  const last = scores.every(other => other >= mine) && scores.some(other => other > mine);
  const tally = read();
  const serif = '"Iowan Old Style", "Palatino Linotype", Palatino, Georgia, serif';

  const canvas = document.createElement('canvas');
  canvas.width = 1080;
  canvas.height = 1920;
  const pen = canvas.getContext('2d');
  const wash = pen.createRadialGradient(540, 200, 0, 540, 200, 1700);
  wash.addColorStop(0, '#12382a');
  wash.addColorStop(1, '#07170f');
  pen.fillStyle = wash;
  pen.fillRect(0, 0, 1080, 1920);
  pen.textAlign = 'center';

  pen.fillStyle = '#fbbf24';
  pen.font = `600 84px ${serif}`;
  pen.fillText('Would I Lie to Yule?', 540, 128);

  // The tree, in a frame with rounded corners.
  const [x, y, width, height] = [150, 180, 780, 1170];
  pen.save();
  pen.beginPath();
  pen.roundRect(x, y, width, height, 36);
  pen.clip();
  pen.drawImage(await treePicture(svg, width, height), x, y, width, height);
  pen.restore();
  pen.strokeStyle = '#fbbf24';
  pen.lineWidth = 4;
  pen.beginPath();
  pen.roundRect(x, y, width, height, 36);
  pen.stroke();

  pen.fillStyle = '#eef5ef';
  pen.font = `600 110px ${serif}`;
  pen.fillText(game.name, 540, 1490, 1000);
  pen.fillStyle = '#fbbf24';
  pen.font = `italic 600 62px ${serif}`;
  pen.fillText(award(place, last, tally, game.nudge), 540, 1580, 1000);

  pen.fillStyle = '#9db3a4';
  pen.font = '44px system-ui, sans-serif';
  const ordinal = ['', '1st', '2nd', '3rd'][place] || `${place}th`;
  pen.fillText(`${ordinal} of ${scores.length} with ${plural(mine, 'point')}`, 540, 1672);
  const deeds = [
    tally.right && `spotted ${plural(tally.right, 'bluff')}`,
    tally.fooled && `fooled ${plural(tally.fooled, 'friend')}`,
    game.nudge && `nudged ${plural(game.nudge, 'time')}`,
  ].filter(Boolean);
  if (deeds.length) pen.fillText(deeds.join(' · '), 540, 1736, 1000);

  pen.fillStyle = '#eef5ef';
  pen.font = `40px ${serif}`;
  const footer = [`Christmas ${new Date().getFullYear()}`, import.meta.env.VITE_GREETING].filter(Boolean);
  pen.fillText(footer.join(' · '), 540, 1850, 1000);
  return canvas.toDataURL('image/png');
}

export default function Keepsake({ now: game }) {
  const tree = useRef(null);
  const [picture, setPicture] = useState(null);
  const [failed, setFailed] = useState(false);
  if (game.you < 0 || points(game) === undefined) return null;
  const make = async () => {
    try {
      setPicture(await draw(tree.current.querySelector('svg'), game));
    } catch {
      setFailed(true);
    }
  };
  return (
    <section className="card keepsake">
      <div ref={tree} hidden>
        <Tree names={game.table} still />
      </div>
      {picture ? (
        <>
          <img src={picture} alt={`A keepsake picture for ${game.name}`} />
          <p className="note">Press and hold the picture to save it to your photos.</p>
          <a className="button second" href={picture} download="would-i-lie-to-yule.png">
            Or download it
          </a>
        </>
      ) : failed ? (
        <p className="note">This phone couldn&rsquo;t draw the picture. A screenshot of the scores will have to do.</p>
      ) : (
        <button type="button" className="button" onClick={make}>
          Make my keepsake picture
        </button>
      )}
    </section>
  );
}
