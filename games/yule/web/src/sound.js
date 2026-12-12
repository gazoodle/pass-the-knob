// The noise a nudge makes, synthesised so that no sound file has to fit on the knob.
let context;

// Browsers only allow sound after a touch, so the first one anywhere on the page opens the door.
export function unlock() {
  try {
    context ||= new (window.AudioContext || window.webkitAudioContext)();
    context.resume();
    // An iPhone otherwise obeys its silent switch, which would spoil the nudge.
    if (navigator.audioSession) navigator.audioSession.type = 'playback';
  } catch {
    // No sound on this phone. The nudge still shows and buzzes.
  }
}

// The repertoire. Each is a sawtooth sliding from one pitch to another (Hz), its loudness chopped
// by a square wave that changes speed, through a muffling filter, in one or more bursts (seconds).
const noises = [
  { tone: [130, 42], flutter: [30, 13], muffle: 700, bursts: [0.8] }, // The classic.
  { tone: [320, 520], flutter: [55, 70], muffle: 1800, bursts: [0.28] }, // The squeaker.
  { tone: [70, 34], flutter: [18, 7], muffle: 450, bursts: [1.7] }, // The long rumbler.
  { tone: [150, 110], flutter: [38, 30], muffle: 900, bursts: [0.12, 0.1, 0.16, 0.45] }, // The stutterer.
  { tone: [95, 210], flutter: [22, 46], muffle: 1100, bursts: [0.55] }, // The question.
  { tone: [240, 60], flutter: [60, 9], muffle: 1300, bursts: [1.1] }, // The deflating balloon.
  { tone: [110, 80], flutter: [26, 20], muffle: 600, bursts: [0.2, 0.9] }, // The false start.
];
let next = Math.floor(Math.random() * noises.length);

function burst(noise, start, length) {
  const wobble = 0.85 + Math.random() * 0.3; // Never quite the same twice.
  const tone = context.createOscillator();
  tone.type = 'sawtooth';
  tone.frequency.setValueAtTime(noise.tone[0] * wobble, start);
  tone.frequency.exponentialRampToValueAtTime(noise.tone[1] * wobble, start + length);

  const flutter = context.createOscillator();
  flutter.type = 'square';
  flutter.frequency.setValueAtTime(noise.flutter[0], start);
  flutter.frequency.linearRampToValueAtTime(noise.flutter[1], start + length);
  const depth = context.createGain();
  depth.gain.value = 0.45;

  const muffle = context.createBiquadFilter();
  muffle.type = 'lowpass';
  muffle.frequency.value = noise.muffle;

  const loudness = context.createGain();
  loudness.gain.setValueAtTime(0.0001, start);
  loudness.gain.linearRampToValueAtTime(0.5, start + 0.02);
  loudness.gain.exponentialRampToValueAtTime(0.01, start + length);

  flutter.connect(depth).connect(loudness.gain);
  tone.connect(muffle).connect(loudness).connect(context.destination);
  tone.start(start);
  flutter.start(start);
  tone.stop(start + length);
  flutter.stop(start + length);
}

// A different noise each time, working through the repertoire.
export function raspberry() {
  navigator.vibrate?.([120, 60, 200]);
  if (!context) return;
  const noise = noises[next++ % noises.length];
  let start = context.currentTime;
  for (const length of noise.bursts) {
    burst(noise, start, length);
    start += length + 0.07;
  }
}

// A short tune: [pitch in Hz, seconds] for each note. A note given as [from, to] slides.
function tune(notes, wave, loud = 0.25) {
  if (!context) return;
  let start = context.currentTime;
  for (const [pitch, length] of notes) {
    const [from, to] = [pitch].flat();
    const tone = context.createOscillator();
    tone.type = wave;
    tone.frequency.setValueAtTime(from, start);
    if (to) tone.frequency.linearRampToValueAtTime(to, start + length);
    const loudness = context.createGain();
    loudness.gain.setValueAtTime(loud, start);
    loudness.gain.exponentialRampToValueAtTime(0.01, start + length);
    tone.connect(loudness).connect(context.destination);
    tone.start(start);
    tone.stop(start + length);
    start += length;
  }
}

// Ta-da, for getting it right or fooling someone.
export const fanfare = () => tune([[523, 0.12], [659, 0.12], [784, 0.12], [1047, 0.5]], 'triangle');
// Wah, wah, wah, waaah, for getting it wrong or fooling nobody.
export const trombone = () => tune([[233, 0.35], [220, 0.35], [208, 0.35], [[196, 175], 1.1]], 'sawtooth', 0.18);
// It's your turn to speak.
export function ding() {
  navigator.vibrate?.(200);
  tune([[880, 0.15], [1319, 0.4]], 'sine');
}
