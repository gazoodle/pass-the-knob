// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

import { useContext, useEffect, useRef, useState } from 'react';
import { Table } from 'kit';
import Train from './Train.jsx';
import room from './christmas-room.webp?inline';
import santa from './christmas-sleigh.webp?inline';

const CX = 180;

// The live glints follow the bulbs in the room illustration.
const lights = [
  [167, 110], [192, 110], [180, 122], [151, 137], [199, 140],
  [151, 151], [187, 163], [215, 161], [130, 178], [166, 189],
  [230, 204], [128, 200], [116, 211], [235, 222], [256, 227],
  [113, 240], [178, 234], [101, 256], [129, 267], [225, 262],
  [252, 272], [277, 271], [162, 290], [176, 311], [260, 286],
  [125, 306], [272, 299], [306, 322], [93, 338], [165, 339],
  [51, 339], [127, 350], [220, 337], [302, 361], [323, 357],
];
const baubleColours = ['#d2473a', '#e0a526', '#3d8bd9', '#b04fc4', '#2fae8f', '#e0603a', '#d94f86', '#5a6fe0', '#c9a227', '#3fb0c4', '#a13d3d', '#7a9f2f'];
// A bauble for each of the engine's twelve seats.
const baubleAt = [
  [180, 116], [147, 165], [211, 169], [120, 225], [180, 215], [238, 230],
  [85, 330], [130, 292], [177, 335], [215, 295], [273, 332], [180, 270],
];

function Bauble({ x, y, colour, name }) {
  if (!name) {
    // Nobody's yet: a plain glass ball.
    return (
      <g transform={`translate(${x},${y})`} opacity=".72">
        <path d="M0,-11 v5" stroke="#a78e64" />
        <rect x="-2" y="-7" width="4" height="3" rx="1" fill="#c0944c" />
        <circle r="5.5" fill={colour} />
        <circle r="5.5" fill="url(#shade)" />
        <ellipse cx="-1.7" cy="-2" rx="1.8" ry="1.1" fill="#fff4d4" opacity=".74" />
      </g>
    );
  }
  const label = name.length > 9 ? `${name.slice(0, 8)}…` : name;
  const width = label.length * 5 + 10;
  return (
    <g transform={`translate(${x},${y})`}>
      <g className="pop">
        <g className="ornament" style={{ animationDelay: `${-(x % 19) / 5}s` }}>
          <path d="M0,-19 v5" stroke="#e9d9a8" />
          <rect x="-3" y="-15" width="6" height="4" rx="1" fill="#e0b84a" />
          <circle r="12" fill={colour} />
          <path d="M-11.5,-3 Q0,3 11.5,-3" fill="none" stroke="#fff" strokeOpacity=".45" strokeWidth="1.6" />
          <circle r="12" fill="url(#shade)" />
          <ellipse cx="-4.5" cy="-5" rx="3.6" ry="2.4" fill="#fff" opacity=".75" />
        </g>
        <rect x={-width / 2} y="14" width={width} height="12" rx="6" fill="#fff6dc" stroke="#7a5c1e" strokeWidth=".6" />
        <text y="23" className="tag">
          {label}
        </text>
      </g>
    </g>
  );
}

function Eyes({ x, y, beat }) {
  return (
    <g transform={`translate(${x},${y})`}>
      <ellipse rx="14" ry="9" fill="#09160b" opacity=".58" />
      <g className="blink" style={{ animationDuration: `${beat}s` }}>
        <g className="look" style={{ animationDuration: `${beat * 1.7}s` }}>
          <ellipse cx="-5" rx="3.6" ry="4.2" fill="#ffe680" />
          <ellipse cx="5" rx="3.6" ry="4.2" fill="#ffe680" />
          <circle cx="-5" r="1.7" />
          <circle cx="5" r="1.7" />
        </g>
      </g>
    </g>
  );
}

// Something circling the tree. It is drawn twice, in front of the tree and (smaller, facing the
// other way) behind it, and each copy shows for the half of the lap it is on that side.
function Flyer({ y, reach, lap, delay = 0, back, children }) {
  const style = { '--reach': `${reach}px`, animationDuration: `${lap}s`, animationDelay: `${-delay}s` };
  return (
    <g transform={`translate(${CX},${y})`}>
      <g className={back ? 'lap behind' : 'lap infront'} style={style}>
        <g className="orbit" style={style}>
          <g className="bob">
            <g transform={back ? 'scale(-.7,.7)' : undefined}>{children}</g>
          </g>
        </g>
      </g>
    </g>
  );
}

const plane = (
  <g>
    <ellipse rx="17" ry="6" fill="#d2473a" />
    <path d="M-15,-1 l-9,-9 h7 l7,8 Z" fill="#b53a2f" />
    <rect x="-7" y="-11" width="16" height="4" rx="2" fill="#f1d98d" />
    <rect x="-7" y="5" width="16" height="4" rx="2" fill="#f1d98d" />
    <path d="M-3,-8 v14 M6,-8 v14" stroke="#7a5c1e" />
    <circle cx="3" cy="-1" r="3.4" fill="#fce9c8" />
    <path d="M0,-3 q3,-4 6,0" fill="#7a5c1e" />
    <ellipse className="prop" cx="18" rx="1.6" ry="10" fill="#fff" opacity=".7" />
  </g>
);
const rocket = (
  <g>
    <path className="flame" d="M-14,0 l-14,-5 l5,5 l-5,5 Z" fill="#ffb347" />
    <path d="M-14,-6 h18 q12,2 16,6 q-4,4 -16,6 h-18 Z" fill="#e9eef2" />
    <path d="M4,-6 q12,2 16,6 q-4,4 -16,6 Z" fill="#d2473a" />
    <path d="M-14,-6 l-8,-7 h9 l6,7 Z M-14,6 l-8,7 h9 l6,-7 Z" fill="#3d8bd9" />
    <circle cx="-2" r="3.2" fill="#5ac8ff" stroke="#456" />
  </g>
);
const sleigh = (
  <g>
    {[0, 1, 2, 3, 4].map(i => (
      <circle key={i} className="sleigh-spark" cx={-40 - i * 3} cy={5 + i % 3 * 2}
        r={1.2 - i * .13} fill="#ffe8a0" style={{ animationDelay: `${-i * .27}s` }} />
    ))}
    <image href={santa} x="-48" y="-19" width="96" height="32" />
    <circle cx="46" cy="-11" r="5" fill="url(#glow)" />
  </g>
);
export default function Tree({ names, still = false }) {
  // Tap to look closer: the scene more than doubles and scrolls, centred on where it was tapped.
  // A big screen has no "look closer", which wants a finger.
  const big = useContext(Table).display;
  const frame = useRef(null);
  const [zoom, setZoom] = useState(null);
  useEffect(() => {
    const box = frame.current;
    if (!zoom) return;
    box.scrollLeft = zoom.x * box.scrollWidth - box.clientWidth / 2;
    box.scrollTop = zoom.y * box.scrollHeight - box.clientHeight / 2;
  }, [zoom]);
  const tap = event => {
    if (zoom) return setZoom(null);
    const box = event.currentTarget.getBoundingClientRect();
    setZoom({ x: (event.clientX - box.left) / box.width, y: (event.clientY - box.top) / box.height });
  };

  const flyers = back => (
    <>
      <Flyer y={118} reach={150} lap={15} delay={6} back={back}>
        {sleigh}
      </Flyer>
      <Flyer y={232} reach={168} lap={9} back={back}>
        {plane}
      </Flyer>
    </>
  );

  return (
    <>
    <div className={`scene ${zoom ? 'zoomed' : ''}`} ref={frame}>
      <svg className="tree" viewBox="0 0 360 540" onClick={big ? undefined : tap} role="img" aria-label={`A Christmas tree with ${names.length} named baubles and a toy train`}>
        <defs>
          <radialGradient id="shade" cx=".35" cy=".3" r=".8">
            <stop offset=".5" stopColor="#000" stopOpacity="0" />
            <stop offset="1" stopColor="#000" stopOpacity=".45" />
          </radialGradient>
          <linearGradient id="side" x1="0" x2="1">
            <stop offset="0" stopColor="#fff" stopOpacity=".18" />
            <stop offset="1" stopColor="#000" stopOpacity=".28" />
          </linearGradient>
          <radialGradient id="glow">
            <stop offset="0" stopColor="#ffe9a0" stopOpacity=".9" />
            <stop offset="1" stopColor="#ffe9a0" stopOpacity="0" />
          </radialGradient>
          <linearGradient id="star-metal" x1="0" y1="0" x2=".85" y2="1">
            <stop stopColor="#fffde3" />
            <stop offset=".43" stopColor="#f8d774" />
            <stop offset="1" stopColor="#a7530f" />
          </linearGradient>
          <clipPath id="pane">
            <path d="M23 67 L49 69 V104 L23 99 Z M54 69 L86 75 V111 L54 105 Z M23 106 L49 111 V147 L23 142 Z M54 112 L87 119 V154 L54 148 Z M54 155 L88 162 V199 L54 195 Z" />
          </clipPath>
          <mask id="behind-fir" maskUnits="userSpaceOnUse" x="0" y="0" width="360" height="540">
            <rect width="360" height="540" fill="#fff" />
            <path d="M180 73 Q173 104 141 142 L151 143 Q116 173 109 197 L112 197 Q83 219 81 239 L88 240 Q65 257 57 282 L65 282 Q47 306 35 331 L44 331 L23 349 Q53 376 127 375 L141 400 Q178 418 221 397 L231 372 Q302 389 340 350 L306 328 L325 325 Q309 305 285 283 L297 283 Q275 255 254 236 L269 236 Q246 215 232 198 L254 197 Q224 178 218 159 L234 159 Q200 134 192 119 L200 118 Z" />
          </mask>
        </defs>

        <image href={room} width="360" height="540" />
        <g opacity=".44">
          <circle className="halo" cx="33" cy="190" r="25" fill="url(#glow)" />
          <circle className="halo" cx="327" cy="169" r="20" fill="url(#glow)" />
        </g>

        <g clipPath="url(#pane)">
          {/* A green grump in a stolen hat, having a look at what he's missing. */}
          <g transform="translate(72,192)">
            <g className="grump">
              <path d="M-13,30 V2 q0,-15 13,-15 q13,0 13,15 V30 Z" fill="#7fbf3f" />
              <path d="M-13,2 q-3,-3 -1,-7 M13,2 q3,-3 1,-7 M-4,-12 q4,-5 8,0" stroke="#5c9a2a" strokeWidth="1.4" fill="none" strokeLinecap="round" />
              <path d="M-13,-8 q13,-9 26,0 q-4,-22 -20,-26 q-9,10 -6,26 Z" fill="#d2473a" />
              <rect x="-15" y="-10" width="30" height="5" rx="2.5" fill="#fff" />
              <circle cx="-8" cy="-34" r="3.4" fill="#fff" />
              <path d="M-9,0 l7,3 M9,0 l-7,3" stroke="#2f5c12" strokeWidth="1.6" strokeLinecap="round" />
              <ellipse cx="-5" cy="5" rx="3" ry="2.4" fill="#ffe680" />
              <ellipse cx="5" cy="5" rx="3" ry="2.4" fill="#ffe680" />
              <circle cx="-4.4" cy="5.3" r="1.1" fill="#b3201a" />
              <circle cx="5.6" cy="5.3" r="1.1" fill="#b3201a" />
              <path d="M-8,13 q8,6 16,-1 q1,-2 3,-1" stroke="#2f5c12" strokeWidth="1.4" fill="none" strokeLinecap="round" />
            </g>
          </g>
          {Array.from({ length: 18 }, (_, i) => (
            <circle key={i} className="flake" cx={23 + ((i * 29) % 66)} cy="65" r={0.5 + (i % 3) * 0.35} fill="#fff" style={{ animationDuration: `${4 + (i % 5)}s`, animationDelay: `${-i * 0.9}s` }} />
          ))}
        </g>
        {/* An elf on the window sill, swinging his legs and waving. */}
        <g transform="translate(94,211) scale(.78)">
          {[-4, 4].map((x, i) => (
            <g key={x} className="swing" style={{ animationDelay: `${-i * 0.6}s` }}>
              <path d={`M${x},0 v13`} stroke="#fff" strokeWidth="3.6" />
              <path d={`M${x},0 v13`} stroke="#d2473a" strokeWidth="3.6" strokeDasharray="2.4 2.4" />
              <path d={`M${x - 2},13 h4 q5,0 6,-3 q1,5 -4,6 h-6 Z`} fill="#1f7a55" />
            </g>
          ))}
          <path d="M-7,-11 l-5,8" stroke="#2fae8f" strokeWidth="3.4" strokeLinecap="round" />
          <circle cx="-12.5" cy="-2.5" r="2" fill="#fce9c8" />
          <g className="wave">
            <path d="M7,-12 l7,-9" stroke="#2fae8f" strokeWidth="3.4" strokeLinecap="round" />
            <circle cx="14.5" cy="-22" r="2.2" fill="#fce9c8" />
          </g>
          <rect x="-7.5" y="-16" width="15" height="17" rx="4.5" fill="#2fae8f" />
          <path d="M-7.5,-5 h15" stroke="#222" strokeWidth="2.2" />
          <rect x="-2" y="-6.6" width="4" height="3.2" fill="#e0b84a" />
          <path d="M-7,-15 l3.5,4 l3.5,-4 l3.5,4 l3.5,-4" fill="none" stroke="#d2473a" strokeWidth="2" strokeLinejoin="round" />
          <path d="M-6.5,-23 l-6,-4 l5,7 Z M6.5,-23 l6,-4 l-5,7 Z" fill="#fce9c8" />
          <circle cy="-23" r="7" fill="#fce9c8" />
          <circle cx="-2.6" cy="-24" r=".9" />
          <circle cx="2.6" cy="-24" r=".9" />
          <circle cx="-4.4" cy="-21.4" r="1.4" fill="#f3a6a0" />
          <circle cx="4.4" cy="-21.4" r="1.4" fill="#f3a6a0" />
          <path d="M-2.6,-20.6 q2.6,2.6 5.2,0" stroke="#7a3b2a" strokeWidth=".9" fill="none" strokeLinecap="round" />
          <path d="M-7.5,-27 q7.5,-5 15,0 L4,-45 q-1,-1 -2,0 Z" fill="#d2473a" />
          <rect x="-8.5" y="-29.5" width="17" height="4" rx="2" fill="#fff" />
          <circle cx="3" cy="-46" r="2.2" fill="#e0b84a" />
        </g>

        <Train still={still} />
        <g mask="url(#behind-fir)">
          {flyers(true)}
        </g>

        {lights.map(([x, y], i) => (
          <g className="lamp" key={i} style={{ animationDelay: `${-(i * 17 % 37) / 10}s` }}>
            <circle cx={x} cy={y} r={i % 5 === 0 ? 10 : 6} fill="url(#glow)" />
            <circle cx={x} cy={y} r={i % 5 === 0 ? 1.35 : .8} fill="#fff4c3" />
          </g>
        ))}
        {[0, 1].map(layer => (
          <g key={layer} opacity={layer ? '.81' : '.42'}>
            {Array.from({ length: 12 }, (_, i) => (
              <circle key={i} className="mote" cx={12 + ((i * 59 + layer * 25) % 336)} cy={430 - (i * 37) % 330} r={layer ? 1.15 : .65} fill="#ffe2a0" style={{ animationDuration: `${5 + (i % 6)}s`, animationDelay: `${-i * .83}s` }} />
            ))}
          </g>
        ))}

        <Eyes x={213} y={152} beat={4.3} />
        <Eyes x={111} y={280} beat={5.9} />
        <Eyes x={244} y={362} beat={3.7} />

        {baubleAt.map(([x, y], seat) => (
          <Bauble key={`${seat}${names[seat] || ''}`} x={x} y={y} colour={baubleColours[seat]} name={names[seat]} />
        ))}

        <g transform="translate(179,71)">
          <circle className="halo" r="46" fill="url(#glow)" />
          <g className="rays" stroke="#ffe9a0" strokeWidth="1" strokeLinecap="round">
            {Array.from({ length: 8 }, (_, i) => (
              <path key={i} d={i % 2 ? 'M0,-25 v-7' : 'M0,-23 v-13'} transform={`rotate(${i * 45})`} />
            ))}
          </g>
          <path d="M0,-20 L5.2,-6.9 L19.5,-6.2 L8.4,3.3 L12.4,17 L0,9 L-12.4,17 L-8.4,3.3 L-19.5,-6.2 L-5.2,-6.9 Z" fill="url(#star-metal)" stroke="#ffe7a1" strokeWidth=".9" />
          <path d="M0,-20 V0 L19.5,-6.2 M0,0 L12.4,17 M0,0 L-12.4,17 M0,0 L-19.5,-6.2" fill="none" stroke="#fff4c4" strokeOpacity=".75" strokeWidth=".65" />
        </g>

        {/* A present on the near side of the tracks hides a pair of eyes. */}
        <g transform="translate(153,476)">
          <ellipse cx="24" cy="33" rx="27" ry="4" fill="#1b0a05" opacity=".6" />
          <rect width="46" height="34" rx="3" fill="#842333" />
          <rect width="46" height="34" rx="3" fill="url(#side)" />
          <rect x="19" width="8" height="34" fill="url(#star-metal)" />
          <path d="M3 4 L15 31 M10 4 L18 22 M31 4 L42 29 M38 4 L44 17" stroke="#efbc78" strokeOpacity=".28" />
          <rect x="1" y="-9" width="44" height="10" fill="#04100a" />
          <g className="peek">
            <ellipse cx="17" cy="-4" rx="3" ry="3.4" fill="#ffe680" />
            <ellipse cx="29" cy="-4" rx="3" ry="3.4" fill="#ffe680" />
            <circle cx="17" cy="-4" r="1.4" />
            <circle cx="29" cy="-4" r="1.4" />
          </g>
          <g className="lid">
            <rect x="-3" y="-10" width="52" height="11" rx="3" fill="#a13643" />
            <rect x="19" y="-10" width="8" height="11" fill="url(#star-metal)" />
            <path d="M23,-10 c-14,-14 -19,2 0,0 c14,-14 19,2 0,0" fill="url(#star-metal)" stroke="#0003" strokeWidth=".6" />
          </g>
        </g>

        {/* The rocket counts down on its pad on top of a present, goes up, and is put back. */}
        <path d="M25 443 h24 l-3 4 H28 Z" fill="#845e37" />
        <g transform="translate(37,425)">
          <g className="launch">
            <g className="shake">
              <g transform="rotate(-90)">{rocket}</g>
            </g>
          </g>
        </g>

        {/* The near side of each lap. */}
        {flyers(false)}
      </svg>
    </div>
    {!big && (
      <button className="button plain closer" type="button"
        onClick={() => setZoom(zoom ? null : { x: .5, y: .48 })}>
        {zoom ? 'Step back' : 'Look closer'}
      </button>
    )}
    </>
  );
}
