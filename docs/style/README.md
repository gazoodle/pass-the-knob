# The style and UX guide

A declaration of how the knob, a phone or tablet and the big screen look, sound, feel and
are worked, in every game. It is being written (begun 2026-12-23). When it is done it is
applied across the engine and every game.

- `census.md`: what exists today and where it differs, counted from the source.
- `knob.md`: the knob's guide, begun. Each part has what is agreed and what is open.
- `phone.md`: the guide for phones and tablets, begun.
- `big-screen.md`: the big screen's guide, begun.

## Why

The owner dropped off the gift Knobs and showed Trivia. People liked it, and were still
confused about how to work the system. All that was reported is in
`docs/user-feedback-2026-12-23.md`. What the owner said first, on 2026-12-23:

- An answer in green beside an answer in red makes people think one is right and one is
  wrong. On the knob Trivia's answers are coloured to match A, B, X and Y on a controller,
  and only Trivia does that.
- An answer could not be tapped, though a twist and a tap work elsewhere.
- The help films help, but people are often not looking and miss them.
- There was too much going on on the phone.

## The owner's rulings (2026-12-23)

- **A game differs from the guide only by a one-off dispensation, given to help its play.**
  It is written in the game's `DECISIONS.md`, with its date and its reason.
- **Colour, highlight and type tell people how they can interact, so they are part of the
  guide and not decoration.** A colour means one thing everywhere. Why: Trivia's green and
  red answers were read as right and wrong.
- **The same thing is worked the same way everywhere.** The number of gestures is not the
  trouble: variety in how one kind of thing is worked is. Where a twist and a tap choose,
  a tap on the thing itself chooses too.
- **Every screen shows what it accepts.** Without something to see, people are confused,
  and a film is missed by whoever isn't looking. Marks that people already know are used:
  a yellow "?" in a circle is help.
- **The look of play is the game's own, as before. Select, help, quit, choose and go are
  generic controls, the same in every game.**
- **A phone shows less at once.**
- **The knob, a phone or tablet, and the big screen each have their own personality**, so
  that it is clear which is which.
- **The guide covers all of this**: presentation, theme, colour, type, the kinds of control
  (checks, buttons, scrollers, choices), gestures, haptics, controllers, words, sound,
  motion, waiting and error states, how long things are shown, the round screen's shape,
  and telling right from wrong without colour.
- **The guide and this folder come first.** Building the guide into the kit and the SDK,
  so that a game cannot draw its own, comes after.
- **Getting it right comes before leaving Knobs as they are.** Everyone who has a Knob
  knows it is in flux, and the changelog tells them what changed. This is about how the
  knob is worked: the dates on which releases stop for Christmas are in `CLAUDE.md` and
  are as they were.

- **Yule is a game like every other, and the guide applies to it** (owner, 2026-12-24).
  The ruling that it look and feel as the prototype did was to stop it changing while it
  moved to this repository, and it is here now.

## The three personalities

Agreed (owner, 2026-12-24).

- **The knob is the instrument.** One thing is on its screen at a time: one question,
  one choice or one picture. Few words, large. Everything it does is felt. Its shapes
  follow the round screen: rings at the rim for time and for a hold, and chips with
  round ends.
- **A phone is your own hand of cards.** It is private and about you: your face and
  name at the top, your answer, your score. It shows one job at a time, the thing you
  have to do now, and that fills the page. Everything else is behind More. It is calm
  and plain, and nothing on it moves but the one thing that waits for you.
- **The big screen is the stage.** It is the room's, takes nothing from anyone, and is
  about everybody: faces large, the game's picture behind them, and it is where things
  move and are celebrated. It says in one line where to act: "Answer on your phone".
- **Four things are the same on all three**: the four colours with a meaning, a
  person (their face, name and colour), the names of things, and how time running down
  looks.
- **At any moment each of the three either takes something from you or says where to
  look.** No moment has two places to act. This is the rule recommended after the
  feedback of 2026-12-15 and never started. The owner: "Hell yes. This is UX gold".
- **The knob is felt, the big screen is heard, and a phone makes a noise or buzzes
  only for something meant for you alone**, such as a nudge.

## The order

1. The census (done 2026-12-23, `census.md`).
2. The rulings, a topic at a time (2026-12-23 and 2026-12-24): in `knob.md`, `phone.md`,
   `big-screen.md` and above. Each file marks what is still open.
3. What has to be seen, felt or played before it is settled, below.
4. Applied to the engine and every game, and then built into the kit and the SDK. What
   it withdraws in `CLAUDE.md` is listed at the end of `knob.md`.

## Still to be seen, felt or played

- Four options all on the knob's screen at once: whether four fit under a question.
- The picture in the middle of each code: whether phones still scan it off a real knob,
  and people's heads or a chain link for the knob's page.
- How long a hold takes, and the ring that fills.
- Each thing the hand feels, the "no" above all, chosen by the owner on a knob.
- Whether a screen may slide or fade as it changes (M3 in `knob.md`).
- Back, Home, Help and More on every page of a phone (Q3 in `knob.md`).
- The big screen's smallest type and most lines (TV6), and where celebration goes with
  no big screen (TV5).
