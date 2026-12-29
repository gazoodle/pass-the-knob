# Brief: Shove Off's artwork

This is for whoever makes the pictures (GPT, 2026-12-29, at the owner's request). It says
what the game is, what each picture is of, where it is shown, and what the file must be.
The game is built and plays today with plain coloured blocks, so a picture can be dropped in
and tried at once.

There are two jobs. The cover comes first and stands alone. The set of pieces is the
second, and is the larger.

## The game

Shove Off is a sliding puzzle for one child, of about seven. A square board of 5 by 5 cells
holds pieces. Each piece is a rectangle of whole cells and slides left, right, up or down
into empty cells. It never turns round.

The pieces are of three kinds:

- **Monsters and robots**, in four colours. Each one has to escape through a gate of its
  own colour in the edge of the board. The level is done when they have all gone.
- **Crates**, which slide about and get in the way, and never leave.
- **Rocks**, which never move.

It is played in three places: on a round screen 46 mm across (the Knob, 360 pixels), where
one cell is 46 pixels, which is 6 mm; on a phone, where a cell is about 60 pixels; and on a
television, where a cell is about 150 pixels. The same pictures are used in all three, so
they must read at 6 mm and still look good large.

## The look

- Friendly and funny, for a child of seven. Nothing frightening, no teeth dripping, no
  weapons.
- Flat, bright colour with a thick dark outline, like a sticker. Bold shapes and big
  features. Fine detail vanishes at 6 mm, so leave it out.
- Seen from the front, as a character portrait, not from above.
- One light, from the top left, the same in every picture. A little shading is fine. No
  long gradients: the Knob's screen has few shades of each colour and bands them.
- No words, letters or numbers anywhere, in any language.
- All the pictures are one family: the same outline weight, the same shading, the same
  amount of detail. They are seen side by side.

## Job 1: the cover

One picture, the game's cover. It is shown as the game's page on the Knob, cropped to a
circle, with the game's name written over the bottom by the Knob. It is also the game's
picture in the README and on a television before the game starts.

- A square PNG, at least 1254 by 1254 pixels, with no transparency.
- A scene of the game: a few of the monsters and robots from Job 2 jammed together in a
  yard or a pen, shoving one another towards a glowing gate, with a crate and a rock in the
  way. It should say "squeeze out of here" at a glance.
- Everything that matters is inside the circle that touches the square's four sides, and
  in its upper two thirds. The Knob darkens the bottom third and writes the name there.
- No title, no lettering and no logo in the picture.
- Dark blue surroundings suit it: the Knob's own background is `#0a163a`.

## Job 2: the pieces

### The four characters

Each colour is one character, and each has one feature that tells it from the others
without its colour. That feature is how someone who can't tell red from green plays, so it
must be large, dark and the first thing seen. Today the game draws these as plain marks: a
spot, a square, a ring and a pair of spots.

| Colour | Hex | Character | The feature that must show |
|---|---|---|---|
| Red | `#e84848` | A monster | **One** big round eye in the middle (the spot) |
| Blue | `#4890ff` | A robot | A **square** dark visor or screen for a face (the square) |
| Green | `#3cbe6e` | A monster | A wide round open mouth, a dark **ring** (the ring) |
| Purple | `#b870e8` | A robot | **Two** round lamp eyes side by side (the pair of spots) |

The body is the colour given, and fills most of the picture, so that a piece is still
plainly red, blue, green or purple at 6 mm. Keep the two monsters soft and round and the
two robots square and bolted, so that the families differ in outline too.

### The shapes

A piece comes in six shapes, and each character is needed in all six. A piece never turns,
so the wide ones and the tall ones are different pictures: a long monster lying along the
ground and a tall one standing up, not one picture turned on its side.

| Shape (cells wide by high) | Picture size in pixels | Idea |
|---|---|---|
| 1 by 1 | 256 by 256 | The character on its own |
| 2 by 1 | 512 by 256 | Stretched wide, or lying down |
| 1 by 2 | 256 by 512 | Tall, standing up |
| 3 by 1 | 768 by 256 | Very long: a caterpillar of a monster, a train of a robot |
| 1 by 3 | 256 by 768 | Very tall |
| 2 by 2 | 512 by 512 | A big, fat one |

In every shape the character has its one feature once, large, near the middle. A long
monster has one eye, not three.

That is 4 characters in 6 shapes, 24 pictures.

### Crates, rocks, gates and the floor

- **Crate**: a wooden crate, brown (`#966a3c` with lighter planks `#b88a54`), in the same
  six shapes and sizes as above. 6 pictures. No face: it is a thing, not a character.
- **Rock**: a grey boulder (`#60687c`), 1 by 1 only, 256 by 256. No face.
- **Gate**: the way out, one for each colour, 4 pictures. A gate sits just outside the
  edge of the board and is one cell long and thin: 256 by 64 pixels, drawn as it looks at
  the top edge of the board (the game turns it for the other three sides). An arch or a
  doorway in the character's colour, with that character's feature on it as a sign: one
  spot, a square, a ring, a pair of spots. A longer gate is this picture repeated, so its
  left and right ends must join up with themselves.
- **Floor**: one cell of the yard's floor, 256 by 256, that tiles in both directions. Dark
  blue (`#121f4e`, with lines of `#0a163a` between cells), plain enough that every piece
  stands out on it.

### What the files must be

- PNG with a transparent background for the pieces, crates, rock and gates. If true
  transparency can't be made, a flat `#ff00ff` background with nothing else that colour,
  and it will be cut out here. The floor has no transparency.
- Exactly the sizes above. One cell is always 256 pixels.
- The character fills its rectangle to within about 12 pixels of each edge, with rounded
  corners. Nothing pokes outside the rectangle: no horns, antennae or shadows past the
  edge, because the next piece is hard up against it.
- No shadow on the ground and no glow round the outside.
- Named as below, all lower case, in one folder:

      cover.png
      red-1x1.png   red-2x1.png   red-1x2.png   red-3x1.png   red-1x3.png   red-2x2.png
      blue-…  green-…  purple-…  crate-…        (the same six each)
      rock-1x1.png
      gate-red.png  gate-blue.png  gate-green.png  gate-purple.png
      floor.png

  37 files in all: the cover, 24 characters, 6 crates, the rock, 4 gates and the floor.

## How to check one before sending it

Shrink a 1 by 1 picture to 46 by 46 pixels and look at it at arm's length. If its colour
and its one feature can both still be named, it is right. If it is a blur, it has too much
detail. Then put all four characters' 1 by 1 pictures side by side at that size in grey:
they should still be told apart.

## Later, and not now

These may be asked for once the game has been played more: a fourth shape of 4 by 1 and 1
by 4, a picture of each character cheering as it leaves, and creatures that face one way
and can only move that way.
