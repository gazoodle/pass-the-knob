// Casa Mia's moving-coil meter, from its dash-bored Bakelite kit (bakelite/kit.ts `meter`): a
// round black case and a lamp-lit face whose lower edge rises over the movement. The drawing
// is copied path for path. Only the scale differs: it counts people, so it has a long rung
// and a figure for each one, where the original always has five divisions.
const at = (r, deg) => {
  const a = ((deg - 90) * Math.PI) / 180;
  return [60 + r * Math.cos(a), 84 + r * Math.sin(a)];
};
const xy = (r, deg) => at(r, deg).map(n => n.toFixed(1)).join(',');

export default function Meter({ value, max, label }) {
  const hi = Math.max(max, 1);
  const swing = -50 + 100 * Math.min(1, Math.max(0, value / hi));
  const fine = Math.max(1, Math.round(50 / hi)); // Short rungs between people: about 50 in all, as the original.
  const every = hi > 6 ? 2 : 1;
  const rungs = Array.from({ length: hi * fine + 1 }, (_, i) => {
    const deg = -50 + (i * 100) / (hi * fine);
    return <path key={i} className="scale" d={`M${xy(36, deg)} L${xy(i % fine ? 40 : 43, deg)}`} />;
  });
  const figures = Array.from({ length: hi + 1 }, (_, i) => {
    if (i % every) return null;
    const [x, y] = at(48, -50 + (i * 100) / hi);
    return (
      <text key={i} x={x.toFixed(1)} y={(y + 2).toFixed(1)}>
        {i}
      </text>
    );
  });
  return (
    <svg className="meter" viewBox="0 0 120 120" role="img" aria-label={`${label}: ${value} of ${hi}`}>
      <defs>
        <radialGradient id="ebon" cx=".35" cy=".25" r=".9">
          <stop offset="0" stopColor="#3a3a3a" />
          <stop offset=".45" stopColor="#151515" />
          <stop offset="1" stopColor="#050505" />
        </radialGradient>
        <radialGradient id="lit" gradientUnits="userSpaceOnUse" cx="60" cy="18" r="88">
          <stop offset="0" stopColor="#fffbe6" />
          <stop offset=".22" stopColor="#fbe7ae" />
          <stop offset=".55" stopColor="#eec176" />
          <stop offset=".85" stopColor="#c58a3c" />
          <stop offset="1" stopColor="#8f5c1f" />
        </radialGradient>
        <radialGradient id="spot">
          <stop offset="0" stopColor="#fff" stopOpacity=".95" />
          <stop offset=".6" stopColor="#fff" stopOpacity="0" />
        </radialGradient>
        <path id="arch" d="M24.9,39.1 A57,57 0 0 1 95.1,39.1" />
      </defs>
      <circle cx="60" cy="60" r="59" fill="url(#ebon)" />
      <circle cx="60" cy="60" r="58" fill="none" stroke="#fff" strokeOpacity=".12" />
      <circle cx="60" cy="62" r="49" fill="none" stroke="#000" strokeWidth="2.5" />
      <circle cx="60" cy="62" r="50.5" fill="none" stroke="#ffb347" strokeOpacity=".28" strokeWidth="2" />
      <path fill="url(#lit)" d="M17,78 A46,46 0 1 1 103,78 Q100,92 86,92 C76,92 78,75 60,75 C42,75 44,92 34,92 Q20,92 17,78 Z" />
      <ellipse cx="60" cy="24" rx="24" ry="9" fill="url(#spot)" opacity=".55" />
      <path className="scale" d={`M${xy(36, -50)} A36,36 0 0 1 ${xy(36, 50)} M${xy(40, -50)} A40,40 0 0 1 ${xy(40, 50)}`} />
      {rungs}
      {figures}
      <text className="legend">
        <textPath href="#arch" startOffset="50%">
          {label}
        </textPath>
      </text>
      <text className="unit" x="60" y="66">
        No.
      </text>
      <text className="small" x="33" y="84">
        MOVING COIL
      </text>
      <text className="small" x="87" y="84">
        DASH-BORED
      </text>
      <g className="needle" style={{ transform: `rotate(${swing.toFixed(1)}deg)` }}>
        <g className="waver">
          <path d="M60,84 V51" stroke="#b4b1a4" strokeWidth=".8" />
          <path d="M60,51 V42" stroke="#111" strokeWidth=".8" strokeLinecap="round" />
          <circle cx="60" cy="50" r="1.5" fill="#111" />
        </g>
      </g>
      <path d="M17,78 A46,46 0 1 1 103,78" fill="none" stroke="#000" strokeOpacity=".3" strokeWidth="2.4" />
      <path d="M26,44 A40,40 0 0 1 58,20" fill="none" stroke="#fff" strokeOpacity=".16" strokeWidth="2.5" strokeLinecap="round" />
      <path d="M17,79 Q20,93 34,93 C45,93 43,76 60,76 C77,76 75,93 86,93 Q100,93 103,79 A46,46 0 0 1 17,79 Z" fill="url(#ebon)" />
      {/* The reading on the case is from ha-dial's prototype of this meter, not Casa Mia's. */}
      <text className="reading" x="60" y="90">
        {value} of {hi}
      </text>
      <circle cx="60" cy="103" r="4.5" fill="#1a1a1a" stroke="#000" />
      <path d="M56.5,102 l7,2" stroke="#000" strokeWidth="1.3" />
      <g fill="#161616" stroke="#000" strokeWidth=".6">
        <circle cx="60" cy="6" r="2.2" />
        <circle cx="13" cy="87" r="2.2" />
        <circle cx="107" cy="87" r="2.2" />
      </g>
    </svg>
  );
}
