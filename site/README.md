# Pass the Knob™ · Three Feet Apart

Open [public/index.html](public/index.html) directly. The site is a standalone
static directory. Serve only `public/` on a host with MP4 byte-range support.
There is no backend, data capture or dependency on the device firmware.

[Director’s script](DIRECTOR.md) covers the intended 25-second film.
The homepage plays `public/media/three-feet-apart.mp4` (25 seconds at 24 fps)
in both orientations. Its matching JPG is the opening frame. The picture has
no burnt-in captions. `film.js` times the dialogue, titles and framing changes
against the 600-frame edit. The review cut in `build/` already includes captions.

## Original animatic

The first cut is an 18-second silent animatic. The three generated reference
frames in `frames/` are 1672 × 941. Each includes the broad diagonal flats,
black base and real screen artwork from `docs/first-twist.png`.
Normal renders use these finished stills directly.

To replace the stills, put all three unbranded originals in `build/sources/`
as home, pass and pub (PNG preferred, JPG accepted). The home composite also
uses a clean hand image at `build/sources/palm.png`, covering the 640 × 480
region starting at (700, 330) in the dinner shot. The 65 mm dial spans 214 px
assuming an 89 mm hand across 293 px. Check the screen positions
in Film.swift against the new shots. Run `./render --plates` to overwrite all
three frames with the shared housing and logo treatment. Inspect the grip and
side profile before running `./render`. Never use the finished frames as inputs
to the housing treatment.
The site badge uses `docs/cold-forged.png`, as on the box. The facet count
and light positions are visual estimates from the prototype photos.

On a Mac with Swift and FFmpeg, run `./render` here for the 1080p landscape
and 720 × 1280 portrait films, posters and site logo. Run `./render --uhd` for
an upscaled 3840 × 2160 review copy in `build/master.mp4` outside the web root.
These renders leave the current 25-second homepage loop and its poster untouched.
Check a paused opening, both passes, the loop join, scrubbing, title toggle,
prototype panel and reduced motion in landscape and portrait before launch.

## Christmas to pub camera test

Run `./match-cut` here with IMG_1196.mp4 and IMG_1199.mp4 in the ignored
`build/` directory, or pass the two camera files as arguments in that order.
The silent 1080p test in `build/match-cut.mp4` cuts from Christmas Cracker
(3.50–5.50 s) to Pub Quiz (7.50–9.50 s). Check the rim alignment again if
the camera originals have different framing or trims from the chat previews.
Keep IMG_1197 around 8.5 s as a separate insert showing the dial in use.
This test leaves the public films untouched.
