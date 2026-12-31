# Heads, Bodies and Legs: decisions

Asked for and built on 2026-12-31, for New Year's Eve. Read `CLAUDE.md` for what every game
shares.

## The owner's (2026-12-31)

- **What it is.** Phones and a big screen or the knob, two players at least. Everyone draws
  part of something with a finger, with a little of it shown to the next player so that they
  can join the picture up. When every part is drawn the creatures are revealed one by one,
  on the big screen or the knob and on each phone. Everyone votes for the best, and the game
  goes on for as long as the table wants.
- **The point goes to whoever drew the head**, the person who started the picture.
- **The film between rounds and the fanfare at the end are kept**: the kit's `Podium` with
  `round.mp4` after each vote, and `finished()` when the game is ended.
- **No practice round.**
- **While you wait for the others, you can post a sketch to the big screen or the knob.**
  "People normally draw something rude."
- **Emoji can be put on a drawing, placed and sized.**
- The artwork is the owner's, made with Codex.

After the owner played it on the development Knob with a phone the same evening ("It's
actually a good game"):

- **The parts must plainly join.** Each part lies over the strip at the bottom of the one
  above, in the pad and in the unrolled creature, so the next player draws into that strip to
  connect, and the pad says to draw right down to the edge. Why: the owner asked that it be
  made clear the joining parts go to the end of the joining zone, "or allow the next player
  to draw into that area to connect them". The builder did both.
- **Done is at the top of the pad.** Why: at the bottom, the phone's own bar of Back, Forward
  and Share kept getting in the way of it.
- **A doodle has no paper behind it, stays for two minutes, and is not shown once the
  creatures are out.** Why: the square block was intrusive, and the wall was in the way of
  the reveal. Its black ink is drawn white, which was the builder's.
- **The ink gauge went.** Why: it looked like a slider that did nothing. The pad says when
  ink is nearly out.
- An emoji "didn't seem to function" the first time. The palette now opens directly under
  the drawing, and a tap on the drawing sends the picked emoji there. The builder's guess is
  that the palette had opened out of sight, below the screen.

## The builder's, which the owner has not ruled on

- Everyone draws at once, and the papers move one place round after each part.
- Three parts: a head, a body and legs. Four panels stacked would be thin on a television.
- A theme for each round, at random: a monster, an animal, a person or a machine.
- Two minutes a part, with a Get Ready of three seconds. When the time is up each phone
  sends what it has, and a part nobody sent is blank.
- A drawing is lines and emoji, not a picture, and holds 4,500 characters, which is 1,500
  points of line. Why: the engine keeps what every seat was last told, so a creature has to
  be small, and lines stay sharp on a television.
- Emoji are on the creature as well as on the wall, from a palette of 48, sized with a slider.
- A page keeps the creatures it has been shown, and the vote names them without sending them
  again. A page loaded during the vote shows a folded paper for each.
- Nobody votes for the creature they started, except at a table of two. Level creatures score
  a point each. The votes are counted when every drawer with a page open has voted, or on
  the go-ahead.
- The marshal, or anyone while there is no marshal, ends the game after a round and wipes the
  wall. The wall keeps the six newest doodles, one from a seat every two seconds, in the lobby and while a part is drawn.
- The dial shows how many have drawn with the newest doodle, then each part as it is unrolled, one at a time and not overlapped. It
  draws lines only: its font has ten emoji, in one colour.
- Someone with no phone, or whose page is closed when a round begins, sits that round out.

## Not built

- Saving a creature to the phone as a picture.
- The wall in the kit's lobby, between games.
- Whoever is told to draw is sent the whole part above, of which the page shows the bottom
  strip (`ponytail:` in `main.cpp`).
