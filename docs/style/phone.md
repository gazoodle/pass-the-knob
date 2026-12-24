# The guide for phones and tablets

Being written, as `knob.md` is: "Agreed" is the owner's, with its date, and "Open" is the
builder's and not agreed.

## What is already agreed

From `README.md` and `knob.md` (owner, 2026-12-23 and 2026-12-24):

- **A phone is your own hand of cards.** It is private and about you: your face and name
  at the top, your answer, your score. It shows one job at a time, the thing you have to
  do now, and that fills the page. Everything else is behind More. It is calm and plain,
  and nothing on it moves but the one thing that waits for you.
- **Back, Home, Help and More are on every page.** The owner: "Yes, I think so. I'd need
  to play", so it is to be tried before it is settled.
- **At any moment a phone either takes something from you or says where to look.**
- **It makes a noise or buzzes only for something meant for you alone**, such as a nudge.
- **Time running down is drawn the same way everywhere.** People didn't notice the
  countdown in Trivia on their phones.
- The four colours with a meaning, a person's face, name and colour, and the names of
  things are the same as on the knob and the big screen.
- A phone shows less at once: there was too much going on.

## Agreed (owner, 2026-12-24)

The owner of all ten: "Good".

- **A page has two parts and no more**: a bar at the top, and the job, which fills
  the rest. The bar has your face and name at the left and Back, Home, Help and More at
  the right, in the same places on every page of every game.
- **Back shuts whatever is open over the job, and Home is the job.** So nobody is
  lost: Home always brings back the thing you have to do now.
- **A job is one of five kinds, each with one layout**: choose (chips), write (a box
  and a button), say you are ready, wait (who for), and look somewhere else ("Watch the
  big screen", "Priya has the knob"). Play that is a game's own, such as the horse race's
  gallop, is a sixth and is the game's.
- **Behind More**: how to play, the scores and Today, a nudge, a shout, a break, your
  name and selfie, leaving the table, and for the marshal their page. None of these is on
  the page until More is opened.
- **There are three buttons.** The main one is gold, is the thing that waits for
  you, pulses, and there is one on a page. The second is outlined. The quiet one is
  words alone. What can't be undone is a second button that turns to "Sure?".
- **A choice is chips, as on the knob.** Every option is there, the one you tapped
  fills with gold, nothing is green or red until it is revealed, and then a tick and a
  cross go with the colours.
- **Time running down is a bar across the top of the job that empties, with the
  seconds in it, and it turns red at the end.** It is in the same place in every game, and
  it is the same bar on the big screen. On the knob it is the ring at the rim.
- **The maker's line is at the foot of More and of Help, and not under the job.** This
  changes the ruling of 2026-12-13 that every player's page ends with it.
- **A tablet on its side has the job at the left and More open at the right**, in
  place of the two panes of 2026-12-15.
- **Every button and chip is at least as tall as a thumb**, 48 pixels, and as wide
  as the page where there is one to a line.

## Agreed after seven people on phones (owner, 2026-12-24)

From what they met on 2026-12-23 (`docs/user-feedback-2026-12-23.md`).

- **A phone that is not in the game never shows a control.** It says "You are
  watching", and who is playing. Trivia showed its answers switched off, with no words,
  to phones that had no seat.
- **Getting back is the same as joining, and is said the same way everywhere**: the
  knob's two codes. "Joining codes" in the knob's action menu puts them on its screen at
  any time, and a phone that scans them is back in its own seat with nothing typed. Help
  on the knob and on a phone says so in one line.
- **A phone that comes back as a stranger is asked "Are you one of these?" before it
  is asked for a name**, with the people whose pages are closed. A tap on yourself takes
  your seat back. A phone is a stranger when it comes back in another browser or a
  private tab, which is how someone becomes two players.
- **A page in play can't be left by accident**: it doesn't zoom, select its words,
  reload when pulled down or go back on a swipe from the edge, and has no link that
  leaves it. The horse race has this on its two buttons now and on nothing else.
- **When a phone loses the knob, it says so in the one layout for trouble**: what
  happened, one line of what to do ("Check you are on the Wi-Fi Pass the Knob"), and "Try
  again". Why the owner's phone wouldn't come back is a fault to find and is in
  `BACKLOG.md`.

## Built (2026-12-24)

The first part, in the kit, so every game's page has it with no change of its own
(`web/kit/Bar.jsx`, `web/kit/over.js`, `web/kit/Page.jsx`). Looked at as pictures of
made-up pages at a phone's size, on its side and at an iPad's, for the knob's own page and
every game. No real phone has shown it.

- **The bar**: your face and name at the left, cut with "…", and Back, Home, Help and
  More at the right. Someone with no seat has the game's name there. Back and Home are dim
  while nothing is open. Help is a yellow "?" in a circle.
- **More** takes the job's place while it is open: the marshal's part, what the page adds
  of its own, your name and selfie, a nudge, a shout, the scores and Today, and the
  maker's line. The marshal's chip at the top right has gone, and their page is opened
  from More.
- **Help** takes the job's place too: how the game is played, how to get back to your
  seat, and on the knob's own page the way to the rest of the help.
- **Back** shuts the one that is open, so from the marshal's page it goes to More, and
  **Home** shuts them all. The job is where it was, scrolled as it was.
- **On its side** the job is at the left and More is open at the right.
- **How the game is played** is over the job only while a go-ahead is waited for. It was
  open above a question on a page loaded part way through a game.
- **Time is a bar under the bar at the top** (`TimeBar` in `web/kit/Play.jsx`), with the
  seconds written in it, so it is in sight wherever the page is scrolled. It empties to
  the left and is red for the last ten seconds. No game draws its own: a game's
  `Countdown` now only speaks and ticks.
- **Lost touch with the knob** takes the job's place (`Trouble` in `web/kit/Page.jsx`):
  what has happened, what to check, and "Try again", which tries at once. The page still
  tries by itself, and says so. On the knob's own Wi-Fi it names that Wi-Fi.
- **A phone with no seat is told "You are watching"** on every game's page, with the
  faces of who is playing and "Pull up a chair" under it (`Watching` in
  `web/kit/Play.jsx`, shown by `web/kit/Page.jsx`). What the game shows under that can't
  be pressed: a button is not there at all, and a choice is a plain panel. No game offers
  a seat itself now. A game uses the same `Watching` for a seat it has not dealt in, as
  Trivia does for someone who sat down part way through a question. Yule's own line for
  that is not on it yet.
- **"Are you one of these?"** is asked of a phone with no seat before it is asked for a
  name, wherever a seat is offered (`web/kit/Join.jsx`): the people whose pages are
  closed, each with their face. A tap on one turns it to "Sure? Sit down as Priya", and a
  second takes the seat back. Tried on the development Knob with two browsers.
- **A page can't be zoomed with two fingers, selected with a long press or pulled down to
  load again** (`web/kit/css/base.css`). What is typed can still be selected.
- **"Leave the table" is at the foot of More**, with "Sure?" (`Leave` in
  `web/kit/Bar.jsx`; the table's word `leave`, `engine/table.h`). The seat goes, with
  its points, as when the marshal takes one away, and the page is back at "Pull up a
  chair". A game that holds its seats keeps it until it is over, and the page says so.
  Tried on the development Knob between games.
- **The bar and the practice question are there before the game has spoken**
  (`web/kit/Page.jsx`). A game's page said "Looking for the knob" while the knob asked
  "Practice round first?", and the marshal's two buttons for it never showed.
- **Everything that is pressed is at least 48 pixels tall** on a phone
  (`web/kit/css/controls.css`): buttons, the small ones too, choices, fields, the
  marshal's tabs and the fold of "How to play". Measured on every made-up state of every
  page, behind More, in Help and on the marshal's page. The two links in the maker's line
  are the exception, as quiet words. "As wide as the page where there is one to a line"
  is not done.
- **A game's page is not left by a swipe from the edge or the browser's Back**
  (`connect()` in `web/table.js`): going back lands on the same page. A browser honours
  that only once the page has been touched. The maker's line has no links on a game's
  page. Tried with a browser's Back on the development Knob, and not with a thumb.

The builder's, not agreed: each button in the bar has its word under its picture; the
knob's own page says "Your selfie for your seat is behind More" to someone with none; and
Help on a game's page has no link to the rest of the help, because a page in play has no
link that leaves it. Ten seconds of red, the seconds alone under a minute, a bar that goes
once its time has run out, the watcher's faces with no names, and the second tap to take a seat back, were the
builder's too. Why the second tap: the seat's own phone is a stranger when it next wakes.

Not built: the five kinds of job, each with one layout; the three buttons; a choice as
chips; and a break in More, which only Trivia has, on its own page. The marshal's page
still has its two links, to About and Help, in a game. Each game still has on its page what belongs behind More.
