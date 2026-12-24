# The big screen's guide

Being written, as `knob.md` is: "Agreed" is the owner's, with its date, and "Open" is the
builder's and not agreed.

## What is already agreed

From `README.md`, `knob.md` and `phone.md` (owner, 2026-12-23 and 2026-12-24), and from
`CLAUDE.md` (2026-12-15):

- **The big screen is the stage.** It is the room's, takes nothing from anyone, and is
  about everybody: faces large, the game's picture behind them, and it is where things
  move and are celebrated. It says in one line where to act: "Answer on your phone".
- **It needs only "Leave big screen"**, and not Back, Home, Help and More.
- **It is heard.** The knob is felt, and a phone makes a noise only for something meant
  for you alone.
- **Time running down is the same bar as on a phone**: across the top, emptying, with the
  seconds in it, red at the end.
- The four colours with a meaning, a person's face, name and colour, and the names of
  things are the same as on the knob and a phone.
- It is never held to a size: its type follows the screen, so it is the same picture on
  any television. It has a small, quiet Full chip. Between games it is the lobby, where
  everyone's portrait wanders and the joining codes stand at the left.

## Agreed (owner, 2026-12-24)

- **A game's big screen has three bands**: one line at the top that says where to act,
  the stage in the middle, and everyone's faces along the bottom. In the row of faces,
  whoever is waited for pulses and whoever has answered has a tick.
- **Nothing on the stage looks like a control.** A chip means "tap me" on the knob and a
  phone, so the stage has none. What is to be chosen from is shown as plain panels with
  a letter.
- **Its own controls are the exception, and do look like controls**: Full, Stop being the
  big screen, the voice test and the sound button. They are small and quiet, in one
  corner. The sound button pulses until it is pressed, because a browser makes no sound
  before that.
- **A reveal always goes in the same order**: the answers lock, each face goes to what
  that person chose, a beat, the right one grows and fills with green and a tick, and the
  points go to the people who got it. This is Trivia's reveal of 2026-12-15, made the
  rule for every game that reveals something.
- **When it loses the knob it says so in the one layout for trouble**, large.

## Built (2026-12-24)

- **The trouble layout** (`Trouble` in `web/kit/Page.jsx`), with no button, since nobody
  is at a television to press one. It tries again by itself.
- **Time is a bar across the top**, under the screen's own controls (`TimeBar` in
  `web/kit/Play.jsx`), as on a phone.
- **"Paused"** over the play while the menu is open on the knob.
- **A choice on the stage is a plain panel** (`web/kit/css/said.css`), with no outline to
  take for a button. Trivia's four answers are what it changes today.
- **How the game is played goes once a time is seen running** (`useHow()` in
  `web/kit/HowTo.jsx`). A big screen opened part way through a game had it over the
  question until the next go-ahead.

Looked at as pictures of made-up pages at 1280 by 720. Not built: the three bands, the
letter on every panel, and the one order for a reveal.

## Open

- **TV5. Celebration is on the big screen and nowhere else**: a winner, medals, confetti
  and a fanfare, with a phone saying "You won" calmly. The owner: maybe, and only while a
  big screen is on. So with no big screen the phones celebrate.
- **TV6. It is read from across a room**: nothing smaller than a thirtieth of the
  screen's height, and never more than seven lines of words at once. The owner: perhaps,
  needs testing.
