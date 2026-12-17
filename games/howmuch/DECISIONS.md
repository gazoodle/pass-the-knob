# How Much of a Knob?: decisions

What every game shares is in `CLAUDE.md`. Read this before changing the game.

- **How Much of a Knob?** (owner, 2026-12-17; built the same day as `games/howmuch/`, for the
  owner to take to the pub that night). The knob shows a piece of behaviour. Whoever holds
  it reads it out and sets, in secret, what they think it deserves, from 0, perfectly
  reasonable, to 10, absolute knob. The knob is passed to the next person, and everyone but
  the one who scored it agrees where they think it was put. Both are shown, and the whole
  table scores 2 for the same number and 1 for one out. Whoever set the guess has the knob,
  so they score the next behaviour. A round is one each.
  - **The behaviours are the knob's, not made up at the table** (owner, 2026-12-17). The idea
    as first written (`docs/game-ideas.md`) gave one person a secret number and had them
    invent a behaviour to fit it. The owner asked "And we ship with the questions? Otherwise
    this falls on its arse, it needs controversial things", and of this version said "that's
    a much better game by far". Why: making up something that is exactly a 4 is hard, more
    so after three pints, and what people invent is tame. The list is chosen to split a
    table.
  - **Behaviours the owner knows from life go in the shipped list** (owner, 2026-12-17).
    The builder had kept a relative's habits out of the repository, in a list of their own.
    The owner overruled it: "his behaviour goes in the full repo, others do it too and they
    are great answers". A line describes the behaviour and names nobody.
- **The builder's choices, which are the owner's to overrule** (2026-12-17):
  - It is played together, for a score out of twice the number of people, and gives no
    medals. Scoring each person for their own behaviour would pay the table to guess wrong.
  - The best score for a table of each size is kept on the card (`best`), because the idea
    as written asks "Can you beat your score next time?".
  - Taking the knob is all that moves the game on, and no go-ahead is asked for, as the
    owner ruled for Round the Houses on 2026-12-16. Who scores first is chosen by spinning
    the knob (`CLAUDE.md`, 2026-12-17: it was someone at random), and it then goes round in
    the order people sat down.
  - A hold leaves only before a round, the spin included, and after one. During a round the knob is gripped by
    people who are arguing. The engine's long hold stops it at any time.
  - Someone who sits down during a round is in the next one. Two is the fewest.
  - The shipped list has no sex, politics or religion in it, because the same pack is to go
    on the Christmas knobs. A ruder list could be a second file.
  - A behaviour is at most 80 characters, which `prepare-pack` checks, and none comes again
    until all have been out (`games/sdk/deck.h`).
  - Its pack is `howmuch`, and it comes after Pub Quiz, before Hot Potato and noughts and
    crosses, which the owner put last on 2026-12-17.
- **Not built:** the children's scale in the idea, "Easy peasy" to "Absolutely impossible".
