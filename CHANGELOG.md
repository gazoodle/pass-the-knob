# Changelog

What changed in each release of Pass the Knob, for the people who own a Knob. `CLAUDE.md`
says how it is kept.

## Unreleased

## 2026.12.8

- **The Knob: a welcome it was given is shown when it is switched on.** After the opening
  film, a Knob that was given its own words or picture at `/config` shows them until it is
  twisted or tapped, and then its games. In 2026.12.7 a Knob with games on its card went
  straight from the film to the games, and its welcome was only found by going looking for
  it. A Knob with no welcome of its own starts as before. Tested on a computer, not yet on a
  Knob.

## 2026.12.7

- The logo after the opening film now carries a small ™. The leaflet’s QR code takes you to passtheknob.com.

- The About page on the dial and on your phone now shows passtheknob.com and the trade mark.
- **The marshal can choose and test each big screen’s voice.** The Voice tab appears when
  a big screen is connected. Previously, only someone at the screen could change its voice.
  Tried in the simulator with simulated voices.

- **The Knob: a low battery stays on the screen, and is felt.** Once the warning is tapped
  away, a small battery stays at the top of the glass until the Knob is plugged in: amber on
  the Knob's own pages at the last bar, and red everywhere, in a game too, when it is empty.
  The Knob buzzes once as each warning comes, and a screen that had dimmed comes back for
  it. Before, a tapped warning left nothing to see but the About page, and a Knob left on a
  table showed its warning dimmed. Not yet tried on a Knob.

- **The Knob: its About page is always there.** It is the last page of the round whoever is
  at the table or has the Knob's page open. Before, it went with the settings code and the
  factory reset as soon as a phone opened the page, so it couldn't be reached to look for an
  update. Those two still go. Not yet tried on a Knob.

- **The big screen can read nudges aloud.** Pick a voice and tap “Test voice” to hear it.
  The tab remembers your choice and whether you muted nudges. The phone still makes its
  usual rude noise. The voice picker has been tried on a computer.

- **Knob OS: a Knob can clone itself onto another over a USB cable.** With both Knobs on their
  batteries and joined by a cable that carries data, a hold on the About page looks down the
  cable, and a page then asks "Clone the Knob?". Two taps, a twist left and a twist right give
  the other Knob this one's Knob OS, everything on its card but what it has learnt, and, once
  the plug is turned over at the other Knob when the dial asks, its second chip's firmware.
  Nothing of the other Knob is kept. A clone that stops part way is carried on by doing it
  again, and only what is missing is sent. Before, a new Knob could only be set up from a
  computer. A new Knob has been cloned this way, both chips and the card. The clone has not
  been played on yet.

- **The marshal: a picked game can be started from the marshal's phone.** Under the games on
  the marshal's page is "Start", which plays the picked game with no tap on the knob. Before,
  the marshal could abandon a game from their phone but only whoever held the knob could
  start one. A game started this way begins whatever the size of the table, with no warning
  on the knob. Tried on a computer and not yet on a knob.
- **A new game: Christmas Cracker.** It is played on the knob alone, with no names and no
  phones. The knob is passed along the table, and whoever takes it has pulled a cracker: a
  trivia question to ask the table, a charade, something to describe without saying it (both
  hide themselves after six seconds, so the knob can be put down, and a swipe up shows them again for a look), a
  joke, the red fortune fish, which moves when the knob is spun on an open palm, a paper crown, whose
  wearer makes a silly rule for the table until the next crown, or a vote between two
  things that everyone shows on their fingers at once. It needs this
  release's firmware. Played through in a simulator on 2026-12-22 and not yet by people.
  The fish's films have not been watched on a knob.

- **The marshal has a page of their own.** A Marshal button at the top right of the marshal's
  phone opens it over any game, with four tabs. People is a line for each person that says
  how they play (phone, knob or controller) and opens to their name, age, selfie, controller
  and seat. Someone with no phone is added there by name, in a game as well as between games.
  Game picks the next game or abandons this one. Knob has the battery. Records lists every
  finished game the knob has kept, by day, with its scores. Before, the controls were a
  fold-out at the foot of the page with every button for every person showing at once,
  people with no phone were added on a different page, and nothing showed the kept games.
  "Who is holding the knob?" has gone: the box is on the Knob tab, as the name the dial's own
  score goes under. Tried in a simulator, and not yet on a knob.

- **A new game: Well, Somebody Did.** The knob asks a "Have you ever…?", everyone answers
  yes or no on their phone in secret, and the table agrees how many said yes and sets it on
  the knob. Nobody is told who said what. Look for the new illustrated cover in the
  carousel. It takes 3–12 players. Played through in a simulator on 2026-12-21,
  and not yet at a table.

- **Two [TV Night prototypes](docs/tv-night/README.md) to try in a browser.**
  Queue three moves in the robot arena in *Three Moves to Scrap*, or dive into
  *Whatever You Do, Don’t Ping*. Both run from a computer, separately from the
  games installed on the Knob.

- **Trivia: a phone that joins part way no longer interrupts a question.** In a game started
  with no phones, someone joining could ask to be the marshal, and the knob put that over the
  question. The holder's next tap then made them the marshal and did not count as an answer.
  The knob now asks at the next break, or at the end of the game. Hold the knob for a break.
  Tested on a computer, not yet on a knob.

- **Knob OS: a knob no longer hangs or loses its pages when a browser stops listening.** The
  knob restarted itself in the middle of a game when phones or tabs had asked it for
  something and stopped reading the answer, and a knob that got through that could be left
  answering no page at all until it was switched off and on. Both were made to happen with
  twenty-four connections from a computer, and no longer do. While such a browser holds the
  knob up, pages can still wait for it, for up to twelve seconds each. Whether this is what
  restarted the owner's knob three times on 2026-12-21 is not known.
- **The big screen shows how to play in every game.** In 2026.12.6 the horse race and
  Ravenous Raptors showed none of it on a big screen, and Would I Lie to Yule a sliver,
  because the track, the pen and the lobby took the room. The instructions now keep more
  than half of the screen, and what the game shows under them is cut off where it doesn't
  fit, until the game starts. Looked at in a browser for all nine games, not on a television.
- **The marshal's page has a picture of the knob's battery.** It is the one on the knob's
  own About page: bars in a case, amber when one is left, and a bolt on USB power. Before,
  it was words alone. Looked at in a browser with made-up states, not on a phone.
- **Knob OS: `/log` shows the log of a run that hung.** When the knob's watchdog restarts
  it, the log from before is kept, with what the knob was doing when it hung, and is saved
  to the card at the next start. 2026.12.6 was meant to do this and kept nothing. Seen
  working on a development build.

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
- **Known fault: a knob may restart itself in the middle of a game.** One did three times
  in an evening of Pub Quiz with three phones, on the build before this one. It can be
  made to happen by browsers that ask the knob for a large file and stop reading it, and
  whether that is what happened that evening is not known. This release was meant to keep
  the knob's log through such a restart, and that does not work in it: nothing is kept.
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
