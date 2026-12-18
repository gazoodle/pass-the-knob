# The Emit Machine

Hold the **Knob OS** label on About, then lift. Hold elsewhere on About to
check for updates. A long hold during the film exits. The existing lobby
gate excludes games and updates. The film needs Knob OS b23 with console
b18 or newer in the 2026.12.1 series.

## Rebuild the film

The numbered PNGs are the six approved concept plates, in order. The opening
also uses the Steam Room Waveshare photograph. The revised cut uses
`boiler.png` in place of the painting of the steam engine. It is the same
setting with the foreground machinery removed so the new moving parts
never reveal a stationary piston behind them. Run from the repository root
with C++17, Python (OpenCV, Pillow and NumPy) and FFmpeg with libx264 on macOS.

```sh
mkdir -p build/emit/v2/screens
c++ -std=c++17 -O3 -ffast-math -dynamiclib docs/emit/camera.cpp -o build/emit/v2/render.dylib
python3 docs/emit/film.py build/emit/v2 check
python3 docs/emit/film.py build/emit/v2 master
python3 docs/emit/film.py build/emit/v2 sample
c++ -std=c++17 -O2 docs/emit/check.cpp -o build/emit/v2/check
build/emit/v2/check build/emit/v2/emit.bin
tools/screens build/emit/v2/screens
python3 docs/emit/film.py build/emit/v2 preview
```

The master is inside.mp4 (1080 square, 48 fps). Knob.mp4 wraps the 360px
sample with a simulated one-second pivot at either end. After review copy
emit.bin to web/emit.bin, run `tools/film put`, which uploads the cut to the
film's store on GitHub and records it in `sha256` and `version` here, and
commit those two. `tools/pack emit` makes the film's own pack, and fetches the
cut `sha256` names when web/emit.bin isn't here. web/emit.bin is 86 MB and is
kept out of git (owner, 2026-12-17): every cut would have added 86 MB to the
history of a public repository. The pack contains no high-resolution artwork. The installed player pivots the live About
frame over the first and last pictures.

## Second cut

For a quick 540px motion check, use `draft` instead of `master`. The
full render supersamples fine edges, then exports 1,680 frames. Keep
the preview separate from the installed movie until it has been reviewed.

The camera follows the die, conductors, curved slit and glowing winding.
Each surface occludes the next scene. The camera takes the same route
out faster while the machinery continues forwards. The film is silent.

The last two sets mix the backdrop plates with 3D geometry rendered
in `workshop.h`. A single eccentric pin drives a 430-unit connecting
rod. Its other end is constrained to the crosshead at y = 731. Time
the wheel against the two camera crossings so the lens travels between
the spokes. The geared counter loads up three times over the five-second
hold. The relief valve vents on the last attempt.

| Master time | Review cue |
| --- | --- |
| 0–3 s | The caretaker opens the processor |
| 3–10.2 s | Die and conductors |
| 10.2–13.8 s | Pass through the open transistor seam |
| 13.8–17.4 s | Pass between hot turns of the valve heater |
| 17.4–21 s | Crankshaft and flywheel |
| 21–26 s | Jammed counter and puff of steam |
| 26–35 s | Return and close the lid |

The simulated LCD adds one second before and after these timings.

## SD format and measurement

On the owner's ESP32-S3, b21 played all 840 JPEGs in 112,714 ms
(7.45 fps). It timed the whole run, so the split between card, JPEG
decoding and display cannot be recovered. The display alone measured
23 ms on a normal page. The ignition movie preloads all 84 frames in
PSRAM and expands palette indices. Its 4.9 s extended play time gives
17.14 fps. It does not measure sustained SD streaming at 24 fps.

The new exporter quantises the master once on the Mac. It reuses the
boot film's palette approach with 256 colours and stores a byte for each
pixel on the round panel. There is no run-length coding on the detailed
images. Each frame is exactly 200 sectors so it starts on an SD sector
boundary in the pack. The 512-byte header has EMP1, little-endian
uint32 fps (24) and frame count, then zero padding. Each record has
256 little-endian RGB565 colours, row-major indices inside the disc and
padding. The device needs 2,457,600 bytes per second. The firmware
rejects old movie data and checks the exact length before playback.

The SD task reads sequentially into a 24-record PSRAM ring while the
About page swings away. The panel task expands only the disc into RGB565
and schedules from the film clock. The completion log times all 840
frames excluding the two live pivots. Read, unpack and send are in
microseconds. Reads overlap the other two, so do not add all three.
Late counts completed LCD transfers past their scheduled end time.

## First hardware run, 17 December 2026

Knob OS b23 and console b18 displayed all 840 frames in 34,989 ms
(24.01 fps), with one late transfer. Free PSRAM at opening was 4,178,760
bytes. Mean SD read time was 19.544 ms per frame, worst 25.286 ms.
Unpacking took 8.039 ms and display 24.503 ms on average, together
32.542 ms of the 41.667 ms budget. This was 3.22 times the b21 rate.
The measurements isolate the new pipeline. The old decoder was never
timed independently.
