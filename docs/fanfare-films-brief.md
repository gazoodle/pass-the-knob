# Brief: the films behind a winner

This is for whoever makes the films (GPT, 2026-12-29, at the owner's request). It says what
each film is behind, what is laid over it, and what the file must be. The pages that play
them are built and work with no film, so a film can be dropped in and tried at once.

## What they are for

A table of people plays a game on their phones, with a television or tablet in the room as
"the big screen". When a game ends, the big screen shows who won: the places are read out
from last to first over five seconds, and then the winner arrives, large, with their
photograph and their name. On 2026-12-27 a table said the end of a game fell flat, and the
owner asked for "much, much more pizazz and fanfare".

The page already does the reading out, the photograph, the names and the sound. The films
are what goes on behind all that. They are backdrops and carry no information, because
the names and scores are different every time and are drawn over the film by the page.

Only the big screen plays a film. Phones never fetch one.

## What must not be in any film

- No words, letters, numbers or logos, in any language. The page writes all the words.
- No people, faces or hands. The real winner's photograph goes on top.
- No trophy, medal or podium with a place number on it.
- No sound track. The page makes the sound, and a film with sound may be refused by a
  browser.
- Nothing that is only for Christmas. The films are played all year. Festive is good.

## The look

The system's colours are a deep blue ground (`#0a163a`), a lighter blue glow (`#16296a`)
and gold (`#ffc440`), with white words. The films should sit in that world: dark blue and
gold first, with other colours as accents in confetti, fireworks or light. Think of a game
show's finale or an awards night: spotlights sweeping, a drum roll's tension, then a burst
of gold, confetti, fireworks and streamers. It should feel like winning something.

It is seen from across a room on a television, so large shapes and strong movement read
better than fine detail.

## Film 1: the end of a game (`fanfare.mp4`), the one that matters

Shown over the whole screen. The page lays this over it:

- A headline, "And the winner is…", at the top centre.
- The winner's photograph in a gold ring: a circle centred half way across and about 19%
  of the way down the screen, about 24% of the screen's height across. With several people
  level there is a row of smaller circles at the same height.
- The winner's name and score under it, down to about 43% of the way down.
- Everyone else as a list, from about 45% down to the foot of the screen.
- All of it stands in a column in the middle of the screen, from about 36% to 64% of the
  way across, on a dark panel the page draws so the words can always be read.

So:

- **The middle column is covered.** What happens there is mostly hidden by the panel. Put
  the show in the left and right thirds and around the edges, and let glow and light spill
  out from behind the column.
- **The winner's circle is the centre of everything.** The burst should come from behind
  that point (50% across, 19% down) and travel outwards.

The timing is fixed, because the page reveals the winner at exactly 5 seconds:

| Time | What the page does | What the film should do |
|---|---|---|
| 0.0 to 5.0 s | Reads the places out from the last, one by one | Build up: dark, spotlights searching, energy and pace rising, nothing given away |
| 5.0 s exactly | The winner arrives, with rising notes | The burst: a flash from behind the winner's circle, then gold, confetti, fireworks |
| 5.0 to 20.0 s | Holds the result | Celebrate, then settle: confetti still falling, sparkle, slow light |
| 20.0 s | Puts the fanfare away | End |

The film is played once and not looped. If the page is still up when it ends, the last
frame stays, so the last frame must look good as a still.

The file:

- 1920 × 1080, 30 frames a second, exactly 20 seconds.
- MP4, H.264, `yuv420p`, no audio track.
- 5 MB at most. It is served from a small device over Wi-Fi, and fetched whole before it
  plays. If 5 MB can't hold it at 1080p, 1280 × 720 is fine: sharpness matters less than
  movement.

## Film 2: the end of a round (`round.mp4`), second priority

Between rounds the big screen shows who won the round, as a panel in the page and not over
the whole screen. The film is cropped to that panel, which is wide and short, around the
film's middle. So keep what matters in a band across the middle of the frame, the full
width.

- A quick sting: a burst within the first half second, then it settles. 4 seconds.
- Quieter than film 1. It is seen several times a game, and the end of the game must top it.
- Same rules, look and file format. 1280 × 720, 1.5 MB at most.

## Film 3: the knob's own screen (`fanfare-dial`), optional and not yet played

The knob has a round screen, 360 pixels across. A square film for it would be the same
finale in miniature: 360 × 360 or larger and square, 5 seconds, the burst at 2 seconds,
with everything that matters inside the circle that fits the square. The words on the knob
go in the middle, so the show belongs round the rim. Nothing plays this yet. It needs work
in the knob's engine, which is not started, so make it last or not at all.

## What to hand over

- `fanfare.mp4` and `round.mp4`, to go in `web/kit/public/`.
- One still from `fanfare.mp4` at 5.2 seconds as a PNG, to judge the burst by.
- A note of how each was made (the tool, the prompts, the settings), so that a film can be
  made again or varied. Films from a model can't be rendered again exactly, so the files
  themselves are kept.
- Variations are welcome. Two or three different finales, named `fanfare-1.mp4` and so on,
  would let the owner choose.

## How to try one

Put the file at `web/kit/public/fanfare.mp4`, then from the top of the repository:

    tools/pack console
    tools/sim

Open http://localhost:8080/?big-screen in one tab and play a game to its end from others.
The film must be in the console's pack, because the page asks the knob for it at
`/kit/fanfare.mp4`. With no file there the page draws turning rays of its own instead.

`web/kit/Fanfare.jsx` is the page's side of this, and its `WINNER_MS` and `STAYS_MS` are
the 5 and 20 seconds above. If a film needs different timings, say so and they are changed
there. They must not drift apart.

## Rendering the supplied films

[The renderer](fanfare-films.cpp) draws each frame with Cairo. No model prompts or
external artwork were used. Seeds 42 and 524 keep the lights and confetti repeatable.
The finale flashes on frame 150, counted from zero. The round flashes on frame 6
and leaves the wings and fireworks out. The [burst still](fanfare-5.2.png) comes
from frame 156 of the encoded finale.

Run from the repository root with clang++, Cairo and FFmpeg (7.1.1 with libx264
for these renders). The paths below assume Homebrew on Apple silicon. The last
commands replace the two films and the still.

```sh
work=$(mktemp -d)
clang++ -O3 -std=c++17 -I/opt/homebrew/include -L/opt/homebrew/lib \
  docs/fanfare-films.cpp -lcairo -o "$work/films"
"$work/films" | ffmpeg -f rawvideo -pix_fmt bgr0 -s 1920x1080 -r 30 -i - \
  -c:v libx264 -preset ultrafast -crf 0 -pix_fmt yuv420p "$work/master.mkv"
ffmpeg -i "$work/master.mkv" -c:v libx264 -preset fast -b:v 1900k \
  -pass 1 -passlogfile "$work/stats" -an -f null -
ffmpeg -y -i "$work/master.mkv" -c:v libx264 -preset fast -b:v 1900k \
  -pass 2 -passlogfile "$work/stats" -an -movflags +faststart web/kit/public/fanfare.mp4
"$work/films" round | ffmpeg -y -f rawvideo -pix_fmt bgr0 -s 1280x720 -r 30 -i - \
  -c:v libx264 -preset fast -b:v 2400k -pix_fmt yuv420p -movflags +faststart -an web/kit/public/round.mp4
ffmpeg -y -ss 5.2 -i web/kit/public/fanfare.mp4 -frames:v 1 -update 1 docs/fanfare-5.2.png
wc -c web/kit/public/fanfare.mp4 web/kit/public/round.mp4
```
