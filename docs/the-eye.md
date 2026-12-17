# The Eye and other things that live in the dial

*16 December 2026 · Design notes for Pass the Knob · Open for discussion*

The Knob has been sitting on the coffee table for ten minutes. Its eyelid has drooped
shut. Someone joins from a phone. The eye snaps open, looks sharply to one side, waits
a beat, then slowly looks back at you.

That's the ambition. Give the Knob a life of its own, even between games.

## The Eye

Let the real metal rim be the socket. Fill the glass with one enormous eye. Put a
pinpoint reflection on the curved surface and let the iris move beneath it. The first
thing to get right is how it looks when it's doing almost nothing.

| What happens | What the eye does |
| --- | --- |
| Nobody touches it | Fixes on something, makes tiny corrections, then glances elsewhere. The pupil breathes a little. Blinks come at irregular intervals. |
| A finger lands on the glass | Flinches shut with one short haptic thump. Opens cautiously to see if the finger has gone. |
| A finger moves across the glass | Follows the fingertip as far as the edge of the socket. |
| Someone turns the dial | Looks in the direction of the turn. Holds the glance briefly after the hand stops. |
| Someone gives it a really good spin | Gets dizzy, overshoots, then makes a visible effort to focus. |
| The room goes quiet | Blinks get longer. The lid droops, fights sleep once, then gives in. Occasionally it cracks open for a suspicious peek. |

The direction of a glance can be a piece of acting. A phone joining tells us
*when* to look up. We don't know where the person is sitting.

### Who's in there?

| Character | Look and manner |
| --- | --- |
| The Watcher | A disconcertingly realistic human eye. Holds eye contact a fraction too long. |
| Smaug | A molten gold dragon eye with a slit pupil. Embers stir beneath the scales as it wakes. |
| The Machine | Focus rings and a mechanical aperture in Cold Forged blue. A second, smaller adjustment gets the focus just right. |
| The Beast | Bloodshot whites, a huge pupil and a sudden stare. Best saved for willing company. |
| The Cat | Green iris, narrow pupil. Stalks a moving fingertip, then pounces. |
| The Void | A spiral galaxy deep in the iris. Stars disappear into the pupil. |

## Little worlds under glass

The best test of a screensaver is whether someone seeing it across the table wants
to reach over and turn it. Each world should have a satisfying answer to that turn.

| World | Left alone | Give it a twist |
| --- | --- | --- |
| Event Horizon | A bright disc of matter bends around a black hole. | Speed up the orbit and let it coast back down. |
| The Reactor | Blue energy pulses behind a metal containment ring. | Wind up the power until the housing starts to tremble. |
| Porthole | Fish drift through shafts of sunlight. | Descend into the dark or rise towards the surface. |
| The Vault | Brass gears mesh behind a watchmaker's glass. | Drive the whole mechanism forwards or backwards. |
| Plasma | Electrical tendrils lick the inside of the glass. | Wind them into a spiral. A fingertip draws them together. |
| The Observatory | Daylight creeps across a slowly turning Earth. | Spin the planet and watch the city lights come round. |
| Lava Lamp | Luminous blobs rise, merge and separate. | Stir the liquid and watch it settle. |
| The Forge | The last embers of Cold Forged cool in the dark. | Stoke the metal back to white heat and throw sparks. |
| Radar | A green sweep leaves fading echoes. | Take control of the sweep and investigate a contact. |
| Snow Globe | Snow falls on a tiny winter village. | Whip up a blizzard. The lights come back into view as it clears. |

## Let the table in on the joke

Use the moments people already spend waiting. Keep the game, its timers and anything
someone needs to read or scan in view whenever they matter.

- **Someone joins or leaves.** Wake with a start on arrival. Give a departing player
  a long, disappointed look.
- **One answer still missing.** Glance sideways, wait, then roll the eye. Everyone
  at the table already knows who it is.
- **Everyone ready.** The reactor reaches full power just as the round starts.
- **A win.** Give the winner three seconds of spectacle. For a spectacular loss,
  send one lonely tumbleweed across the dial.
- **Low battery.** The eye struggles to stay awake. Keep the actual battery warning clear.
- **An update.** A tiny mechanism takes itself apart and reassembles in step with
  real progress. If the update fails, make the reason easy to read.

## Twiddle

[Visit the workshop](twiddle/README.md) for the story, concept art and
[playable browser prototype](twiddle/index.html).

A collection of toys to open on the Knob. No phones, no points, just something
satisfying to do with your hands. Occasionally irritating, too.

### Casa Mia’s Bakelite meter

Bring over the 1950s moving-coil meter from Casa Mia. Start with its original
artwork and motion in `integration/cards/src/dash-bored/console/bakelite/kit.ts`.
Keep the black case, the amber light spilling onto the rim, the pivot hidden
behind the face and especially that little waver of the needle.

One idea to try is to measure **twiddles per minute**. Turn either way to build
up a reading. Spin hard enough and feel the needle knock against the end stop.
Stop and watch it fall back. Tap the glass to unstick a reluctant needle.
The trick is seeing how long you can hold it dead on a mark.

### More things to fiddle with

- **Combination safe.** Feel each tumbler click. Find the secret combination by touch.
- **Roulette wheel.** Give it a flick and watch the ball and wheel lose speed separately.
- **Newton's cradle.** Lift an end ball with the dial and let it go.
- **Vinyl record.** Catch a spinning record, scratch it back and forth, then release it.
- **Spirit level.** Tilt a simulated surface with the dial and coax the bubble into the centre.
- **Magic 8 Ball.** Ask a question, spin and receive some deeply questionable advice.
- **Hypnotic spiral.** Wind it up until you have to look away.
- **The Red Button.** A beautiful illuminated button marked *DO NOT PRESS*. Each press
  makes the consequences more absurd.

## Did you see that?

Rare enough for two people to disagree about whether it happened. No announcement,
no achievement, no explanation.

- A tiny hand wipes condensation off the inside of the glass.
- Something far too large swims past the porthole.
- A fly lands on the glass. The eye follows it.
- The reactor develops a small fault and quietly repairs itself.
- The Watcher looks straight out, winks and carries on.
- A tiny maintenance engineer appears with a cloth and polishes the inside of the dial.

## What Cold Forged gives us

The 360 × 360 dial already plays 84 frames from the SD card, puts the live welcome
inside the O and reacts to the first physical twist. The knob played the film in
4.935 seconds with the duration set to 4900 ms. The build left 59% of the app
partition free. That's a useful starting point for the next experiment.

| Technique | Where it earns its keep |
| --- | --- |
| Pre-rendered film | A short reveal, a complicated mechanical sequence or a passing sea monster. |
| Layered artwork | Move the iris behind the eyelids, change the pupil and keep the reflection on the glass. |
| Live drawing | Let sparks, orbiting particles, glints and momentum respond immediately to the hand. |

Keep artwork and timing on the card where possible. A new look using behaviour the
firmware already understands could arrive as a data upload. New behaviour may still
need firmware. Start with one eye and see what the second effect can reuse.

The current examples are [the film renderer](../tools/ignition), [the dial playback
and zoom](../os/main/ignition.cpp) and [the console pack builder](../tools/pack).
The [handover](../HANDOVER.md) records how to replace the boot film.

## First experiment

1. **The Eye.** Try one convincing resting eye, an irregular blink and a glance
   driven by a turn. Put it on the real knob on a table. See whether someone
   reaches for it unprompted and whether the blink still feels spontaneous after
   five minutes. Then try the flinch and the haptic tick together.
2. **Event Horizon.** Try continuous motion. Does a spin feel connected to the
   hand, and can the display keep up while phones join?
3. **The Reactor.** Try a table event. Bring it up to full power as the last person
   answers and see whether it adds to the moment or gets in the way.

The dial currently dims after two minutes of inactivity. Try a longer show on USB
and a short appearance before dimming on battery. Measure both alongside the
[battery work](../BACKLOG.md#before-a-knob-leaves-the-house). A sleeping eyelid
alone saves very little if the backlight and processors are still running.

## Next conversation on the Mac

- What was in the original Eye idea? Add those details here before settling on
  a character. The Watcher and The Machine would give very different first impressions.
- Does the Eye belong to the Knob throughout the evening, or is it one of several
  worlds the host chooses?
- When someone turns an idle Knob, should the first turn play with the scene or
  take them straight back to the table? Try both. A player should always know
  how to get back, and a wake gesture should never operate a hidden control.
- Where may a scene appear during play? Which moments must always be left alone?
