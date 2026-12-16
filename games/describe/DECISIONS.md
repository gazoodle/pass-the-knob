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
- **Two people play each for themselves** (owner, 2026-12-15, confirmed 2026-12-16 and built
  that day; feedback of 2026-12-15, section 6). Asked whether two should play as one pair
  against a shared score, the owner said: "No, it's for individuals and the asker marks the
  guesser." So each describes to the other in turn and marks what they get, as a quizmaster
  does. Why: the owner and one other adult wanted to play alone together, and the game refused.
  - With two, only whoever guesses scores. That was the builder's choice and is the owner's
    to overrule. Why: a quizmaster's average of one turn is what the other has just scored,
    so the two would be level for ever. It leaves a describer nothing to gain by describing
    well, which the builder took as acceptable in a game played for fun.
  - Fewer than four can't be two pairs, so their phones offer no partners.
- **The two in a turn put their phones down, and everyone else may see the word** (owner,
  2026-12-15, feedback section 6; built 2026-12-16). The describer's and the guesser's phones
  show one card each with nothing to press, from when the knob is theirs to the turn's end.
  Everyone else with a seat is told the word, which their page covers until they ask and
  covers again for each new word. Whoever guesses, a phone with no seat and a big screen are
  never told it while it is described, and `tools/monkey` checks that. Every page shows the
  words guessed so far. This reverses the ruling of 2026-12-14 above that the word is never
  shown during a turn. Why: both players kept looking at their phones, the owner wanted the
  rest of the room to have the humour of knowing, and a phone lying open beside the guesser
  must not give it away.
- **A describer skips as often as they like, for no points** (owner, 2026-12-16, built that
  day; it was one skip a turn). Why: a describer who couldn't get a word across had nothing
  to do but wait for the clock once the one skip was spent.
  - A skipped word, and the one showing when the time runs out, go back among those still
    to come, and no page says what either was (owner: "they are still in the pool so other
    players can get them and the reveal would lose them from the corpus"). This reverses
    two rulings of 2026-12-14 above: that a skipped word and the last word count as out, and
    that the pages may show the last word once the turn is over. The dial no longer says
    "It was …" either, which was the builder's reading of the same reason. Everyone not in
    the turn may still have seen them behind the covered word.
  - The dial says both actions before a turn and during it: "✔ Tap: got it" and "❌ Swipe:
    skip". A word that has shown for 10 seconds (`stuck_ms`) has the skip drawn larger, in
    two colours by turns.
  - A tap within 0.7 seconds of a new word counts for nothing (`dead_ms`), so a double tap
    or a stray thumb gives no point. The owner raised a tick to press in place of a tap
    anywhere, and took this instead, with the tick as a label. Both numbers are the
    builder's, to be tuned at a table.
- **A big screen shows a turn as a stage** (owner, 2026-12-16, built that day): the two in the
  turn stand large in the middle with the turn's score between them, which pulses at each
  point. Whoever guesses says each word in a bubble as they get it. Everyone else wanders
  below as in the lobby, and what they shout, think or nudge is a bubble by them. Their
  phones have the lobby's box to say it from and a nudge for each of the two. The floor and
  the portraits are the kit's (`Floor`, `Portrait` in `web/kit/Lobby.jsx`). Why: the owner
  found the big screen "oddly showing the last word as if it were the word being described",
  and wants a big screen to show a game's progress as boldly as the Get Ready shows the
  time, above all where two play and many watch, who barrack anyway.
- **Between turns the knob's hand-over moves the game on** (owner, 2026-12-16, built that
  day), with no go-ahead and nothing to press on a phone. The go-ahead is still asked for
  to start the game and to play again.
  - With a marshal about, the turn's end sends the knob straight to whoever describes next,
    with what the turn scored at the top of the pass screen. Their hold takes it (`CLAUDE.md`)
    and their tap starts the turn. The marshal finishes the game from their phone.
  - With no marshal about, the dial shows the result and waits: a tap goes on, and a twist
    and a tap finish the game. Why: the finish needs somewhere, and a twist on a knob in the
    air must not choose it.
  - A quizmaster who keeps the knob taps to go on.
  - The big screen counts the turn's skips, so the table can see who swipes (owner).
- **Still as they were** (2026-12-16): the adjudicator, and asking and accepting partners.
  The feedback recommended dropping both, and the owner has not said.
