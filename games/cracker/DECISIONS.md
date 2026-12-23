# Christmas Cracker: decisions

What every game shares is in `CLAUDE.md`. Read this before changing the game.

- **Christmas Cracker** (owner, 2026-12-22: "No names needed. Just a knob. Pass it along; ask
  a trivia question; do a charade; describe it without saying it; silly joke; curling red
  fish"). The knob is passed along the table, and whoever takes it has pulled a cracker:
  one of seven kinds, and they do what it says. No names, no phones and no scores. The owner
  and his family write the jokes, Codex makes the art and the fish's films, and the builder
  built the game.
  - **There is no pulling: it goes straight in** (owner, 2026-12-22: "Don't need it, go
    straight in"). The builder had offered a twist to pull the cracker. Taking the knob is
    the pull, and whoever starts the game has the first cracker with nothing to do first.
    Nobody is chosen to go first, as there are no names to choose from.
  - **No time limit** on a charade or a describing (owner, 2026-12-22). The table decides
    when it has been guessed.
  - **Trivia's questions at every level** (owner, 2026-12-22: "the 1s are almost pointless
    alone"), **without the categories about one film or programme** (owner, the same day,
    of the builder's list): Harry Potter's two, Friends' two and Gavin & Stacey's two. Why:
    a fiendish question about a programme the table didn't choose is a dead turn. The four
    answers are shown for whoever holds the knob to read out, and a tap marks the right
    one, so a question that leans on its answers can be asked.
  - **Charades are films, television, books, songs, and plays and musicals** (owner,
    2026-12-22: "Include tv. What else is normal for charades here. Maybe 200 then?"), 200
    of them, not only Christmas ones. The builder drafted them and the owner has not yet
    read them through. People and sayings are left out: they have no agreed gesture, and
    Round the Houses has people.
  - **The fish has seven films, one for each fortune** (owner, 2026-12-22), which Codex
    made the same day. A pack without them tells the fortune in words alone.
  - **The fish is set going by a twist, with the knob resting on an open palm** (owner,
    2026-12-22: "place the knob on your open palm and spin the knob to activate"). It was
    a palm laid on the glass, which hid the film, so the knob had to say "Now lift your
    hand" and wait two seconds, and which the panel might not have felt at all. Why: the
    cellophane fish lies on an open palm, and a twist is always felt. Any twist does it,
    either way, a tap does nothing there, and which fortune comes is still the knob's
    choice at random. Those three were the builder's.
  - **About 50 jokes** (owner, 2026-12-22), which the owner added on 2026-12-22, after
    the builder's first eight, which he kept: 58 in all.
  - **It comes second, after Yule** (owner, 2026-12-22): its `order` is 15.
  - **The paper crown** (owner, 2026-12-22): whoever pulls it "becomes Christmas royalty
    and announces one silly rule for the whole table. The fun comes when the next person
    tries to carry on with a perfectly ordinary trivia question." A gold crown, "By royal
    decree…", the rule, "Until the next crown", and one tap passes the knob. The decree
    starts at once, so a rule about passing covers that very handover. One decree is in
    force at a time and a new crown replaces it. "The table remembers it": there is "no
    enforcement, penalties or extra confirmation", the other crackers' screens stay as
    they are, and "nobody needs an actual paper hat". The ten in `decrees` are the owner's.
    New ones are "short and harmless", and none stops someone answering, depends on
    eating or drinking, singles out a guest or needs anyone to get up.
  - **The Christmas vote** (owner, 2026-12-22): "Everyone chooses between two alternatives
    and reveals their choice together. The holder gets a vote too." The two are numbered,
    with "On three, show 1 or 2", and stay up while the table argues. One tap passes the
    knob. "No electronic count, tie-break or correct answer." The twelve in `votes` are
    the owner's. Most "should work for someone aged six and someone aged ninety", and none
    is about the people at the table. A pair is a line, so it is never split.
- **A cracker is a joke and something else** (owner, 2026-12-22: "On Xmas day everyone gets
  a joke and a toy, so we'll do the same"). The something else comes first and the joke
  last, so a turn ends on the groan, and the joke is no longer a kind in the bag. Why one
  cracker with both, and not two dips each: the game knows no names, so it couldn't tell who
  had had their joke. That and the order were the builder's, which the owner took.
- **Charades are asked about at the start, and are out unless chosen** (owner, 2026-12-22:
  many charades "need you to get up and perform which a) some people don't like and b)
  might be disruptive to the lunch"). Whoever starts the game twists between Yes and No and
  taps. Starting on No was the builder's: a game can't tell whether a big screen is there,
  and Christmas lunch is what the game is for.
- **A cracker is pulled on the glass in a film** (owner, 2026-12-22: without one "it's not
  obvious what you're expected to do"). Codex makes five, so they vary: a classic, the damp
  squib, a deafening one, a tug of war and a posh one in glitter (`pull-<name>.bin`). Each
  ends on the cards' dark red, so its contents spill out onto the card. The film is
  watched, not worked, so "it goes straight in" still stands.
  - These were the builder's: one at random and not the same twice running; the knob taps
    at the snap, 1 second in and 1.5 for the tug of war, and only ticks for the squib; a
    tap skips the film; and a page isn't told what kind is out until it is. A game has no
    buzz to give the deafening one (`BACKLOG.md`).
- **The game has no pages of its own that say how it is played** (owner, 2026-12-22, after
  the first player played it and didn't know what she was supposed to do). The builder first gave it two
  pages before the charades question, which said again what its `how` file says, and the
  owner called that out as not DRY. They are gone: the knob rolls every game's `how` up its
  page in the games as credits (`CLAUDE.md`).
- **The question is "Play charades too?", Yes or No** (owner, 2026-12-22: the first player "didn't know
  what the heck we meant about Charades. In or Out? What?"), with "You get up and act out a
  film, a book or a song" under it. The words were the builder's.
- **Each card says what it is, and under that how to tell the room** (owner, 2026-12-22:
  "Each thing then needs to announce what it is and how to tell the room"). The words were
  the builder's.
- **The builder's choices, which are the owner's to overrule** (2026-12-22):
  - The kinds other than the joke come from a bag of one of each, so they come evenly and never the same kind
    twice running. Within a kind nothing comes again until all of it has, from one evening
    to the next (`games/sdk/deck.h`).
  - The words to describe are all of Round the Houses' lists, the easy ones too.
  - The crown and the vote are kinds in the same bag, so each is one cracker in seven. The
    knob keeps nothing of a decree: it shows it once, which is all "the table remembers
    it" needs. A vote's two options are written at one size, the largest the longer of
    them fits, so that neither looks the favourite. A decree is 70 characters at most and
    a vote's option 32 (`prepare-pack`).
  - The fish's fortunes are the slip's from a real cracker: a moving head is jealous, a
    moving tail indifferent, head and tail in love, curling sides fickle, turning over
    false, motionless a dead one and curling right up passionate. Which comes is the knob's
    choice, at random.
  - A page is told what kind of cracker is out and nothing that is in it, so the table can
    see whether to guess, answer or groan, and a phone can't read a charade.
  - The briefing on a page never shuts, because it shuts at a game's first go-ahead and
    this game asks for none (`BACKLOG.md`).
- **A charade's title and the thing to describe hide themselves** (owner, 2026-12-22;
  `games/sdk/secret.h`): "that's when they put the knob down and then everyone can see
  what's written there". They are shown for 6 seconds with a ring round the edge running
  out, then a blind comes down with a tick. A swipe lifts it for 3 seconds, and so does a
  twist (owner: "Swipe and twist both"). A tap still says it was guessed. Those two kinds
  only (owner): the rest are for the table, or hide their second half until a tap already.
  - It is a header in the SDK and not the engine's (owner), as the spinner is, so it needs
    no new firmware. How Much of a Knob?'s secret score is the likely second user.
  - A hit area was weighed and not used: the look and "it's guessed" would both be taps, so
    a miss would end the charade.
  - These were the builder's: the dial says "Swipe up" and a swipe any way lifts the blind,
    because a round knob is rarely held straight; a twist is two clicks the same way within
    a second, and none counts for a second after it hides, because a hand on the ring twists
    it as the knob is put down; the twist is not mentioned on the dial, and is there for a
    controller, which can't swipe; and the times, to be tuned on the knob.
- **What the engine gained for it** (2026-12-22, engine 2026.12.7): the knob passed on with
  no name (`knob::pass(on)`: "Pass the knob to the next player", which was "Pass the knob on" with
  the "on" where a name goes until the owner called it nasty the same day), and a game playing a film from its own
  pack (`knob::film()`, the Get Ready's film format, which `tools/countdown <video> <file>`
  makes). A knob needs that firmware to play the game: an older one doesn't load it.
- **The vote is called "Would you rather…?"** (owner, 2026-12-22, from the first person to
  play it: "Vote on…" was confusing, and that is the game's name everywhere else). The pack's
  file and the code still say `votes`.
- **A charade or a word that is no good to whoever has it is swapped with a swipe, while it
  still shows** (owner, 2026-12-22, after someone was given "Ganges" to describe and didn't
  know what it was). Why not a meaning for each word: there are over a thousand and none are
  written. Once it has hidden, a swipe is a look at it again, as before.
- **"Would you rather…?" is answered with hands, not fingers** (owner, 2026-12-22, after
  playing it): "Read both out, then count to three", "Put one hand up for" the first "and
  two hands for" the second, and "1 … 2 … 3 …". The numbers 1 and 2 over the two are gone.
- **A swipe that swaps is called a skip, and the dial says any way does it** (owner,
  2026-12-22: the practice's film shows a swipe up, and the words didn't say that any swipe
  skips). "Swipe any way to skip" was the builder's, as the longest that clears the ring.
- **A hold on a cracker asks whether to stop** (owner, 2026-12-22: someone may hold "their
  finger on a question to keep their place in a reading text"). The game does nothing with
  a hold there, so the engine asks "Abandon game?" (`engine/stopping.h`), which the owner
  had worded so for every game the same day, with "Carry on" and "Abandon it", the builder's. A hold
  still leaves at once from "Play charades too?", which was the builder's.
- **A practice deals from the middle of what is left in each deck** (2026-12-22, the
  builder's, in `games/sdk/deck.h`), after the owner had the same joke in a practice and
  then first in the game. A practice keeps nothing, so the game opened each deck where the
  practice had.
- **There are 48 crowns and 50 "Would you rather…?"** (owner, 2026-12-22: "about 40-50 of
  each"), where there were 10 and 12. The builder wrote the new ones and the owner has not
  read them.
