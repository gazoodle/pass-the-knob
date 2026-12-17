# User feedback, 2026-12-15

The owner and one other adult played the knob in a lounge on 2026-12-15, with phones and a
big screen: Trivia, Starts With…, Round the Houses and the horse race. This is what they
reported, what the code showed when it was checked the same day, and what was recommended.
Nothing here is built yet. Each section is a piece of work that can be taken on its own;
the decisions still owed are listed at the end.

"The second player" below is the owner's fellow player, who isn't named here.

## 1. Passing the knob

**Reported.**
- (1a) The owner twisted the knob while passing it, the game was waiting for a twist, and
  it acted on it. Passing should lock the knob so it reacts to nothing until an unlock
  gesture, perhaps a hold then a twist.
- (1b) The owner's knob has no battery, the power cable came out, and that was that. The
  recovery is needed.

**Found.** Only Round the Houses and Starts With… ask the engine for a pass (`knob::pass()`,
`engine/passing.h`). Everywhere else the knob changes hands informally and the game stays
live while it is in the air. What the pass screen does with a twist was not checked.
The table already survives a restart (`tmp/table`); carrying a game on does not
(`BACKLOG.md`, "Carrying on after the power is lost").

**1a was built on 2026-12-16** (`CLAUDE.md`, "A passed knob is locked"), and not yet tried on
the knob. Games that hand the knob over without asking the engine for a pass are as they were.

**Recommended.**
- The engine's pass screen ignores everything but a hold of about a second, shown by a ring
  filling, and every game uses it wherever the knob changes hands. A hold is one action a
  six-year-old can be shown; hold-then-twist is the fallback if a gripping palm sets the
  hold off on the real knob.
- Recovery: the engine's "carry on?" at power-up, and each game keeping enough to resume.
  The long games first (Trivia, Starts With…, Round the Houses, Yule); a horse race or a
  round of Ravenous Raptors may start again at the current race. Scores, medals and the
  marshal should come back too.

## 2. Where to look: phone, big screen or knob

**Reported.** Half the time neither player knew whether to look at a phone, the big screen
or the knob.
- (2a) Trivia: both read the question on the big screen and then looked down at the phone,
  where the answers were hard to find. Only while a big screen is showing, the phone's
  answers become a 2 by 2 grid of big buttons, each with its letter A, B, X or Y large in
  the middle and the answer in smaller type under it, so it is obvious that you read on the
  big screen and choose on the phone.

**Recommended.** A rule for every game: at any moment each device either takes input or
says where to look, and a phase has one place to act. Sections 5 and 6 are the same
problem. Build 2a as asked; a phone with no big screen open keeps today's layout.

**2a was built on 2026-12-16** (`games/trivia/DECISIONS.md`; `?mock=pad` shows it), and not yet
played by people. The rule for every game is not started.

## 3. Trivia's reveal

**Reported.**
- (3a) Neither the big screen nor the phone made clear which answer was right. Make it twice
  the size of the others, push them aside with an animation, and fill it with colour. A
  mock-up was asked for.
- (3b) It wasn't obvious who voted for what: put each person's name and selfie by the answer
  they chose.
- (3c) Animate the names and selfies to their answers first, then expand the right one, so
  everyone is watching.

**Recommended.** One sequence: answers lock, portraits fly to the answer each person chose, a
beat, then the right answer grows and fills while the others shrink and dim, with "+1" on
those who got it. The reveal shows for 6 seconds now and may need 8. The mock-up is a
made-up state in `games/trivia/web/src/mock.js` with the animation, to be judged on a
television before the real page is changed.

**Done on 2026-12-15** (`games/trivia/DECISIONS.md`): the owner judged the mock-up "much
better", and it is now the reveal. Not yet played by people.

## 4. The Get Ready

**Reported.** The countdown was excellent, with no issues at all. Nothing to do.

## 5. Starts With…, and the battery

**Reported.**
- (5a) Play was mostly clear. When "O" came up beside the countdown bar it looked like time
  remaining, not the letter. Put the letter in a Scrabble tile: a slightly rounded rectangle
  in an off-white ivory.
- (5b) The second player had no idea what was happening at marking: they didn't understand
  the challenge, and once they did challenge they were also holding the knob, which
  confused them completely (section 2).
- (5c) After challenging they didn't know they then needed the knob, or that a twist
  switched between valid and invalid. They handled it gingerly because the development
  knob's cable kept coming out.
- (5d) 600 mAh batteries have arrived; their connectors arrive on 2026-12-16.
- (5e) Battery life: being held at 100% is bad for a cell, so find out how the board manages
  charging and whether that can be controlled; know how much charge is left, to say when
  to recharge, give warnings during play and show the charge state. Needs work on the
  device and Waveshare's documentation and schematics.

**Found.** The firmware reads one voltage on GPIO 1, through a divider of two that nobody
has checked with a meter, and maps 3.3 to 4.2 V onto 0 to 100% in a straight line
(`os/main/battery.cpp`). It reads no charger status, so a charging cell shows as
"Battery". Idle only dims the screen: the knob never sleeps and the second chip's access
point is always on (`BACKLOG.md`).

**Recommended.**
- 5a: the ivory tile, on the dial too, where an "O" inside the countdown ring has the same
  problem. **Built 2026-12-16**, with the whirl made random (`games/startswith/DECISIONS.md`).
- 5b and 5c: take the knob out of marking. A challenge becomes a vote on the phones:
  everyone but the answer's writer taps Allow or Disallow, and the majority decides; the
  big screen shows the challenge and the count. This overrules the owner's ruling of
  2026-12-15 that the table's decision is a twist and a tap on the knob, so it is the
  owner's call. **Chosen by the owner and built 2026-12-17**, with an open vote that is
  final, one "Challenge an answer" button, a wait of 15 seconds on each question that
  "Looks fine" from everyone ends, and the kit's pulse for what waits for someone
  (`games/startswith/DECISIONS.md`).
- 5e, in this order: read the schematic for the charger chip and whether its enable or
  status pins reach a GPIO, because only that says whether charging can be limited at all.
  If the charger is fixed at 4.2 V with no control, software can't limit it. Either way:
  confirm the divider with a meter, use a cell's discharge curve in place of the straight
  line, measure the draw with a cell fitted, then a low-battery warning on the dial and the
  marshal's phone, and real sleep when idle.

## 6. Round the Houses

**Reported.**
- (6a) The two players wanted to play alone together, and the game wouldn't allow it.
- (6b) They added a made-up third player, which was nasty on a phone (remembering the `?`
  to do it). Support two or more.
- (6c) Both kept looking at their phones. While a pair is describing and guessing, their
  phones should clearly say "Put your phone down now and listen to <name>, who is
  describing" or "Take the knob and describe the thing to <name> without saying it", and
  be as good as disabled so they don't distract.
- (6d) It is for fun, not a military process: keep it simple.
- (6e) The big screen shouldn't just sit there. Everyone not in the turn is told the word
  being described, for the humour, behind a spoiler they must tap to open, so an open phone
  beside the guesser doesn't give it away.

**Found.** It needs two pairs (`fewest_pairs = 2`) or three people each for themselves
(`fewest_alone = 3`), in `games/describe/game.h`.

**Recommended.**
**6a, 6b, 6c and 6e were built on 2026-12-16** (`games/describe/DECISIONS.md`), and not yet
played by people. The same day the owner asked for skips without limit and a livelier big
screen, which are built and recorded there too. 6d is still the owner's to decide.
- 6a and 6b: two people play as one pair, taking turns to describe, against a shared
  score to beat. **Overruled by the owner on 2026-12-15** (`games/describe/DECISIONS.md`):
  two play each for themselves, and whoever describes marks the guesser.
- 6c: the pair's phones show one full-screen card each during a turn, with no controls.
- 6e: the word behind a tap on everyone else's phone, covered again for each new word. The
  big screen can't show it, because the guesser can see the big screen; it shows the pair's
  portraits, the clock, and each word popping up once guessed. This reverses the ruling of
  2026-12-14 that the word is never shown during a turn, and `tools/monkey`'s check becomes
  "never on the guesser's phone or a big screen".
- 6d: drop the adjudicator and the asking and accepting of partners. Pairs are whoever sits
  together, and the marshal can swap them. The owner may want more cut.

## 7. The horse race

**Reported.** Two cups. In the second there were hurdles, as the owner expected; the second
player didn't know what to do, but either way they did nothing: both sailed through with
no penalty. The owner pressing L and R together did nothing.
- (7a) The riders' faces on the horses were fun but hard to see.
- (7b) The second player asked whether races always run left to right. Could there be an
  oval too, with outer lanes longer, dealt with by scaling each horse to its lane's length
  or by everyone moving to the inside at the first bend? Not right to left, which would
  only confuse.

**Found, by reading the code (not reproduced).** The rules do stop a horse at a hurdle
(`games/horserace/game.h`). The phone sends a jump whenever one button goes down while the
other is still held (`games/horserace/web/src/main.jsx`, `Hooves`). Two thumbs galloping
overlap on nearly every press, so each burst of strides carries a jump and the horse
clears a hurdle the moment it arrives. A deliberate L and R together then had nothing left
to jump.

**Recommended.**
- **Done on 2026-12-15** (`games/horserace/DECISIONS.md`): a race with hurdles has a Jump
  button above Left and Right, lit while the horse waits, and a press of both no longer
  jumps. A controller jumps with A. Played through in `tools/sim` and on the knob as a pack;
  not yet ridden by people.
- 7a: lanes grow to fill the screen when the field is small; three horses on a television
  have room for far bigger faces.
- 7b: `BACKLOG.md`. It redraws the whole track for looks and makes the faces smaller.

## 8. Knobs given as presents, and updating them

**Reported.** The second player worried about updates, given what this session found. The
knobs go out set to update themselves on the friend's home Wi-Fi, so that has to be proved.
- (8a) No need to test a factory-fresh knob with a full first download, only "pull the build
  from the remote address".
- (8b) Casa Mia has a fake git host that stands in for GitHub's release endpoint, so the
  code can be tested here and will work when the address becomes GitHub's.

**Found.**
- Fetching from a GitHub release was tried on 2026-12-13 and failed on GitHub's redirect,
  whose address is longer than the HTTP client's 512-byte buffer. Mended on 2026-12-15 in
  Knob OS 0.29.2, with the pack fetch made to follow redirects too (`BACKLOG.md` says how it
  was tried).
- Casa Mia's `tools/fake_git_host.py` (and `~/Documents/Source/fake-git-host`) is a
  `git daemon` for Home Assistant to clone from. It does not serve GitHub's release API or
  its downloads, so it doesn't fit the knob, which fetches a file over HTTP(S).
- A pack built for a newer engine fails to load on an older one.

**Recommended.** Do this before everything but the hurdle fix: it is what lets the rest be
mended after the knobs are given.
- Overruled by the owner on 2026-12-15: the builder proposed installing at power-up. A knob
  never updates by itself; an update is a page in the knob's round (`CLAUDE.md`, Releases).
- Also ruled that day (`CLAUDE.md`, Releases): the second chip's firmware comes through the
  S3, packs have versions, and every part has a dated version such as `2026.12.1`.
- Packs update with the firmware, firmware first, and a pack says the engine it needs.
- To test: a fake release server of about 30 lines of Python that answers as the API does
  and redirects downloads to a long address, as GitHub does. It proves the logic, not TLS;
  the buffer fault appeared only against the real GitHub, so the last test needs a real
  public release.
- Off before a knob leaves the house (`BACKLOG.md`): the development build, and fetching
  over plain HTTP.

## 9. Debugging, documentation, housekeeping and releases

**Reported.**
- (9) A debug endpoint: there is a log endpoint; expand it, or at least document the
  endpoints.
- (9a) The repository's documentation before it is public.
- (9b) Compact the agent files and clear out work already done.
- (9c) Issues, bug fixing and release management from here on, using what Casa Mia already
  has.

**Found.** The endpoints are `/log`, `/about`, `/config`, `/help`, `/face/<name>`, `/ws`,
`/card` (development builds), `/esp32/log` and `/esp32/update` (development builds), and
the second chip's own `/about` and `/update`. `CLAUDE.md` is 994 lines and `HANDOVER.md`
745, both read in every session. Casa Mia has issue templates (`.github/ISSUE_TEMPLATE/`),
`tools/versioning.py`, `tools/release.py`, a release workflow and `docs/releases.md`.

**Recommended.**
- One page documenting every endpoint, and a decision on which survive a release build.
  `/log` stays, so a friend can send it.
- Going public: a knob can't fetch from a private repository, so 8 needs this. Sweep the
  whole git history first for anything real (names, greetings, selfies in fixtures,
  playtest reports); if anything is there, publishing from a fresh history is the clean
  way out.
- Compaction: `CLAUDE.md` keeps what the repository is, the commands and the standing
  rules, and each game's decisions move to a file in its own folder. `HANDOVER.md` loses
  the history of how finished work was checked.
- Casa Mia's issue templates, versioning and release tool carry over nearly as they are;
  the workflow needs ESP-IDF and wasi-sdk in CI.

## Decisions owed by the owner

1. Do the Christmas knobs have batteries? With them, recovery (1b) can follow updates;
   on USB alone, it comes sooner. The owner, 2026-12-15: they might, and is working on it.
2. Answered on 2026-12-15: never by themselves. An update is a page in the knob's round,
   installed by two taps, a twist left and a twist right (`CLAUDE.md`, Releases).
3. Answered on 2026-12-17: a vote on the phones, built the same day.
4. Answered on 2026-12-15: no. Two play each for themselves, and whoever describes marks
   the guesser (`games/describe/DECISIONS.md`). Whether the adjudicator and the asking for
   partners go was not said.
5. Answered on 2026-12-15: this repository goes public.
6. Answered on 2026-12-15: `BACKLOG.md`.

## Suggested order

The hurdle fix (done); updates and the release build (8, built, with a real GitHub release
and 9a still to do); the Trivia reveal (3, done); Round the
Houses (6); Starts With… (5a to 5c, done); the pass lock (1a, tried on the knob by the owner and works, 2026-12-17); the battery (5e)
once the connectors arrive.
