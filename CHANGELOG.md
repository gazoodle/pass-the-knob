# Changelog

What changed in each release of Pass the Knob, for the people who own a Knob. `CLAUDE.md`
says how it is kept.

## Unreleased

## 2026.12.6

- **Every game says how it is played before it starts.** Each phone and the big screen
  show the same few lines, for the marshal to read out, until the game is started. After
  that they are one line under the play, "How to play", to open again. On a big screen they
  have the screen until the game starts: the game's name, large and in the middle, its
  picture, and the lines as large as fit. The big screen's was seen in pictures of Pub
  Quiz's page, and not yet on a television.
- **The knob's Get Ready is a film.** A radar sweeps round the glass behind the numbers,
  "Go" lights the whole screen, and the clicks grow stronger each second and end in a
  buzz. Before, it was a ring of dots and a click each second.
- **The knob warns when its battery is low.** At the last bar, and again when it is empty,
  the screen says so and waits for a tap, which is the moment to plug it in. In a game it
  waits for the next pause between rounds, or between two questions in Trivia, unless the
  battery is empty. The marshal's phone also shows the knob's power on every page: "USB
  power", or how full the battery is. Before, a knob on its battery stopped with no
  warning. The warning has not yet been seen on a knob running on its battery, and the
  voltages the bars change at are still to be checked on a bench.
- **A knob switched on with people still at its table asks whether they are still here.**
  "Same table" keeps them, and "Clear the table" sends them away and leaves a big screen
  as it is. Before, a knob switched on the day after an evening still had that evening's
  table for ten minutes, with its settings code, reset and About page out of reach.
- **A page finds the knob again after it has hung or restarted.** A phone or big screen
  could sit on "Looking for the knob…" for good, until its browser was closed, if it tried
  to connect while the knob was not answering. It now gives up after 12 seconds and tries
  again. Tried against a stand-in that never answers, and not yet on a knob that hung.
- **The knob keeps its log through a crash or a hang.** `/log` shows the log of a run that
  ended that way under the new run's, with what the knob was doing and what the watchdog
  gave up on. Before, such a restart left nothing to say what had gone wrong. Switching the
  knob off still loses it. Not yet seen working, as it takes a crash to see it.
- **Known fault: a knob may restart itself in the middle of a game.** One did three times
  in an evening of Pub Quiz with three phones, on the build before this one, and what
  hung has not been found. If yours does, its `/log` now has the evidence.
- **Big screen: it keeps the whole screen when the game changes.** A television or an iPad
  that was full screen dropped back to the browser's window each time a game started or
  ended. Checked in Chromium on a computer, and not yet on a television or an iPad.
- **Pub Quiz: marking is fairer, and two can play.**
  - With two teams, the one with the knob only asks. The two ask each other a round in
    turn, and each answers as many questions as the other. Before, whoever was quizmaster
    also had to answer on their own phone, which one person can't do while reading the
    question out. With three teams or more it is as it was. Not yet played.
  - An answer with one slip in its spelling is right. "Micheal Jackson" scores as "Michael
    Jackson" does: a letter wrong, missing or extra, or two swapped. An answer under five
    letters, or one with a number in it, must still be exact.
  - The quizmaster's ruling on an answer needs a twist before the tap. A tap alone used to
    mark the answer wrong.
  - The marshal can overrule a mark. While an answer is showing, the marshal's phone has
    "Overrule a mark" under the answers, which opens to give each team 2, 1 or 0.
  - Going on from an answer is a go-ahead. The marshal gives it from their phone, or a tap
    on the knob does if there is no marshal. Before, any tap on the knob moved everyone on.
- **Licence: the permission to sell preloaded Knobs was withdrawn on 2026-12-20.** Releases
  2026.12.1 to 2026.12.5 came with a file, `PRELOADED-KNOBS.md`, that allowed anyone to sell
  Knobs with the software installed. It does not apply to this release or any later one.
  The permission to play anywhere, in a pub or at a paid games night included, stays, in
  `PLAYING-ANYWHERE.md`.

## 2026.12.5 and earlier

The notes of each earlier release are with it on
[GitHub](https://github.com/gazoodle/pass-the-knob/releases).
