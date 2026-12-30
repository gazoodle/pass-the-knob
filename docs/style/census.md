# Census: what the knob, the phones and the big screen do today

Counted on 2026-12-23 from the source, for the style guide (`README.md` here). It says what
exists and where two things that should be the same differ. It rules on nothing.

How it was counted: by reading each game's `turned()` and `touched()` in its `main.cpp`,
and by searching `games/*/main.cpp`, `games/*/dial.h`, `games/sdk/`, `engine/` and
`web/kit/` for gestures, clicks, fonts, colours and the words of instructions. Not read:
Colossal Cave beyond its `main.cpp` and `dial.h`, Yule's dial beyond its handlers, each
game's phone page in play, and the firmware's plain pages. Nothing here was tried on a
knob.

Shove Off, the fifteenth game, was added on 2026-12-30 from its `main.cpp` and its page's
stylesheet. It was played on a knob the day before.

## The knob

### What the hand can do

The board tells the engine eleven things (`engine/board.h`): a twist is separate, and a
touch is one of tap, double tap, hold, hold-drag, a swipe north, east, south or west,
moving, long hold and released. A game is told the first nine.

| What | Who uses it |
| --- | --- |
| Twist | Every game and the knob's own pages |
| Tap | Every game and the knob's own pages |
| Double tap | Nobody. Every game takes it as a tap (`is_tap()`) |
| Hold | See "A hold" below |
| Long hold (2 s) | The engine alone: stops any game |
| Hold-drag | No game. The engine, for the Emit Machine |
| Swipe | See "A swipe" below |
| Moving | Shove Off alone: a piece under the finger goes after it, a cell at a time |

A controller is the same vocabulary cut down (`engine/pads.h`): the d-pad or left stick
twists, A taps, B holds. Trivia and the horse race also take a controller as a player.

### A hold

| Where | What a hold does | What the dial says |
| --- | --- | --- |
| A passed knob | Takes the knob, with a ring that fills | "Press and hold the screen" |
| The knob's own pages | Goes back up from the games, and from a picked game to the joining codes | "Hold for games" |
| The About page | Looks for an update | Nothing |
| A game, before and after play | Leaves for the menu (`left_on_hold()`, every game but Yule) | "Hold to leave", 33 times in 12 games |
| Trivia, during play | Asks for a break | Nothing |
| Shove Off, on a piece | Takes hold of the piece, as a tap does, so a finger resting before a drag opens no menu | Nothing |
| Starts With…, during play | Opens the game's own menu, and a second hold shuts it | "Hold for the menu" |
| How Much of a Knob?, handing over with no phones | Takes the knob, the game's own way | |
| A horse race, a Raptors round, Hot Potato's hand-over | Nothing, on purpose: the knob is gripped | |
| Any game with no use for it | The engine asks "Abandon game?" | |
| A practice round's words | The engine asks "Abandon game?" | |
| A break | Puts the joining codes on the dial | "Hold for joining codes", in Trivia |
| Yule | Nothing of its own, by its handler, so "Abandon game?" | |

So a hold leaves, pauses, opens a menu, takes the knob, asks to abandon or does nothing,
and which of them depends on the game and on the moment.

### A swipe

| Where | Direction | What it does |
| --- | --- | --- |
| The knob's own pages | Left or right | A twist, to the left for on |
| "What next" | Up or down | Reads on or back |
| Any game that can undo | Right | Undoes the last choice, with a "<" pulsing at the left. Trivia, Pub Quiz and Christmas Cracker can. In Shove Off it takes a move back, and only when the swipe starts off the pieces |
| `secret.h` (Cracker's charade and word), while it is hidden | Any way, though the dial says "Swipe up" | Looks again. Two quick twists do too |
| Christmas Cracker, while the charade or word shows | Any way | Another one |
| Round the Houses, in a turn | Any way | Skips the word |
| Hot Potato | The way the task says | Is the task |
| The spinner | Any way, or a tap | Spins it |
| Colossal Cave | Each of four | Its commands ("Swipe for Move", "Swipe for Interact") |
| A passed knob | Any | Nothing, and the help film plays |

A swipe to the right is an undo in three games and a skip, a spin, a look or "another one"
in four places where any direction is taken. In Cracker the same swipe looks again while
the word is hidden and deals another while it shows.

### A twist and a tap

A twist moves through things and a tap takes one, nearly everywhere. Where they differ:

- **Twist without a tap changes something at once**: the length of a game in Trivia's and
  Pub Quiz's lobby, "Finish the game" in Round the Houses, round the table or solo in Hot
  Potato, Yes or No for charades in Cracker, Right or Wrong in Pub Quiz. Some of these are
  then confirmed with a tap and some are already done.
- **A twist is the action itself**: Starts With…'s spin, Cracker's fish, the horse race's
  rocking, a raptor's head, Safecracker's dial, and Shove Off's slide of the piece that is
  held.
- **A finger moves the thing itself**: Shove Off's pieces, dragged on the glass. Nothing
  else on the knob is dragged.
- **A tap needs a second tap**: Safecracker's accusation ("Tap once more"), the knob's
  objection to a table's size ("Tap again to start anyway"), a go-ahead given too soon.
- **Two taps, a twist left and a twist right**: the factory reset, an update and a clone.

### The kinds of choice on the dial

| Kind | Where | A tap straight on the one wanted? |
| --- | --- | --- |
| One in a chip, with the one before above and the one after below (`choice.h`) | Trivia's categories and answers, Pub Quiz's categories | Only the three that show. With four answers, one is never on the glass |
| A pair side by side (`choice.h`) | Pub Quiz's Right and Wrong, Cracker's Yes and No, Safecracker's loot | Yes |
| A number, by twist | How Much of a Knob? (0 to 10), Well, Somebody Did (how many) | No |
| A list of names, by twist | Safecracker's suspect, the spinner's "Is that you?" | No |
| A menu of lines, by twist | Starts With…'s menu | No |
| One of two, by twist alone | Round the Houses' finish, Hot Potato's solo, Starts With…'s skip | No |
| A grid, by tap alone | Noughts and crosses | Yes, and a twist does nothing |
| A board of pieces | Shove Off | Yes. A twist walks the pieces too, a tap takes hold of one, and a second tap turns it from across to up and down |
| The knob's pages | The round and the games | A tap opens the page shown. A swipe is a twist |
| Yule | Its own, on its quizmaster's dial | Not read |

Seven ways to choose, and a tap on the thing itself works in three of them.

### What the dial says to do

There is no one place on the glass for an instruction and no picture for a gesture: each
game writes its own words where its layout has room. The only shared marks are the "<" for
an undo and the ring for taking a passed knob.

- "Go on" is said at least sixteen ways: "Tap to go on", "Tap for the next", "Tap to carry
  on", "Tap to play on", "Tap to go again", "Tap to pass it on", "Tap to pass the knob on",
  "Tap for the next question", "Tap for the next spin", "Tap for the next safe", "Tap for
  the next race", "Tap for the scores", "Tap for the final scores", "Tap for the score",
  "Tap to finish", "Tap to finish the round".
- "Choose" is "Twist to choose, then tap" (6), "Twist to choose, tap to do it", "Twist to
  choose\nTap to do it", "Twist and tap", "Twist, then tap", "Twist to them, and tap",
  "Turn, then tap to select" and "Turn to choose, tap to go".
- "Twist" is "Turn" in three games: Colossal Cave, Ravenous Raptors and Yule ("Turn to
  vote").
- "Tap to start" is in ten games and "Hold to leave" in twelve, the two that are the same
  everywhere.
- The glass is "the screen" on the pass page and was "the glass" before 2026-12-22.

### Colour

Every game declares its own palette at the top of its `main.cpp`. The engine and the SDK
each declare theirs too.

| Meaning | How many values | Where |
| --- | --- | --- |
| Gold, for what matters | 1 value written out 14 times, and a second in Cracker (255, 204, 84) | Eleven games, the SDK, the engine twice |
| Right, good, go | 6 greens | Trivia, Pub Quiz and Starts With… (120, 224, 146); `choice.h` (96, 208, 128); Hot Potato (90, 200, 120); Safecracker (90, 220, 120); the battery (78, 222, 148); Trivia's answer A (110, 210, 110) |
| Wrong, urgent, danger | 9 reds | `urgent` in four games (255, 110, 90); `choice.h` (255, 96, 96); Raptors (230, 70, 50); Safecracker (240, 80, 70); Hot Potato's heart (244, 80, 80); the engine's warning (255, 120, 100), its button (192, 57, 43) and its empty battery (255, 92, 80); Trivia's answer B (245, 100, 90) |
| Quiet words | 12 values called `faint`, and `dim` and `quiet` beside them | Every game and the engine |
| The ground | One for each game, on purpose | Every game |

**Trivia's answers are green, red, blue and yellow, for A, B, X and Y on a controller**
(`colours[]` in `games/trivia/main.cpp`, and the same four on its page's pad). They are
within a few shades of the green and red that `choice.h` uses for a right answer and a
wrong one. So before anything is revealed, answer A looks right and answer B looks wrong.
No other game's dial was seen to colour a choice by its place.

### Type

Twelve fonts, all Roboto, named by use and not by size: `fine` 12, `reading` 14, `note` 16,
`small` 20 medium, `plain` 20 regular, `body` 26, `large` 30, `heading` 36, `title` 40,
`banner` 48, `giant` 64, `poster` 96. `small` is larger than `fine`, `reading` and `note`.

A game uses between three and eleven of them. Nothing says which font is for an
instruction, a headline or a person's name: "Hold for joining codes" is `small` in Trivia
and "Hold for the menu" is `fine` in Starts With…. Text is placed by coordinates in every
game.

### What the hand feels

Five effects (`os/main/haptic.h`): faint, tick, firm, tap and buzz. The owner chose the
tick by feel, for ha-dial. Faint, firm and buzz were chosen from the data sheet.

| Effect | What it is used for |
| --- | --- |
| Tick | A twist that moved something, in every game. Also leaving on a hold, opening Starts With…'s menu, a tap in Cracker, and a tap on nothing in Pub Quiz |
| Tap | A tap that was taken, in most games. Also a twist in Starts With… (the spin) and Cracker (the fish), and the engine's undo |
| Faint | Each hundredth of an update |
| Firm, buzz | The Get Ready's last seconds and its "Go". Safecracker's dial is a tick, a firm or a tap by how close the number is, and it buzzes elsewhere |
| Nothing | A twist at the end of a list, a tap that isn't taken, and Safecracker's choice of the loot, on purpose |

A tick is nearly always "it moved" and a tap "it was taken", with the exceptions above.
Nothing is felt for "that did nothing", so a gesture the screen doesn't take is silent
and still.

The engine clicks for a game's time running down, and Ravenous Raptors turns that off.

### What the engine draws for every game

The pass screen and its ring, the Get Ready (a fuse or a film), "Abandon game?", the
practice round's question and its steps, who is not ready, the marshal's question, the
leaderboards, the "<" for an undo, the low battery's warning and mark, "Updating", and a
game's credits on its page in the games. Help films exist for a hold, a twist, a tap, a
swipe, a pass and a spin, and two are played: the hold on a passed knob and the spin on
Cracker's fish.

Shared code a game includes: `choice.h`, `secret.h`, `spinner.h`, `words.h`, and
`go_words()`, `fit()`, `largest()` and `ring()` in `knob.h`.

## Phones and tablets

Every page is on the kit (`web/kit/`), which is 1,427 lines of stylesheet with 15 colour
values and 6 animations. Thirteen named colours are in `base.css`: a blue ground, a card,
gold, white and quiet words, paper and ink, a chip, good and bad.

### The kinds of control

| Kind | Class or component | How many times in the source |
| --- | --- | --- |
| A button | `button` | 15 |
| A second button | `button second`, also `small` and `wide` | 27 |
| A plain button | `button plain`, also `wide`, `leave`, `closer` | 6 |
| A choice | `choice`, `Choice`, `Vote` | 4 |
| A box to type in | `field`, `Field`, also `short` | 13 |
| A list to pick from | `select` | 5 |
| A number | `input type="number"` | 2 |
| A small chip that does something | `command-chip`, also `tab` and `marshal-chip` | 5 |
| A button that asks twice | `Sure` | |
| A small button that raises something | `Raise` | |
| "I'm ready", and a nudge beside it | `GoAhead`, `Nudge` | |
| A break | `Pause` | |
| A shout or a thought | `Shout` | |

`beckon` is the gold glow for what waits for someone. Two buttons have it in the source,
and going through every game for it is in `BACKLOG.md`.

A phone buzzes and makes a noise for a nudge. A big screen ticks for a countdown once its
sound button is pressed. Yule has sounds of its own.

### What is on a phone at once

`Page` puts these on every player's page, round the game's play: the go-ahead's bar at the
top, the button for a nudge's voice, the how-to, the marshal's chip or their part, the
practice round's words, the Get Ready, a nudge that has come, and the maker's line. The
last four but the maker's line are there only when they happen. A game's own play, its `Context` strip and its buttons are inside that. In two panes on a
tablet they are side by side.

### What each game's page styles for itself

| Game | Lines of its own stylesheet | Its own colours | Its own type sizes | Its own animations |
| --- | --- | --- | --- | --- |
| Yule | 607 | 8 | 5 | 26 |
| Trivia | 219 | 5 | 12 | 1 |
| The horse race | 201 | 4 | 5 | 1 |
| Shove Off | 191 | 12 | 3 | 0 |
| Round the Houses | 176 | 0 | 11 | 2 |
| Starts With… | 144 | 8 | 4 | 0 |
| How Much of a Knob? | 77 | 0 | 6 | 0 |
| Pub Quiz | 70 | 0 | 5 | 0 |
| Ravenous Raptors | 60 | 2 | 3 | 0 |
| Well, Somebody Did | 51 | 0 | 6 | 0 |
| Colossal Cave | 45 | 1 | 2 | 0 |
| Hot Potato | 34 | 0 | 5 | 0 |
| Christmas Cracker, Safecracker, Noughts and crosses | None | | | |

The horse race, Raptors and Trivia each style buttons of their own, for galloping, biting
and the answer pad.

## The big screen

The big screen is the phone's page with `<html class="big">`: the same stylesheet, the
same colours, and type that follows the screen's size. What it has of its own is the
lobby (the portraits that wander, the joining codes, the medals), the Full chip, the sound
button and, on an iPad, the Home Screen hint. It has no palette or type of its own, so in
a game nothing but its size says it is not a phone.

## What stands out

1. A hold has six meanings in games and three more on the knob's own pages.
2. A swipe to the right is an undo in three games, and in four others any swipe is a skip,
   a spin or "another one".
3. There are seven ways to choose on the dial, and a tap on the thing wanted works in
   three. In `choice.h` only three of the options are on the glass.
4. Trivia colours its answers by their place, in the same green and red that mean right
   and wrong.
5. No screen has a fixed place or a picture for what it accepts. The words for the same
   action differ from game to game, sixteen ways for "go on".
6. A gesture that does nothing gives no sign, to the eye or the hand.
7. Each of gold, green, red and the quiet grey is declared again in every game, with
   six greens and nine reds between them.
8. The fonts' names don't say their size or their job.
9. On a phone, up to eight things of the kit's surround the play.
10. The big screen has no look of its own.
11. Double tap, hold-drag and moving are told to every game and used by none.
