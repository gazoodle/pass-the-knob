// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

import { useEffect, useRef } from 'react';
import sprite from './christmas-train.webp?inline';

const cx = 180;
const cy = 442;
const rx = 135;
const ry = 27;
const initialAngle = .22;
const lap = 14000;
const turn = Math.PI * 2;
const cars = [
  { start: 169, width: 131, offset: 0, wheels: [209, 235, 261], axle: 79, radius: 11, colour: '#8f3028' },
  { start: 87, width: 87, offset: 109, wheels: [113, 151], axle: 83, radius: 8, colour: '#294732' },
  { start: 0, width: 92, offset: 196, wheels: [27, 64], axle: 83, radius: 8, colour: '#792d2b' },
];

function onTrack(angle) {
  const across = Math.sin(angle);
  const depth = Math.cos(angle);
  return {
    x: cx + rx * across,
    y: cy + ry * depth,
    depth,
    across,
    scale: .30 + .055 * depth,
  };
}

function carPosition(angle) {
  const { x, y, depth, across, scale } = onTrack(angle);
  return `matrix(${depth * scale} ${-across * scale * ry / rx} 0 ${scale} ${x} ${y})`;
}

function carAngle(angle, car) {
  return angle - car.offset * onTrack(angle).scale / rx;
}

function Wheel({ x, y, radius }) {
  return (
    <g transform={`translate(${x} ${y})`}>
      <circle r={radius + .35} fill="#231410" stroke="#b38c56" strokeWidth="1.15" />
      <g className="train-wheel">
        <path d={`M${-radius + 1} 0 H${radius - 1}`} stroke="#e2af68" strokeWidth="1.45" />
        <path d={`M${-radius + 1} 0 H${radius - 1} M0 ${-radius + 1} V${radius - 1}`} stroke="#a63c35" strokeWidth="2.4" transform="rotate(45)" />
        <path d={`M0 ${-radius + 1} V${radius - 1}`} stroke="#c26a4d" strokeWidth="1.65" />
      </g>
      <circle r="2.6" fill="#e2af68" stroke="#51331d" strokeWidth=".75" />
    </g>
  );
}

export default function Train({ still }) {
  const train = useRef(null);

  useEffect(() => {
    if (still) return;
    const scene = train.current;
    const parts = scene.querySelectorAll('.train-car');
    const wheels = scene.querySelectorAll('.train-wheel');
    const steam = scene.querySelectorAll('.train-steam');
    const piston = scene.querySelector('.train-piston');
    const motion = matchMedia('(prefers-reduced-motion: reduce)');
    let frame;
    let visible = false;
    let elapsed = 0;
    let last;

    function draw(now) {
      elapsed += now - (last ?? now);
      last = now;
      const angle = initialAngle + elapsed / lap * turn;
      parts.forEach((part, i) => {
        const position = carAngle(angle, cars[i]);
        const { x, y, depth, across, scale } = onTrack(position);
        const [side, end] = part.children;
        side.setAttribute('transform', carPosition(position));
        part.setAttribute('mask', depth < 0 ? 'url(#behind-fir)' : 'none');
        end.setAttribute('transform', `translate(${x} ${y + Math.abs(across) * 5}) scale(${Math.abs(across) * scale} ${scale})`);
        end.setAttribute('opacity', Math.pow(Math.abs(across), 8));
      });
      const wheelAngle = elapsed * .91 % 360;
      wheels.forEach(wheel => wheel.setAttribute('transform', `rotate(${wheelAngle})`));
      const stroke = wheelAngle * Math.PI / 180;
      piston.setAttribute('transform', `translate(${2.6 * Math.cos(stroke)} ${2.6 * Math.sin(stroke)})`);
      steam.forEach((puff, i) => {
        const age = (elapsed / 1400 + i / steam.length) % 1;
        const { x, y, depth, scale } = onTrack(angle - age * 1400 / lap * turn);
        puff.setAttribute('cx', x + 29 * scale * depth - age * 7);
        puff.setAttribute('cy', y - 86 * scale - age * 20);
        puff.setAttribute('r', 1.75 + age * 6);
        puff.setAttribute('opacity', Math.sin(age * Math.PI) * .47);
        puff.setAttribute('mask', depth < 0 ? 'url(#behind-fir)' : 'none');
      });
      frame = requestAnimationFrame(draw);
    }

    function update() {
      cancelAnimationFrame(frame);
      last = undefined;
      if (visible && !motion.matches) frame = requestAnimationFrame(draw);
    }

    const observer = new IntersectionObserver(([entry]) => {
      visible = entry.isIntersecting;
      update();
    });
    observer.observe(scene.ownerSVGElement);
    motion.addEventListener('change', update);
    return () => {
      observer.disconnect();
      motion.removeEventListener('change', update);
      cancelAnimationFrame(frame);
    };
  }, [still]);

  return (
    <g ref={train} aria-hidden="true">
      <defs>
        <image id="train-sprite" href={sprite} width="300" height="100" />
        <radialGradient id="train-vapour">
          <stop stopColor="#f3e4cb" />
          <stop offset="1" stopColor="#f3e4cb" stopOpacity="0" />
        </radialGradient>
        {cars.map(({ start, width }) => (
          <clipPath key={start} id={`train-car-${start}`}>
            <rect x={start} width={width} height="100" />
          </clipPath>
        ))}
      </defs>
      <g fill="none">
        <ellipse cx={cx} cy={cy} rx={rx} ry={ry} stroke="#1f100a" strokeWidth="8" strokeDasharray="2.5 5.4" />
        <ellipse cx={cx} cy={cy} rx={rx + 3} ry={ry + 2} stroke="#25160e" strokeWidth="2.2" />
        <ellipse cx={cx} cy={cy} rx={rx - 3} ry={ry - 2} stroke="#25160e" strokeWidth="2.2" />
        <ellipse cx={cx} cy={cy} rx={rx + 3} ry={ry + 2} stroke="#c4a47c" strokeWidth=".7" />
        <ellipse cx={cx} cy={cy} rx={rx - 3} ry={ry - 2} stroke="#c4a47c" strokeWidth=".7" />
      </g>
      {[0, 1, 2, 3, 4].map(i => <circle key={i} className="train-steam" fill="url(#train-vapour)" opacity="0" />)}
      {cars.map((car, i) => {
        const { start, width, wheels, axle, radius, colour } = car;
        return (
          <g key={start} className="train-car">
            <g transform={carPosition(carAngle(initialAngle, car))}>
              <ellipse cy="1" rx={width * .44} ry="4.5" fill="#160b05" opacity=".68" />
              <g transform={`translate(${-start - width / 2} -92)`}>
                {i === 0 && <ellipse cx="306" cy="89" rx="52" ry="13" fill="url(#glow)" opacity=".31" />}
                <use href="#train-sprite" clipPath={`url(#train-car-${start})`} />
                {wheels.map(x => <Wheel key={x} x={x} y={axle} radius={radius} />)}
                {i === 0 && (
                  <>
                    <path className="train-piston" d="M209 80 H261" stroke="#d7aa61" strokeWidth="2.3" strokeLinecap="round" />
                    <circle cx="289" cy="37" r="20" fill="url(#glow)" opacity=".78" />
                  </>
                )}
              </g>
            </g>
            <g opacity="0">
              <path d="M-13 -9 V-63 Q0 -75 13 -63 V-9 Z" fill={colour} stroke="#684321" strokeWidth="2" />
              <rect x="-8" y="-58" width="16" height="20" rx="3" fill="#382017" stroke="#ba8a45" strokeWidth="2" />
              <rect x="-14" y="-17" width="28" height="9" rx="2" fill="#996235" />
            </g>
          </g>
        );
      })}
    </g>
  );
}
