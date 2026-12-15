# Round the Houses: decisions

The owner's rulings for this game, moved here word for word from `CLAUDE.md` on 2026-12-15. What every game shares is still there.

- **The describing game** (owner, 2026-12-14; built the same day as `games/describe/`. The
  owner named it Round the Houses on 2026-12-14, the phrase for talking about a thing without
  getting to it, after a search found only a children's board game of 1984 under that name;
  its folder and pack stay `describe`. "What's on the Knob" was turned down as too like the
  describing games "Who's in the Bag?" and "It's in the Bag!". The owner approved its lists on
  2026-12-14):
  - The words come at random, and one that has been out doesn't come again until all have,
    from one game and one evening to the next (owner, 2026-12-14). Every word shown counts as
    out: guessed, skipped, lost to a foul, or showing when the time ran out. A knob switched
    off in the middle of a turn may deal that turn's words again, and that is accepted. Why:
    picking at random alone repeats three or four words in a game of 80 from 868.
  - Teams of two, played on the knob alone. The describer holds the knob, which shows a
    famous person, a place or a thing, and describes it to their partner without saying it.
  - A turn is 60 seconds and as many things as fit. A correct guess is a point, and the
    describer may bail on one thing a turn.
  - After a turn the knob goes to the partner for theirs, and then to the next team. A round
    is one go each. The rounds go on until the table has had enough and ends the game.
  - Nobody is ever in a team of three. The game is in pairs only when everyone playing has a
    partner, and it then needs two pairs. Otherwise it is each for themselves (below).
  - **Each for themselves, with a quizmaster** (owner, 2026-12-14, built the same day): an odd
    table always plays this way, and an even one of four or more may, by not all pairing up.
    One person is quizmaster for a round: they keep the knob and describe to each of the
    others in turn, 60 seconds apiece. Then the next person is quizmaster. A guesser scores
    what they get, and the quizmaster scores the average of their round's turns. Three is the
    fewest. Medals go to people. Why: three couldn't play at all, and at five or seven one
    person sat out the whole game. The quizmaster rotates and is paid the average so that
    nobody is left with no score and describing well is rewarded.
  - The average is rounded to the nearest point, because the engine's scores are whole
    numbers (`BACKLOG.md`).
  - Anyone may sit a game out, and the first at the table may sit anyone out. Why: once
    everyone at the table plays, someone seated by mistake or gone home would be handed the
    knob as quizmaster.
  - Pairs are chosen by the people themselves, as they sit together, or by the first at the
    table.
  - The describer judges. Optionally a random person from another team adjudicates: they
    confirm each correct answer and call a foul when the word is said.
  - Teams are ranked, and both of a pair get the same medal.
  - The lists are 250 to 500 each of people, places and things, with an easier set for
    children, so a seat has an optional age (`age` in `engine/table.h`). A pair with anyone
    under 12 in it has the easier words. Words keep their accents (Pelé), as the dial's fonts
    have them (2026-12-15).
  - The big screen shows the leaderboard, the team, the describer, the countdown and whether
    the bail is still there, and never the word while a turn is played. Once the turn is over
    it may show the last word (owner, 2026-12-14), as the phones do; `tools/monkey` checks both.
  - Engine support, because other games may want it (engine 0.6.0): the first at the table
    adds people who have no phone, by name; and a game may ask for the knob to be passed to
    someone (`knob::pass()`), which is confirmed with a tap when they have it. The first at
    the table is someone the engine treats a little differently: `knob::host` to a game.
  - A seat is never given up, so someone seated by mistake stays until the table empties
    (`BACKLOG.md`).
