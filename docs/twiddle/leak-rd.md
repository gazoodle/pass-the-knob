# Spring a Leak hardware notebook · 17 December 2026

## What ran on the Knob

The standalone leak.pack trial contains the Well House image, water, pivot and
wiper baked into 131 RGB565 frames by trial/render.cjs. The player controls
progress through the wipe. Timing, prompt, indicator and haptics run on the
Knob. That film cannot refract a different page. The browser prototype in
[leak.html](leak.html) samples the current scene through a height field.

Cold Forged loads the whole compressed movie into PSRAM before starting the
clock. Its 84 frames were authored at 24 fps. With the requested 40% stretch
(4,900 ms), the b14 log recorded 4,934 ms, or 17.0 fps.

## Measurements

ESP32-S3, 8 MB PSRAM, 360 × 360, four-bit SDMMC. Two one-boot b15 diagnostics
returned to b14 automatically. No change to the normal 20 MHz mount. Test
the same card and pack when comparing results. Each raw frame is 259,200
bytes. The original WASM event took about 215 ms, including about 167 ms
reading and 23 ms sending the panel. The original trial deliberately schedules
128/100 ms steps, so faster storage alone cannot produce 24 unique frames/s.

Mean milliseconds per read, starting at frame 64 in games/leak.pack
(film offset 34,816). First pass used ten consecutive frames. Second pass
used nine, starting at the same position. Timing excludes CRC and task yields.

| Operation | 20 MHz | 40 MHz |
| --- | ---: | ---: |
| Reopen, stat, clear, seek, fread, close | 162.90 | 133.81 |
| Keep open, stat, clear, seek, fread | 161.29 | 132.38 |
| Sequential fread alone into PSRAM | 142.68 | 115.70 |
| fread via 64 KiB internal DMA buffer including copy | 144.27 | 117.30 |
| Sequential POSIX read into PSRAM | 48.44 | 31.77 |
| POSIX read of 95,038 bytes | 17.94 | 11.80 |
| POSIX read of 256 KiB aligned blocks | 48.91 | 32.03 |
| Same via 32 KiB DMA buffer including copy | 50.21 | 33.35 |

The 4, 16 and 32 KiB fread buffers gave similar results to 64 KiB.
CRC32 for ten raw frames was 93772078 and for nine was 4abb9747 at both
clocks. The 95,038-byte read used contiguous raw bytes of that length,
so it measures transfer only. The nine-read CRC was c958dc30.
A PSRAM copy cost 11.40 ms. Sending straight from PSRAM took 23.32 ms
over 30 sends. These isolated measurements exclude game and Wi-Fi load.
40 MHz passed short reads only. Long runs and writes remain untested.

The boot encoder reduced 33,955,200 bytes to 12,449,971 bytes
(77,844–112,817 per frame). All 131 frames decoded to the right size.
Palette quantisation is lossy (35.31 dB RGB PSNR). At 24 fps a 4 MiB
buffer holds roughly 1.8 seconds. It would still bake in the game page.

## Design decision

Keep the game unaware. Take one snapshot of the final LCD pixels on entry
outside play. Keep the snapshot unchanged, rotate it about the external pin
behind stationary glass and restore it exactly. Compute immutable optics
and mechanical motion once on the Mac. The device must look up the actual
underlying colours, including text, through the changing lenses. Once the LCD
is clear of the aperture, the real PCB is the only source. Avoid SD work on
idle LED flashes. Budget 41.67 ms per frame including the 23 ms panel send.
Measure the combined path before claiming 24 fps.

## Original live glass trial

[The exporter](trial/glass.js) steps the browser simulation at 24 Hz.
The first record includes the real PCB and two 60 × 60 light patches. The other data is independent of
the page. Each record starts with its length in 32-bit words and the cosine
and sine of the hinge angle in 16.16 fixed point, then the light state
(0 unlit, 1 flashing on, 2 clear). The first record also stores the top-left
index of the patch, the unlit panel and the red and green RGB565 patches.
In the original trial each subsequent change word gives
a 17-bit destination and a 15-bit change to the glass at that point.
A lens changes where to sample the scene and how to light that sample.
Fog mixes the scene with a small frosted version. The blade covers the glass.

[The native renderer](../../os/main/glass.h) takes an immutable RGB565 frame.
It updates only changed glass pixels while the scene is still. When the LCD
moves, it looks through the lens first, then applies the inverse hinge rotation
to that position to find the original LCD pixel or the exposed board.
The same optics file serves every page. Keep the page alive and unchanged
throughout playback. An engine that reuses its buffer must take a copy first.

Reproduce the two-page check from the repository root with the playtest
WebKit launcher in WEBKIT, Python with Pillow and NumPy, and a C++17 compiler.
The test writes RGB565 samples into the temporary directory.

```sh
d=$(mktemp -d)
node docs/twiddle/trial/render.cjs "$d/glass" --glass
python3 - "$d" <<'PY'
import sys
from PIL import Image
import numpy as np
for name in ['trivia','well-house']:
    a=np.asarray(Image.open('docs/twiddle/'+name+'.png').convert('RGB').resize((360,360)),dtype='uint16')
    ((a[:,:,0]>>3)<<11|(a[:,:,1]>>2)<<5|(a[:,:,2]>>3)).astype('<u2').tofile(sys.argv[1]+'/'+name)
PY
c++ -std=c++17 -O2 -fsanitize=address,undefined docs/twiddle/trial/check-glass.cpp -o "$d/check"
"$d/check" "$d/glass" "$d/trivia" "$d/well-house"
```

### First native run on the actual panel

The 5,573,092-byte optics file loaded in 1,038 ms at 20 MHz using read_at.
With the page, image and optical state allocated, 1,890,620 bytes of PSRAM
remained in this isolated test. It ran before network and engine startup.
The two standalone page reads took 48.6 and 48.9 ms. Preparing the frosted
references took 40.6 ms. No SD reads were needed during either animation.

| Frames | Mean render | Mean send | Over 41.67 ms per page |
| --- | ---: | ---: | ---: |
| 0–141 condensation | 5.55 ms | 23.33 ms | 0 of 142 |
| 142–196 wet pivot | 71.19 ms | 23.33 ms | 55 of 55 |
| 197–284 wiper and drain | 3.46 ms | 23.32 ms | 0 of 88 |
| 285–360 return and hold | 29.00 ms | 23.32 ms | 49 of 76 |

CRC32 at frames 140, 162, 221, 243 and 310 matched the host for both pages.
Trivia gave 61ceed9a, 1ef5ba9d, a58c5877, ad433940, 2563a7e6.
Well House gave a9a08bd8, e5f11478, a58c5877, ad433940, 6b0d03b6.
Both restored all 259,200 bytes exactly. This trial drove the wiper by frame
number. It did not intercept the live navigator or run the WASM game.
The new approximations are a tiled frost, quantised lens shading, fixed
ribbon, simplified metal rim, steam and blade. Review these visually.

### Clipped pivot and both cores

During the wet swing more than 80,000 pixels settle at fog level six.
Prepare that colour once for each source pixel. A compile-time table gives
the horizontal reach of the panel at each row, including the metal rim,
rounding and lens displacement. Refresh the union of the old and new spans.
Advance source coordinates by fixed increments along a row. Outside the
spans only changed glass needs attention. Before adding the LED, all 361
Well House outputs matched the original full renderer byte for byte.

With that change, wet pivot computation fell from 71.19 to 20.78 ms on
one core and 15.03 ms on two. The second test used Trivia on one core and
Well House on two. Both had previously taken 71.19 ms. For the split, run
Pane::rotate(old_x, old_y, 0, 2) on the calling core and the same call with
1, 2 on a persistent worker pinned to the other core. Signal the worker
with a binary semaphore, join at the end of the rows, then call screen::show
directly on Pane::image. The temporary diagnostic ran after mounting SD,
before board startup. It saved the timings and rolled back to b14.

### LED decision

The owner chose A shifted down by one pixel to (296, 149), 0°, in panel coordinates.
The source of truth is selected in [lamps.js](lamps.js). Use the
[placement tool](leak.html?lamps) to drag, nudge, rotate or test a wipe.
The emitter replaces the component between the right-hand pads in the artwork.
No claim about the electrical function of those pads is intended.
The 400 ms half-cycle continues until runoff finishes. A held wipe can use
Pane::indicator(0 or 1) without advancing the optics stream. The browser
computes the glow before refraction. The native trial uses a cropped RGB565
patch and reduced fog over its spill. The light remains under the blade.

### Final two-core trial with the selected LED

The 5,588,940-byte asset loaded once in 1.041 s. Each source took about
49 ms to read from SD for the test and another 101 ms to prepare. In a
navigator integration, use the held engine frame instead of reading a page.
Free PSRAM was 1,120,572 bytes before the worker and network started.
Recheck the largest free block with the normal OS running before integration.

| Phase | Mean render + panel | Slowest | Over budget per page |
| --- | ---: | ---: | ---: |
| Condensation | 28.68 ms | 34.50 ms | 0/142 |
| Wet pivot | 38.33 ms | 60.78 ms | 23/55 |
| Wipe and drain | 27.10 ms | 37.61 ms | 0/88 |
| Return and hold | 30.19 ms | 45.35 ms | 14/76 |

These are work times excluding intentional waits and checksum logging.
A 24 Hz timeline still missed 37 of 361 frame budgets per page. The
measurements do not demonstrate sustained 24 fps. For the next trial,
measure the early swing separately and try overlapping panel transfer
with rendering before raising the SD clock. Card speed cannot affect a
pivot that runs entirely from memory.

| Frame | Trivia CRC32 | Well House CRC32 |
| --- | --- | --- |
| 140 | 61ceed9a | a9a08bd8 |
| 162 | 5a941745 | a190b9a0 |
| 221 | 7e524abd | 7e524abd |
| 243 | 769d2b8a | 769d2b8a |
| 284 | 366d23f9 | 366d23f9 |
| 310 | 908d1fff | dee3bbaf |

All twelve matched the host. Both last frames matched the respective
input byte for byte. The normal b14 firmware resumed. The firmware tree
now uses [read_at](../../os/main/card_read.h) for the board and boot movie.
At this stage the live renderer stayed in the trial directory. No production trigger,
game interruption or firmware-embedded artwork was added.

### Interactive session on 17 December

The one-boot b15 build reached the selector on USB with 596,232 bytes of
free PSRAM. The selector starts on Well House. Turn for Trivia, tap to play,
twist either way at the blade, and tap the restored image to play again.
A turn after playback brings up the other page. The 5 s nudge and 12 s
auto-wipe count from the most recent twist. Hold for 1.1 s or restart to
return to b14. This build runs before normal network and game startup.

The local build/leak-session directory holds the interactive binary and
temporary entry point. Its companion is build/packs/glasstestexowyb.pack.
The test checks the complete pack length and CRC32 (65546c35), loads both
pages and the optics into PSRAM, then removes its temporary SD fixture.
It leaves the original Spring a Leak film in Games untouched. The two
binaries and data are local build artefacts. For another upload, let the
Knob idle at welcome first. Two attempts during old-film playback tripped
the b14 engine watchdog while the updater was writing the inactive slot.

## Steam Room · agreed OS behaviour

Capture the final 360 × 360 RGB565 screen once on entry. Every page, including
artwork, lettering and QR codes, moves as one LCD around the outside hinge.
On completion or cancellation show the current navigator frame. A change of
page while the effect is running must never be overwritten by a stale capture.

- Allow welcome, Wi-Fi and joining pages, the games directory, selection
  pages and About. Block boot, settings, reset, update and engine prompts.
  The engine must reject entry whenever a game is loaded, even between
  rounds or behind an overlay. Give an incoming game priority immediately.
- Hold the centre, turn three detents clockwise, three anticlockwise and
  three clockwise. Tick on each group. Release to trigger after a brief
  pause. An ordinary hold still backs out of a selection or checks for an
  update on About. A failed sequence must not spin through pages.
- Provide a concealed trigger for the current marshal. Check authority on
  the Knob and apply exactly the same eligibility checks to both entrances.
  No spontaneous activation.
- Twist either way. After five seconds without input offer “Twist to wipe”.
  After twelve seconds finish automatically. A long hold exits from any
  phase through the OS gesture recogniser. Do not show a replay page.
- Use the selected SMD and the optics above. Keep assets on SD, calculate
  fixed data at build time, allocate working memory on entry and release
  it on every exit. Measure under normal OS and network load. If memory
  or data is unavailable, leave the screen and controls usable.

## Integrated implementation

The engine gates both entry points in [engine.cpp](../../engine/engine/engine.cpp).
A hold inside the central 48-pixel radius arms the combination. A stationary
release with no turn delivers the original hold action. The marshal taps
the role sentence three times to reveal **Spring a leak**. The command
uses the table's existing marshal check. A held game, joining overlay,
confirmation or transition to a game rejects or cancels the effect.

[steam.cpp](../../os/main/steam.cpp) runs on the board's event loop. It keeps
a separate snapshot, so the engine can keep processing the table and updating
its normal frame. On exit the board shows the latest engine frame. The idle
hint saves only the rows it covers. The animation releases its buffers and
worker on exit. The OS uses the normal boot validation path.

The console pack now carries web/steam.bin. The original 5,588,940-byte
trial asset was losslessly repacked to 2,892,700 bytes. All 361 frames
for each of the two reference pages matched the original native renderer
byte for byte on the host. The first record is unchanged. Later records
use the same four-word headers, then byte codes in pixel order.
A code below 128 gives a four-bit gap and a three-bit optical value.
Codes 128–253 give a gap of code minus 128 followed by a little-endian
16-bit optical value. Code 254 skips 126 unchanged pixels, and 255 pads
the end to the next word. The next record starts again at pixel zero.
Rebuild with the WebKit command above and copy the checked result to
web/steam.bin before packaging the console. A new browser render may
vary slightly at antialiased blade edges. Preserve the existing binary
when only changing controls or firmware.

### 17 December 2026 — independent runoff (b16)

The old frame index drove the blade and all the water together. A pause
froze even drops that had already left the blade. The new export retains
the static glass and blade deltas. Only records 208–276 changed. After
record 360 a 91,448-byte WAT1 trailer supplies blade geometry, water
collected per section, radius and fall tables, six slow condensation paths
and the optical masks. The complete SD asset shrank from 2,892,700 to
2,256,720 bytes (22%). Install the matching console pack and firmware together.

A new blade step adds water once. A parked blade adds none. Pools slide
for up to seven ticks, then fall from their release positions over 14
ticks at 24 Hz. The renderer restores only the moving drops' footprints.
When runoff finishes, slower condensation updates and LED deadlines
replace the 24 Hz timer until the next twist or the automatic wipe.

The host check uses Trivia and the Well House, with a 36-tick stop on
Trivia at frame 242 and an uninterrupted sweep on the Well House.
It checks continued motion, drainage, creep, resumed collection, exact
footprint restoration and return to the captured page. ASan and UBSan
passed. For on-device timings, finish or exit the effect and look for
the steam Water line in /log. It includes display time and paused ticks,
so the mean is work per tick, not a measurement of panel frame rate.
