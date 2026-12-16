// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

// The game's own sounds, synthesised so that no sound file has to fit on the knob. A nudge's
// noise is the kit's (web/kit/Nudge.jsx).
let context;

// Browsers only allow sound after a touch, so the first one anywhere on the page opens the door.
export function unlock() {
  try {
    context ||= new (window.AudioContext || window.webkitAudioContext)();
    context.resume();
    // An iPhone otherwise obeys its silent switch, which would spoil the nudge.
    if (navigator.audioSession) navigator.audioSession.type = 'playback';
  } catch {
    // No sound on this phone.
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
