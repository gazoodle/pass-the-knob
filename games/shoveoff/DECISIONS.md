# Shove Off: decisions

- **A sliding puzzle for one, for a child of seven** (owner, 2026-12-29; built the same day,
  played through by `tools/test` and `tools/monkey`, and put on the development Knob that
  evening, where the child it was made for played it). It
  runs on the knob alone, on a phone, or with a big screen showing it. Every piece slides
  both ways, and a level is done when the board is empty of coloured pieces, each gone out
  through a gate of its colour. The owner chose emptying the board over getting one
  special piece out, and the name.
  - Crates slide and never leave, and rocks never move. The owner asked for cars, blocks
    and creatures, and obstacles. Giving the three kinds these jobs was the builder's.
  - A gate has a length, and a piece leaves only through one at least as wide as it is, so
    a long piece goes out end on. The owner asked for "coloured or sized exits".
- **On the knob a tap takes hold of a piece and a twist slides it, and a tap on it again
  turns that from left and right to up and down** (owner, 2026-12-29). The builder added:
  the first tap picks the way the piece can go; a twist with nothing held walks from piece
  to piece, and a tap off the pieces takes hold, turns and lets go in turn, so that it can
  be played with no aim and with a controller; and a swipe to the right takes a whole move
  back.
- **A finger drags a piece on the knob too** (owner, 2026-12-29, after the child it was made
  for played it and wanted to: "wants to slide the pieces with his finger too"). The piece
  goes after the finger a cell at a time. The builder's: a finger held on a piece takes
  hold of it, so that resting one there doesn't open the menu, and the swipe to the right
  that ends a drag takes no move back, so that swipe must start off the pieces. That child dragged pieces on the development
  Knob the same day.
- **The board is 5 by 5 on the knob**, cells of 46 pixels, which is 5.9 mm. Why: the
  owner mis-hit a third of Trivia's 4.8 mm rows on 2026-12-27. The rules take any size, and
  6 by 6 is to be tried on the glass before a level uses it.
- **There is one board, the knob's, and any phone at the table may move it** (the
  builder's, which the owner did not object to). A phone drags a piece, which asks the knob
  for a push of one cell at a time.
- **It has no practice round** (owner, 2026-12-29): the first six levels are written by
  hand and teach one thing each.
- **A colour has a mark as well**: a spot, a square, a ring and a pair of spots, on the
  piece and on its gate, for anyone who can't tell red from green (the builder's).
- **The levels are made on this computer and solved** (`make-levels.cpp`, `solve.h`), 40 of
  them in `levels.h`: six taught, then five tiers of random boards with more on each, kept
  only if they can be done within the tier's number of moves, from 3 to 5 up to 9 to 14.
  The numbers are the builder's guess at a child of seven and are to be tuned once he has
  played.
- **It gives no points and no medals**, as Noughts and crosses doesn't.
