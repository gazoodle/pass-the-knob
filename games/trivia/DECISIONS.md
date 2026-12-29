# Trivia: decisions

## Phone-free trial, December 2026

With no active seats, start straight at category choice. Play two rounds of
five questions for one shared Knob score. Remembered seats alone do not
start a connected game. A new phone watches until the next question and
starts at zero. Earlier points stay with the Knob. A returning player
keeps their score. See the [table trial](../../docs/pick-up-and-play.md#test-at-a-table).

## Original multiplayer rules

The owner's rulings for this game, moved here word for word from `CLAUDE.md` on 2026-12-15. What every game shares is still there.

- **Trivia** (owner, 2026-12-15; built the same day as `games/trivia/`, engine 0.15.0, without
  teams, which are in `BACKLOG.md`): a multiple-choice quiz for the
  Christmas 2026 knobs, two or more players, each for themselves or in teams, the big screen
  optional. The owner chose its name, who picks the category, famous quotes, no go-aheads
  between questions and a pause. The rest was proposed by the builder in the same discussion
  and not objected to, so it is the owner's to overrule.
  - Everyone is asked the same question at once, on the phones, the big screen and the dial,
    and has 20 seconds (to be tuned), which ends early when everyone has answered. The big
    screen shows who has answered and never what, until the time is up (the reveal, below).
  - Four answers, one right. Why: a controller's A, B, X and Y are the four, a phone has them
    in a 2 by 2 grid, and the dial shows one at a time to twist through. Five wrong answers to
    a question would mostly be filler that gives the right one away. True or false is a
    question with two.
  - A right answer is a point, with no bonus for speed. Why: it would punish the child on the
    knob and anyone who reads slowly. Teams are scored as Starts With…'s sides are, by the
    average of their members, and medals go to people.
  - The category is picked by each person in turn round the table, on their phone, or on the
    knob when they have no phone, from every category that still has questions not yet
    asked, in a random order (owner, 2026-12-15; it was six of them at random, and the owner
    asked where the rest were). The order is random so that the first shown is not the one
    always picked. Why: everyone
    knows when their turn comes, and a child gets theirs.
  - A category may be picked again in the same game (owner, 2026-12-16; a category used to
    go once it had had a round). It goes for the rest of the game only when a round takes
    the last of its questions not yet asked, so none is asked twice in a game. Why: in play
    on 2026-12-16 someone wanted more of a category of 50 after ten of its questions, and
    it was no longer offered.
  - A game is 10, 20 or 40 questions, chosen by the marshal.
  - No go-ahead between questions. Anyone may pause the game for a break, and it waits until
    everyone is ready again, so it waits for whoever went. A pause takes effect after the
    current question, so a question can't be looked up during one. The pause belongs to the
    engine, beside its countdown (`engine/countdown.h`), so every timed game has it.
  - A child plays on the knob or on a controller the marshal gives their seat. Their choice
    can be seen as they twist, and that is accepted.
  - Quotes are famous ones, asked as categories of the same format ("Who said it?", "Finish
    the line"), not a game of their own.
  - The questions are files on the card, a category each: the question, its right answer and
    three wrong ones, which are shuffled when asked, with a tag for questions that suit
    children. A table with anyone under 12 gets more of those. A question doesn't come again
    until all have been asked, across evenings, as Round the Houses' words don't. A test keeps
    an answer short enough for the dial. Every question is checked for fact and approved by
    the owner. Why: a quiz with a wrong answer in it is argued about all evening.
  - It is one game, not a platform for other quiz formats. A money-ladder quiz or a survey
    game would be a game of its own reading the same files. Its name, look and questions are
    our own, after no television quiz.
  - **As built, the builder's choices, which are the owner's to overrule:** a pick is for a
    round of 5 questions, so a game of 20 has four pickers. The right answer shows for 8
    seconds. A game is 20 questions unless the marshal chooses. A phone's answer is one press
    and can't be changed. The knob's can, until the question closes (owner, 2026-12-27:
    `docs/style/knob.md`, "Choices"). Whoever holds the knob plays on the dial with no phone, is in the
    game from their first answer, and a question waits for the dial only if it answered the
    last one. Anyone may make the pick on the dial. A hold on the dial opens the
    knob's menu at every point (owner, 2026-12-24: it asked for a break during a game, and
    the owner held in a question, saw nothing and couldn't get out). A phone asks for a break. The answers
    are one to a line on a phone and two by two on a big screen. It comes after Starts With…
    in the games. The marshal has no step back in it.
  - **A child's question is for a child** (owner, 2026-12-15; built the same day). A
    question of level 1 is one a seven-year-old can answer, and every general category has
    12 to 16. A table with nobody under 12 is asked none, while the category has others
    left. A table with anyone under 12 gets three in a round of five, and the phone of
    anyone who is not a child says "An easy one, for the younger players." The child's phone,
    the big screen and the dial don't say it: that was the builder's choice. Why: the owner
    met "What colour is the sky on a clear day?" and took it for a silly question, as any
    adult would who isn't told who it is for.
  - **The first 820 questions are not yet approved by the owner.** The owner added 150 more
    on 2026-12-15, in three sets on one thing each: Harry Potter, Friends, and Gavin &
    Stacey. Each of the three then got a "Fiendish" category of its own (owner, the same
    day), for a family that knows them inside out: 203 questions, all level 3, from inside
    the story only, and Harry Potter's from the books, not the films. Why a category of
    their own: mixed in, they would ambush a table that picked Friends having seen a little
    of it, and apart the table chooses its difficulty. The builder wrote them, and each
    `check` says where the fact was found. A question is known by its line in its file (HP3,
    F9, GS17), which is how the owner sends one back for more research: so a question is
    never deleted or moved, only replaced where it lies. Of the 820, GPT and Qwen drafted 325 to the
    brief and the builder checked each; the builder wrote the other 495, and the five
    categories the brief called later ones (books, Britain, space, stories, inventions).
    `make-questions` keeps an answer to 24 characters, a question to 120, every character to
    what the dial's fonts have, and no question asked twice. `tools/test` runs it.
  - **The reveal is a sequence, and says who chose what** (owner, 2026-12-15, who asked for it
    after playing and approved a mock-up the same day: "much better"). When the time is up,
    every page puts each person's face and name under the answer they chose, flying there, so
    that everyone is watching. After a beat the right answer grows to about twice the others,
    fills with green and pushes them aside, with "+1" by each person on it. Why: neither the
    big screen nor a phone made clear which answer was right, or who had voted for what. The
    flight is about a second and the beat 1.2 (`FLIGHT` and `BEAT` in `web/src/main.jsx`), and
    the reveal went from 6 seconds to 8 to make room: those three were the builder's choices.
    The dial is as it was.
  - **While a big screen is open, a phone's answers are a pad of four big buttons** (owner,
    2026-12-15, after playing; built 2026-12-16): two by two, each with its letter A, B, X or
    Y large in the middle and the answer in smaller type under it. Why: both players read the
    question on the big screen and then looked down at a phone where the answers were hard to
    find, so it should be obvious that you read on the big screen and choose on the phone. A
    phone with no big screen open keeps the answers one to a line. These were the builder's
    choices: the phone still shows the question, a phone on its side keeps the two by two it
    had, and the reveal goes back to one answer to a line, where the faces have room.
