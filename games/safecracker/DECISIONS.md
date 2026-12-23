# Safecracker: what has been decided

Built on 2026-12-22 (`game.h` is the rules, `main.cpp` the module). Its tests pass on this
computer and nobody has played it. The dial was first tried as a throwaway, `build/safe/main.cpp`,
which git ignores and which is on the development knob as "Safe test". `CLAUDE.md` has what
every game shares.

## The owner's (2026-12-22)

- **The knob is a safe's tumbler.** The owner's wish: twisting right to a click and then left
  "makes me feel like a safe breaker". A team works on it together, everyone gets a turn at
  the safe, and nobody is obliged to tell the truth about what they found.
- **It is called "Safecracker".** One ordinary word, with rules of our own, so other games of
  that name are no problem. The builder's "Honour Among Thieves" gave the twist away.
- **The grass is not dealt at the start.** Whoever opens the safe may take the loot in secret,
  close it again and say nothing, and the others play on not knowing it is empty. The owner
  thought a grass chosen up front "isn't quite right".
- **There are two kinds of safe, and nobody is told which they have:** one clicks at every
  number but the right one, and the other clicks only at the right one.
- **The clicks start weak and grow stronger after repeated failures**, so people don't get
  despondent.
- **A game may ask for any click the board has** (engine 2026.12.9-b8: faint, tick, firm, tap
  and buzz, where it was tick and tap). Why: "we need to not hamper our game developers".

## What the owner found on the knob (2026-12-22, the first dial, 40 numbers, tick strength)

- The missing click can be found, "after a couple of goes", but only by creeping along. The
  knob's own detent clicks whatever the motor does, so the right number is a weaker click and
  not a silent one.
- Someone beside the holder probably can't tell where they stopped.
- 40 numbers may be too many.

## The builder's, as built and not agreed

- Three wheels: right to the first number, left to the second, right to the third, and a tap
  tries the handle. Turning back sets a wheel where it stands, so an overshoot can't be
  corrected. Once a wheel is set wrong the later ones give nothing away. The wheels fall back
  when the handle is tried and when the knob changes hands.
- 30 numbers, and a turn of 25 seconds that starts on a tap, once the knob has been taken:
  long enough for one number and not three, so the table has to pass on what it found.
- The alarm goes after three times round the table, and never fewer than six turns.
- The clicks are tick, then firm, then tap, a third of the planned turns each, in place of
  growing with failures: the last turns are the ones where someone gets in. Faint is not
  used, because tick was already hard to find.
- Share or pocket is asked on the dial, with a twist that makes no click and a tap. A tap in
  the first 0.7 seconds does nothing, because the tap that tried the handle is often two.
  Someone who hasn't chosen when their time runs out has shared.
- A pocketed safe is shut and the turn goes on. Nothing a phone is told changes, and the
  clicks keep to the planned turns, so the theft can't be seen or felt. The alarm comes
  forward to once more round the table, so the futile play is short.
- The loot is missed when someone next opens the safe, who may be the thief, or when the
  alarm goes. The table agrees aloud and whoever holds the knob names one person on it, with
  two taps. Nobody votes on a phone, so someone with no phone has the same say.
- A shared safe is 10 points each and 20 for whoever opened it. A thief who is named gets
  nothing and everyone else 10. One who isn't gets the lot, 10 for each person and 10 more,
  and is named all the same. Three safes are a game, with medals.
- One person alone cracks three safes against the alarm, with nobody to steal from.
- The knob is passed by the engine's pass, so a twist on the way can't turn the dial.
- No fact clues on phones, and no looking things up: a phone on the knob's own Wi-Fi mostly
  has no internet. The owner's first thought had both.
- No practice round yet (`games/sdk/practice.h`).
