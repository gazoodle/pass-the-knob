# Hot Potato: decisions

What every game shares is in `CLAUDE.md`. Read this before changing the game.

- **Hot Potato** (owner, 2026-12-17: "Yes build hot potato now"; built the same day as
  `games/hotpotato/`, for the owner to take to the pub that night). Whoever holds the knob
  lights a fuse whose length nobody is told. The knob sets them a small task, and when it is
  done the knob goes to the next person round the table, who is set another. The fuse ticks
  faster as it burns. Whoever has a task in front of them when it goes off loses a life and
  lights the next. Everyone has three lives, and the game is over when someone has none.
  - **The knob changes hands to a count, "Hand it to Hazel, 3, 2, 1"** (2026-12-17). The
    owner offered two ways and asked for them to be discussed: a shorter hold on the
    engine's pass screen, "so it's not too much of a PITA", or to "ignore everything and
    countdown the swap so it's part of the game". The builder built the count, so it is the
    owner's to overrule. Why: the hold's times are the engine's, so a shorter one needs new
    firmware, and it would be shorter for every game; a hold is hard to do in a hurry; and a
    count takes everyone the same time. Nothing done to the knob during the count is acted
    on, which is what the hold was for (`CLAUDE.md`, 2026-12-16).
  - Who has the knob first is chosen by spinning it (`CLAUDE.md`, 2026-12-17).
  - **A twist is exact, and some turn back** (owner, 2026-12-17, after playing it on the
    knob: "the spin left or right is too easy, either you have to get it exact and not
    overshoot or it needs left and right or both types"). Both were built. Half the twists
    are 6 to 12 clicks one way, and half are 3 to 7 one way and then 3 to 7 back. A click
    too many starts it all again, the turn back must come on the right click, and it is
    done by resting on the last click for half a second. A click the other way still undoes
    one. Why: any number of clicks one way could be spun through without looking.
- **The builder's choices, which are the owner's to overrule** (2026-12-17). The numbers are
  at the top of `game.h`, to be tuned once it has been played.
  - The fuse waits while the knob changes hands, and the next task is up when the count
    ends, whether the knob has arrived or not. Why: a bang then always lands on someone with
    a task in front of them, so nobody argues whose it was. Whoever hands it over slowly
    costs the next person time, which the table will have to police.
  - The count is three beats of 0.8 seconds. The fuse is 20 to 60 seconds of time at a
    task, and ticks from 0.9 seconds apart down to 0.14. No phone is told it. The log has
    its length, for tuning.
  - There are six tasks: twist to a number and tap; tap so many times; swipe three ways in
    order; tap three spots as they appear; twist an exact number of clicks (above); and
    touch nothing for two seconds. None comes twice running, and the first is never the last of those.
  - A wrong move costs time and never a life: a wrong swipe starts the three again, a tap
    that misses a spot is not counted, a click too many starts a twist again, and any touch
    starts the two seconds again.
  - A bang is a rumble of 1.5 seconds, and taps count for nothing until it is over, because
    whoever held the knob was probably tapping.
  - Whoever lost the life lights the next fuse. The others are placed by their lives, level
    places share a medal as the engine has it, and whoever went out wins nothing. After a
    game a tap plays another, with whoever went out to light the first fuse and no spin.
  - Lighting a fuse and going on after a bang are taps on the knob, not go-aheads. Only
    whoever holds the knob need be ready, as with a pass (`CLAUDE.md`, 2026-12-16).
  - One person alone, or nobody at the table, has 30 seconds on the engine's clock to do as
    many tasks as they can, with the best kept on the card (`best`) and no medals.
  - A hold leaves only when no game is on. The engine's long hold stops it at any time.
  - Someone who sits down during a game is in the next one.
  - Phones and big screens are told the task in words, so the table can heckle. Nothing is
    pressed on them.
  - Its pack is `hotpotato`, and it comes after How Much of a Knob?.
- **Not built:** carrying a game on after the power is lost (`BACKLOG.md`), tasks that get
  harder as a game goes on, and a task done on a phone.
