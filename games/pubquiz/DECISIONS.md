# Pub Quiz: decisions

What every game shares is in `CLAUDE.md`. Read this before changing the game.

- **Pub Quiz** (owner, 2026-12-16; built the same day as `games/pubquiz/`): a new game in
  its own right, between Trivia and Round the Houses, and Trivia stays a separate game. One
  phone for each team and one knob for the room. The quizmaster reads the question aloud
  from the knob, the teams huddle and send one answer on their shared phone, and once those
  are in the knob shows the answer to the quizmaster alone, who describes it without saying
  it. Right unaided is two points, and right after the clue is one. Then the answer is
  shown, and the knob is passed on so that every team has a turn as quizmaster. Why: at
  Christmas an eight-year-old who knows all about dinosaurs should be able to win the
  family a point without a device of their own.
  - From CYD-Trivia (owner, 2026-12-16, `docs/game-ideas.md`): the quizmaster picks the
    category on the knob while the teams lobby for their favourite, a round is three
    questions, the quiz can be ended where it is with its scores when the food arrives, and
    from the final scores there is a rematch with the same teams.

The owner left open how answers are marked, who may answer after the clue and how the
quizmaster's team stays in the game. The rest of this file is how the builder settled those
and what else had to be chosen. The owner was told and has not yet played it, so all of it
is the owner's to overrule.

- **A team is a seat.** Its name is the name its phone joined with, and the marshal's own
  controls put a name right. The phone can go round the team as they like, because nothing
  is tied to who holds it. A phone that is nobody's team sits out, by its own button or the
  marshal's, before a game and between two. A phone that sits down part way through a game
  is out until the game ends.
- **Answers are typed**, 40 characters at most. Why: four choices would make the clue
  pointless.
- **The knob marks what it can, and the quizmaster rules on the rest.** An answer that is
  the same as the right one, once case, accents, punctuation, a leading "the", "a" or "an"
  and "and" are set aside, is right with nobody asked (`plain()` in `game.h`). Every other
  answer that isn't blank comes to the quizmaster on the dial, each with the right answer
  above it: a twist chooses Wrong or Right, Wrong to begin with, and a tap marks it. A
  team's second answer is only ruled on if its first was not right. Why: "Oberndorf bei
  Salzburg" is right and no rule of spelling says so, and whoever read the question is the
  natural judge.
- **After the clue every team but the quizmaster's may answer again, or stick.** A first
  answer that was right is two points whatever comes after it, and no phone is told it was
  right until the reveal.
- **With two teams, the one with the knob only asks** (owner, 2026-12-21, who agreed the
  builder's suggestion; `answers()` in `game.h`). The two ask each other a round in turn,
  and each answers as many questions as the other. Why: with two people a team is one of
  them, who could not read a question out from the knob, type an answer on a phone and then
  give the clue. It may be what confused the four who played as four teams on 2026-12-20,
  and with more than two teams it is still as below. Tried in the tests and not played.
- **The quizmaster's team answers unaided, with the others, and has no second answer.**
  Their quizmaster hasn't seen the answer until the unaided answers are closed, so the two
  points are fair, and the one point after a clue their own teammate gives would not be.
- **The clue is skipped** when no team could gain by it, which is when every team that
  may answer again was already right.
- **The times** are 60 seconds to huddle and 45 for the clue (`huddle_ms` and `clue_ms`,
  to be tuned at a table). Each ends early when every team it waits for has answered or
  stuck. It waits for every team, page open or not, because a phone's page closes when its
  screen locks, and the clock is what bounds it. An answer typed and not sent is sent as
  the time ends.
- **No Get Ready.** The clock starts on the quizmaster's tap, once the question has been
  read out, so everyone is already waiting for it. Nobody's page shows the question until
  that tap.
- **A game is each team as quizmaster once, twice or three times**, once unless the
  marshal chooses otherwise, or a twist of the dial with no marshal. Three teams and once
  each is nine questions.
- **The pass is the go-ahead between rounds**, as in Round the Houses
  (`games/describe/DECISIONS.md`). Starting and the rematch ask everyone. Between
  questions the quizmaster's tap moves on.
- **Ending early** is the marshal's "End the quiz here" on their phone, between questions
  and once one has been asked, or the last entry of the dial's categories. The scores then
  are final and give medals. The engine's long hold still stops the game with none.
- **The rematch** keeps the teams and the length, resets the scores and passes the knob to
  the team after the last quizmaster.
- **The questions are Trivia's, asked open** (`games/trivia/make-questions --open`, which
  `prepare-pack` runs). Those that only work with the choices in front of you, which say
  "of these", are left out. So are those with two answers, such as a true or false (owner,
  2026-12-17). Why: one is a coin toss that the clue can't help with. Questions added to
  Trivia reach Pub Quiz when its pack is next built. Pub Quiz deals from its own decks, so a question asked in
  Trivia may be asked here too. It takes no notice of a question's level or of anyone's
  age. Why: a team has grown-ups on it.
- **A big screen** shows the room what the phones show, without an answer box: the
  categories on offer, the question once it has been read, who is still conferring, and at
  the reveal every team's answers with what each won.

## After a pub, 2026-12-19

Four people played it as four teams and gave up, confused (owner, 2026-12-20).

- **The quizmaster still moves with the knob, and is not the marshal** (owner, 2026-12-20:
  the marshal is whoever's knob it is, and a quizmaster is a part in one game).
- **One slip in an answer's spelling is right** (`slip()` in `game.h`). Why: "Micheal
  Jackson" won nothing. This overrules the builder's choice that "Hummingbirds" was not
  "Hummingbird".
- **A ruling needs a twist before the tap.** Why: a tap alone marked a team wrong.
- **The marshal overrules a mark while the answer shows**, from their phone (`overrule()`).
- **Going on from an answer is a go-ahead**, the marshal's, or the knob's tap with no
  marshal, in place of the quizmaster's tap. Why: "someone moved the game on".

Played by four people in a pub on 2026-12-19, before the changes above. In `tools/sim` a table of three played a game
of nine questions through on real pages on 2026-12-16, with a rematch and an early end.
