# Brief: a practice round in every game

Written 2026-12-22 for a fresh session that builds this in one go. Read `CLAUDE.md`,
`HANDOVER.md` and each game's `DECISIONS.md` first: this brief adds to them and repeats
nothing in them.

## Why

The first player played several games on the knob alone on 2026-12-22, with nobody explaining. She was
still unsure how Christmas Cracker went after reading its instructions, and asked for "an
open or example round so that everyone could become familiar with how to play", in every
game, with the knob "much more involved in each step, with prompts and confirmations and
simple video help". The owner agreed and asked for it in all twelve games.

Knobs are given as presents on Christmas Day, where nobody who knows the games is in the
room. A release must not break a Knob that works today (`CLAUDE.md`, "Knobs are with other
people now").

## What the owner has ruled

- Every game has it, not only Christmas Cracker.
- It is a round played in the open, so that the table learns by doing it once.
- The knob prompts at each step and waits for a confirmation.
- The help films are used where they fit. The first player liked the film of a finger held on the
  screen.
- Until a timer has started or an answer or clue has been revealed, every action can be
  undone, and the knob says so.

Everything below this line is the builder's proposal, for the owner to overrule.

## The design proposed

**The practice round is the engine's, and a game says only what to say at each step.** A
game that had to build its own practice mode would be twelve different ones, and the owner
has ruled many times that what two games share is built once (DRY).

1. **Asking.** When a game is started from its page, the engine asks "Practice round
   first?" with Yes and No, drawn with the shared choice (`games/sdk/choice.h`, `pair()`,
   moved into the engine if the engine needs it). It starts on Yes the first time a game is
   played on this Knob and on No after that, which is kept in `state/` as the accepted
   "What next" is. The marshal's "Start" on a phone asks the same on that phone.
2. **A game is told.** `knob::practising()` is a new native. A pack built against it must
   still load on a Knob whose firmware lacks it: check what WAMR does with an import the
   engine doesn't have, and if a call to it fails the game, make the SDK's wrapper safe
   before any pack uses it. A new firmware must still run every old pack.
3. **Nothing counts.** While practising, the engine drops what would otherwise last:
   `score()`, `scored()`, `finished()` and medals, `save()` (so a deck does not move on and
   the practice question is not used up), and the records of finished games. The game
   needs no code for this.
4. **Coaching.** A game calls `knob::coach("words")` whenever its step changes. While
   practising, the engine shows those words on the dial in a band, and every phone and big
   screen shows them through the kit, with "Got it" as a go-ahead (the engine's own:
   `knob::go_ahead()`), so the step does not begin until the table has read it. Outside
   practice the call does nothing. A step that starts a timer says so in its words, and
   the timer starts only after "Got it".
5. **Slower.** A game's timed steps are given twice their length while practising, by the
   engine scaling what the game passes to `countdown()` and `get_ready()`, if that can be
   done without the game's own clock disagreeing. If it can't, each game doubles its own
   through one SDK helper.
6. **Ending.** A practice is one round, or one turn each for at most three people, as the
   table below says. When the game reaches the end of that, it calls
   `knob::practised()`, and the engine shows "That was the practice. Play for real?" with
   Yes, Again and Leave, and starts the game afresh for Yes.
7. **The dial says "Practice"** at the top of every screen while it lasts, and phones and
   big screens say it in the kit's bar.

## What a practice round is in each game

`games/<game>/how` is what each game already says of itself. The coaching words are new,
and the owner approves them.

| Game | The practice | Steps the knob coaches |
|---|---|---|
| Would I Lie to Yule | One question, with the bluffer shown to everyone afterwards. | Picking a question. Reading your secret instruction. Telling the stories in turn. Voting. The reveal. |
| Horse Race | One short race with no hurdles, then one hurdle on its own. | How to gallop on a phone and on the knob. Jumping. |
| Ravenous Raptors | Thirty seconds with the food going slowly. | Turning the head. Munching. Breaking a fence. |
| Round the Houses | One turn of three words, with the words shown to the whole table on the big screen and phones. | Choosing a partner. Describing without saying it. A right guess, and a skip. Passing the knob. This is where the describer learns what to do, which the first player asked for. |
| Starts With… | One letter and three questions, with twice the time. | The spin. Writing answers. Going through them. A challenge and the vote. |
| Trivia | Two questions that don't count. | Picking a category. Answering on a phone and on the dial. The reveal. |
| Pub Quiz | One question. | Choosing the category (it is chosen, not read out). Reading out. Typing an answer. The clue. Marking Right or Wrong. |
| How Much of a Knob? | One behaviour, with the secret score shown to the table as it is set. | Reading it out. Setting the score. Passing. The table's guess. The reveal. |
| Hot Potato | Three tasks with no fuse, then one with a short fuse that everyone can see. | Doing a task. Passing. What the fuse does. |
| Well, Somebody Did | One question. | Answering in secret. Phones down. Agreeing a number on the knob. The reveal. |
| Christmas Cracker | One cracker of each kind in turn, with no pull film after the first, and charades shown whether or not they were chosen. | The pull. What each thing is and how to tell the room. The joke. Passing on. |
| Noughts and crosses | None. It is one person against the knob. | |

## Also for this session

- **One "already asked" list for the three games that ask the same questions.** Trivia,
  Pub Quiz and Christmas Cracker each keep their own place in the same 2,475 questions, so
  a question seen in one can come again in another. Each game's `state/<game>/` folder is
  its own (`knob::save()`), so sharing needs engine support: one place per category that
  all three deal from. The owner felt repeats on 2026-12-22 and wants it fixed.
- **Going back.** The first player chose a Pub Quiz category and wanted to back out, and said that
  not being able to made her anxious. The owner ruled that every choice that is not a
  reveal can be undone with a swipe to the right, shown by words or by a "<" pulsing at the
  left edge of the glass, and that the knob says so. It is not built. It needs each game's
  rules to take a step back (a category picked returns its questions to the deck, for one),
  so build it once: the engine draws the "<" and hears the swipe, and a game says whether
  a step can be undone and undoes it, as `knob::Before` already does for the marshal's
  step back. Pub Quiz's and Trivia's category, and Christmas Cracker's charades question,
  come first.
- **The help films still not played**: `help-twist.bin`, `help-tap.bin`, `help-swipe.bin`
  and `help-pass.bin` in `console.pack`. They are not wired. The coaching above is the natural place for them: a
  step that asks for a twist plays the twist film beside its words.
- **How Much of a Knob? failed to load on the development Knob** on 2026-12-22 with a red
  message beginning "WASM", and the second try restarted the Knob. The pack on the Knob was
  byte for byte the one built, and it plays on this computer. The log was lost. If the
  owner has not reproduced it by then, ask him to, and read `/log` at once.

## How to work

- `tools/test`, then `tools/monkey` for twenty runs, then `tools/screens` and look at every
  new screen, before anything goes to a Knob. Add the practice round to what `tools/monkey`
  plays, and check that nothing is scored or kept by one.
- `tools/sim` plays it with phones in browser tabs. `tools/playtest/run --game <name>` has
  invented people meet it for the first time, which is the test that matters here.
- The owner's standing permission to push to the development Knob was suspended and given
  back once on 2026-12-22 while someone was playing. Ask before the first push.
- Nothing is committed without the owner asking. There is uncommitted work in the tree
  from several sessions: leave what you didn't write.
- Bump versions with `tools/version bump`, and add a `CHANGELOG.md` line for what a Knob's
  owner would notice.

## What was built (2026-12-22)

All of it but the last item of "Also for this session", in one session, and none of it tried
on a Knob or by people. `tools/test` passes, `tools/monkey` plays the practice round and
found nothing in twenty runs, and the new dial screens and pages were looked at in pictures.

- **The practice round** is `engine/practice.h`, with `games/sdk/practice.h` for a game and
  `web/kit/Practice.jsx` for a page. Every game in the table above has one.
- **The shared list** is `games/sdk/asked.h`, kept in `state/shared/`.
- **Going back** is `engine/back.h`: Trivia's and Pub Quiz's category and Christmas
  Cracker's charades question.
- **The help films** of a twist, a tap, a swipe and a pass are played in a practice, before
  the words about that step (`knob::coach(words, film)`).
- **How Much of a Knob?'s failure to load** was not looked into: it needs the owner to
  see it again and `/log` read at once.

Where the build differs from the plan above, and the choices that were the builder's, all
for the owner to overrule:

- A game says it has a practice by exporting `practise()`, and the engine asks about it
  only then. So a pack and a firmware of different ages still play together, and Noughts
  and crosses is never asked about.
- Timers are doubled by the engine and not by each game: the game's clock runs at half
  speed while a countdown of its own runs, and stands still while the Knob's words are read.
- "Got it" is a tap on the Knob, always, or the marshal's phone. It is not everyone's
  "I'm ready", which would be a go-ahead at every step.
- The words are the whole dial until "Got it", not a band over the game's screen. Each
  thing is said once in a practice. 160 characters is the most.
- The question is "Practice round first?", with Yes chosen the first time a game is
  played on a Knob and No after that (`state/console/practised`, which a factory reset
  clears).
- Scores are shown in a practice and never become medals or records. Nothing a game saves
  is written, so decks don't move.
- What a game keeps secret is told this once (owner, 2026-12-22: "this is an open round
  practice ... otherwise how can you practise?"). The knob's words say what was set in How
  Much of a Knob? before the table guesses, and who the bluffer is in Would I Lie to Yule
  before the stories. In Round the Houses a big screen shows the word as the describer's
  speech, and with no big screen the word is where it always is, on the phones of those
  not guessing.
- How long each practice is: Trivia two questions, Pub Quiz one, Well, Somebody Did one,
  How Much of a Knob? one turn, Hot Potato three tasks with a ten-second fuse that is
  shown, Round the Houses one turn of three words, Starts With… one round of three
  questions, Yule one round, the horse race two races (the second has the hurdles),
  Ravenous Raptors 30 seconds, Christmas Cracker one cracker of each kind.
- Going back is by two things a game exports, `undoable()` and `undo()`, and no new call
  into the engine. A pick made on the dial is undone on the dial, and one made on a phone by
  "Change category" on that phone, which only Trivia has. In Trivia that is the three
  seconds of its Get Ready, in Pub Quiz while the quizmaster alone can see the question
  (not where the table shares the dial), and in Christmas Cracker while the first
  cracker's film plays, so a pack with no pull films has nothing to go back from.
- The shared list is a bit for each question by Trivia's number. Each game keeps its own
  deck as well, and takes first what no game has asked.
- The words the Knob says in each game were written by the builder and not read by the
  owner. They are in each game's `main.cpp`, in `coached()` or beside `coach(`.
