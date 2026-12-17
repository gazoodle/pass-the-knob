# Twiddle

## Spring a leak · 17 December

[Hardware measurements and live rendering notes](leak-rd.md) ·
[Compare LED positions](leak.html?lamps)

The selected SMD position is A, **(296, 149), 0°**, in 360 × 360 panel pixels.
It flashes red behind the wet glass and goes green when the last runoff drains.
The browser and integrated Steam Room use this position. The original
standalone film below still uses the placeholder.

### Steam Room in Knob OS

After the opening zoom, hold the centre still for half a second. Keep holding,
turn three deliberate clicks clockwise, three anticlockwise and three clockwise.
Each group gives a tick. Release after the third tick. On a marshal's phone
between games, tap the role sentence above the controls three times, then
tap **Spring a leak**. Both triggers use the same checks on the Knob.

Twist either way to wipe. Leave it alone for a hint at five seconds and
automatic wiping at twelve. Hold still for two seconds to exit early.
The effect captures the current LCD and runs outside gameplay. There is
no need to start the old game in the directory.

### Standalone hardware trial

In Games, tap **Spring a Leak**. Turn either way when the blade appears. After five
seconds without a turn the dial offers a hint. After twelve it completes the wipe.
Tap the restored Well House to replay. Hold to exit.

This SD pack plays 131 pre-rendered RGB565 frames. It tests the panel, SD playback,
haptics and physical interaction. The red and green lamp is drawn on the screen.
It does not measure live refraction or interrupt a game. There is no marshal trigger.

From the repo root, with Playwright WebKit installed for tools/playtest, run
`sh docs/twiddle/trial/pack` and `tools/push leak`. Set `WEBKIT` to the installed
WebKit launcher if needed. The host check uses the built pack and the engine objects.

```sh
sh -ec '. tools/host.sh; engine=$(engine_objects); c++ $flags docs/twiddle/trial/check.cpp $engine -o "$out/leak-test"; "$out/leak-test"'
```

### Browser simulation

Open [Trivia](leak.html) or [Colossal Cave](leak.html?cave=1) over HTTP. The two
360 × 360 captures are Trivia's King Midas question (`trivia-09-asking-1` from
`tools/screens`) and the Well House with “Take keys” selected in Colossal Cave.
The entire LCD swings around a pin outside the case. The droplets stay on the
glass and refract whatever passes beneath them. Both views use the Waveshare board.

Wait for the blade, then drag around the rim in either direction. A scroll wheel or
the left and right arrows work too. Pause halfway to watch the runoff. After the last
drop drains, the LCD swings back and settles. Replay or try the other game below
the glass. The [copper alternative](leak.html?copper) is still available.

For the hardware trial, compare the two views at full opening. No game pixels should
remain. Check the returning frame against the original, including the text and edge
markers. Measure frame times during the wet swing and the wipe before choosing
where the effect should run.

The blue artwork is an AI-cleaned study of the [Waveshare component photograph](https://www.waveshare.com/esp32-s3-knob-touch-lcd-1.8.htm)
with diagram labels removed. The copper board is fictional. The drain is a visual
effect. This is a browser study, with no changes to the game or device.

## The Inspector · 17 December

Open [the moving Eye](eye.html) over HTTP. Drag to guide its gaze, tap for a blink or
tap three times for the sideways look. The two resting poses come straight from the
centre column of the [workshop sheet](workshop.png). The browser uses 512 × 512 artwork
for this study. The spherical gaze and shutters are still browser experiments.

## Brass instruments · 17 December

Serve this directory over HTTP and open [The Locksmith](brass.html). Drag around the
brass scale and let go. The ruby stays put and the scale settles into one of 100
positions. The browser draws the 100 graduations and numbers together inside the fixed
collar. Tap to advance one position. The eventual reward for
getting the vault open is a slightly smaller safe.

[The Difference Engine](brass.html?engine) takes a tap to start or stop. Drag the
flywheel in a circle or swipe across the gears. The wheel coasts after a flick.
The offset crank, sliding piston and counter follow the shaft in both directions.

Both brass proofs start with 360 × 360 RGB565 plates. The browser draws the moving
parts on top at the same resolution. To rebuild the
two frames, run these commands from the repository root.

```sh
tools/art docs/twiddle/lock.png docs/twiddle/lock.rgb565
tools/art docs/twiddle/engine.png docs/twiddle/engine.rgb565
```

## Original workshop

*Gazoodle Instruments Ltd. · Service notes for the 1956 domestic twiddler*

> Turn it. Poke it. Leave it alone for a minute.  
> Someone inside has a job to do.

[Open the playable prototype](index.html) in a browser. It runs locally with no server.
The painting below sets the visual direction. The browser draws the moving parts from
scratch so we can judge the response of the needle, the weight of a lid and the timing
of a joke before making final artwork for the 360 × 360 display.

![Six workshop studies. A backlit meter runs hot, a curious turquoise eye grows suspicious and a brass finger turns off an ivory switch. Two tiny eyes peek out.](workshop.png)

## The night shift

Someone built a very fine instrument for measuring how much people fiddle with things.
Then they hired a very small caretaker to keep it at zero. You are making their job
almost impossible.

Let people discover that for themselves. The first time through, the meter is a perfectly
respectable piece of equipment. The second toy gives you the uncomfortable feeling that
you've attracted attention. By the third, someone is actively undoing your work.

There's no correct order, no score and nothing to unlock. A child should be able to hand
it to a grandparent with just four words. *Watch what happens now.*

## Take it for a spin

Choose **Twiddle** from Games. It works with just the Knob. Leave Cold Forged and
the idle screen alone. The mischief starts when someone deliberately chooses to play.

| On the Knob, proposed | In the browser |
| --- | --- |
| Turn to browse a shelf of working instruments. Tap to take one down. | Start on the meter. The three brass-labelled buttons jump straight to a toy. |
| Turn the ring either way. | Scroll over the dial, drag sideways, press an arrow key or use Left and Right. |
| Tap the glass. | Click the face, press Space or use Tap. |
| Hold still for half a second and release to put the toy back. | Same gesture, or Escape. Turn to browse and tap to play. |
| Keep holding for two seconds for the engine's existing stop screen. | The prototype explains the handoff. It doesn't run the game engine. |

On the device, show a short “Hold to change toy” hint on the shelf. While holding,
show the return symbol at half a second. Only act on release so a longer hold can
reach Stop without changing toys. No joke may delay an exit.

## No. 1 · The Twiddlometer

**Try it now.** Turn in either direction. Find the rhythm that keeps the needle on 60.
Give it a good spin until it jams against the stop. Tap the glass.

The original is Casa Mia's Bakelite moving-coil meter, in
`integration/cards/src/dash-bored/console/bakelite/kit.ts` in the sibling project.
Keep its fifty divisions over a hundred degrees, pale shaft, black pointer, hidden
pivot and the almost imperceptible waver. The lamp shines down onto the scale.
The dial's actual metal rim finishes the case.

| Beat | What you see | What you feel on hardware |
| --- | --- | --- |
| At rest | A warm lamp. The pointer barely trembles. | Nothing. Let the hand supply the first movement. |
| Winding up | Each detent adds energy. The needle lags, overshoots and settles. Reversing direction still counts as work. | The real detents. Avoid buzzing on every frame. |
| Flat out | The lamp goes orange. The pointer hits the red sector and sticks. | One distinct knock at the stop, once only. |
| The repair | Tap. The needle springs free. A fraction later a screw quietly turns itself tight. | One lighter answering tick. |

The browser uses a spring and a decaying input, with a guaranteed jam at full scale so
it's easy to try. TPM is a joke unit. Tune the effort on the real encoder. Once the
knock feels right, make the jam occasional. Save the loose screw and escaping steam
for a truly heroic effort.

## No. 2 · The Inspector

**Try it now.** Turn left, pause, then turn right. Tap three times. Stop touching it.
Watch the lid for eight seconds.

1. **Curiosity.** The iris follows the direction of travel, then slips back to centre.
   The reflection sits high on the glass. A tiny movement should be enough to notice.
2. **Objection.** One tap gets a blink. Three quick taps earn a long suspicious squint.
   The lid leaves just enough of a gap to check whether you've gone.
3. **Truce.** Give it a moment. The eye opens, glances away and gradually nods off.
   A gentle turn wakes it. It never bears a grudge.

For the next pass, try irregular blinks, a dizzy recovery after a frantic spin and a
tiny folded *DO NOT DISTURB* sign. Test whether a child reads the expression as sleepy
or cross. Soften it if it feels cross. No jump scares, realistic flesh or scary random
variants. This character can be funny without making anyone afraid to touch the glass.

## No. 3 · The Department of Off

**Try it now.** Tap the switch three times, waiting for it to return each time.
Then turn the dial to inspect the hatch.

| Attempt | Caretaker's response |
| --- | --- |
| First | A leisurely 1.1 seconds. The brass finger comes out, switches it off and retires. |
| Second | 0.65 seconds. Someone was waiting for you. |
| Third | 1.6 seconds. Perhaps you've won. Click. Two little eyes stay at the hatch for another two seconds. |

For the finished version, let a tiny hand first polish the switch before turning it
off. Very occasionally it should come out with a spanner, remove the switch entirely
and leave the spanner behind. Tap the spanner and the switch comes back. The ordinary
click is the punchline. Give the occasional elaborate gag room to be surprising.

## Further drawers in the workshop

| Toy | The first pleasure | The complication |
| --- | --- | --- |
| Volume | A heavy, silky turn up to ten. | Eleven fits. At fifty the numbers fall off. The caretaker sweeps them up. |
| Bubble Wrap | Pop a bubble with a crisp tick. Turn for a fresh strip. | The last bubble moves to the other side of the glass. |
| Safe | Find a combination by feeling for a faint second click. | The door opens onto a smaller safe. |
| Red Button | Chase a gorgeous red button with a fingertip. | It turns green when caught. Nothing else happens. |
| Perpetual Machine | Drive a train of gears and cams in either direction. | Follow the last gear. Its entire purpose is to wind the first one. |

The [wider Eye notes](../the-eye.md) keep the screensavers and reactions during games
separate. Try these three toys as a self-contained collection first.

## Before cutting metal

- Put the prototype in front of someone without explaining the caretaker. Which toy
  do they show another person? At what point do they notice the eyes?
- On the dial, check the 60 mark under a thumb, the switch against the circular crop
  and the difference between a light tick and the end stop. Check that a held finger
  never pokes the Eye on the way out.
- Start the hardware trial with the meter. Keep its face still and draw the pointer
  separately. Measure redraw time and input lag before deciding how to animate the lids
  and brass arm. Keep art with the game on the card wherever the renderer allows.
- Decide whether Twiddle should remember the last toy and whether the two little
  eyes belong to a second resident. The prototype leaves the mystery intact.
