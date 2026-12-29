# The knob's guide

Being written. What is under "Agreed" is the owner's, with its date. What is under "Open"
is the builder's question or recommendation and is not agreed: the owner edits it, strikes
it or moves it up.

## Getting about

### Agreed (owner, 2026-12-24)

- **Back, Home, Help and More are on every page.** More is "…", and what it opens has
  Back, Home and Help in it too. That is the whole of getting about.
- Why: with those four always there, nobody is ever abandoned on a page, and no choice is
  one that can't be gone back on. The owner has them on every page of his Home Assistant,
  after forty years of making interfaces.
- **On the knob the four are in the menu that a hold opens, and not marks on the glass.**
  The owner: one gesture, the hold, that gets you everywhere "is too compelling to avoid".
  The menu's lines may have small pictures, and a twist moves the highlight up and down.
- **Only the swipe to the right has a meaning, which is Back** ("Back", below). The other
  three are left alone: the hold already reaches Home, Help and More, and the knob's own
  pages, "What next", Hot Potato and Colossal Cave use those swipes.
- **In a game the line is "Abandon game", which goes to that game's page in the games.
  Everywhere else the line is "Home", which goes to the welcome.** The engine puts
  Abandon game there once a game has started.
- **The knob's pages don't come and go with who is about.** The ruling of 2026-12-13,
  "The round of pages follows who is about", is being undone. Why: the owner and a table
  were confused when pages disappeared, and he couldn't explain it. He wanted the settings
  and they weren't there, and set a home Wi-Fi for someone only because he knew `/config`.
  The System menu in the action menu is how settings are reached, whoever is about.
- **The big screen needs only "Leave big screen"**, and not the four.
- **No mark on the screen says that a hold opens the menu.** No clutter. The hold is
  taught with the help film.

- **System has the settings code, Look for an update, About, Restart and the factory
  reset**, which keeps its two taps and two twists. Restart is the owner's, 2026-12-24.
- **The knob's round is the welcome, the joining codes, the games and Today.** The
  settings code, the reset, the update and About are in System alone, so each thing is in
  one place.
- **Each code has a coloured picture in its middle that says what it is for**: the usual
  Wi-Fi mark on the code for the knob's Wi-Fi, a cog on the settings code, and one for
  the knob's page that is still to be chosen. The engine can't do this yet: it draws a
  code at the middle level of error correction (`Canvas::qr`, `engine/canvas.cpp`) and
  has nothing that puts a picture in one. It needs the code made at a higher level, so
  that the part the picture covers can be lost, and then scanning off a real knob by
  several phones before it is trusted. The three addresses are short, so there is room.

- **The picture in the code for the knob's page is people's heads** (owner, 2026-12-24,
  who chose it over a chain link from mock-ups of both). The Mac's code reader reads all
  three codes from the mock-ups' picture files. No phone has scanned one off a knob.

### Open

- **Q3. A phone has Back, Home, Help and More on every page.** The owner: "Yes, I think
  so. I'd need to play." So it is to be tried before it is settled.

Dropped (owner, 2026-12-24): four marks at the rim of every screen (NV1), a tap on a mark
(NV2), dimming one that can't be used (NV3), and one mark for the hold (NV6).

## The knob when phones are up

### Agreed (owner, 2026-12-29)

- **In a game played on phones, the knob is only for what a knob does best: a spin, dice,
  cards.** Nothing that moves such a game on needs a tap on the knob. It goes on by itself
  when everyone has said so on their phones, or on the marshal's go-ahead from theirs. With
  no marshal there, a tap on the knob still gives a go-ahead, as it always has. Why: on
  2026-12-27 a table played Starts With… with everyone on their phones, and whoever held
  the knob didn't know where to look or what to do, as with the paper versions of such
  games. The spin for the letter was liked, and so was Round the Houses, where the knob
  does what a phone couldn't.
- Starts With…'s marking is the first done (2026-12-29). Going through the other games is
  in `BACKLOG.md`.

## Hold

### Agreed (owner, 2026-12-23)

A hold is for two things and no others.

1. **Taking a passed knob.** You hold to take ownership.
2. **The action menu.** At every point in a menu or a choice, wherever you are, a hold
   shows the action menu. Everything pauses, the action menu shows, and whoever holds the
   knob chooses.

The rest of what is agreed:

- **Every hold is the same**, in every game and on the knob's own pages. No game has a
  hold of its own and none is given a dispensation for one. The long hold of 2 seconds
  goes.
- **A hold looks the same wherever it is: a ring that fills while the finger is down.**
  What the hold does happens when the ring is full, and letting go sooner does nothing.
  So one help film shows a hold, for both of its uses.
- **A twist cancels a hold that hasn't happened yet, everywhere.** The Easter egg is that
  rule: a hold at the centre and a twist, which happens only if the first twist comes
  before the time at which the action menu would show.
- **A passed knob is taken first.** The pass is one outcome of a hold. A second hold, once
  the knob is taken, shows the action menu.
- **Everything pauses** means the engine stops the game's clock itself, and every page
  says so over the play. The ruling of 2026-12-15, that a break waits for a fair place to
  stop, is withdrawn.
- **The marshal can override a hold from the knob in the middle of a game**, so that a
  child or someone being a knob can't keep stopping it. Their page has two things for it:
  "Carry on", which shuts the action menu on the knob and starts the clock again, and a
  switch that stops the knob's hold from opening the menu while a game is being played.
- **Nothing that a person needs is behind a move the screen doesn't show.** The owner:
  "the secret moves are useless to people". So the About page has nothing special on a
  hold. The action menu may have a system menu in it, and looking for an update is there.
- **The action menu is Carry on, Back, Home, Help, Joining codes and System, with
  Abandon game in Home's place in a game.** Back, Home and Help are there because they are in More on every page
  ("Getting about", above), and Back is what was called "Back a step". Carry on is the one chosen when it opens. System opens a menu
  with "Look for an update" in it.
- **A game may add lines of its own before those and after them.** Trivia might put
  "Choose a new category" before them.
- **How the action menu looks and is worked is whatever a choice looks like and is worked
  on the knob**, because it is a choice ("Choices", below).
- **A board tells the engine when a finger goes down**, which it should always have done.
  The twist that cancels a hold and the Easter egg need it (`engine/board.h`,
  `engine/gestures.h`).

The ring and the twist that cancels were built on 2026-12-24 (`pressed()` and `turned()`
in `engine/engine.h`, `draw_hold_ring()` in `engine/stopping.h`). The ring is gold dots
round the edge, which start 180 ms after the finger goes down, so that a tap draws
nothing, and are full when the hold happens. In a horse race, a round of Ravenous Raptors
and Hot Potato's hand-over, where the hold of 2 seconds is still how the menu is reached,
the ring carries on for those 2 seconds. A passed knob has its own ring and no second
one. The 180 ms was the builder's.

Everything pausing was built on 2026-12-24 (`Engine::pause()` in
`engine/engine/practice.cpp`, `web/kit/Paused.jsx`). While the menu is over a game, the
game's clock stands still, with its countdown and whatever it was waiting for, and every
phone and big screen has "Paused" over the play. The game carries on from where it was
when the menu is shut, on the knob or with the marshal's "Carry on" on their phone. The
clock is the one a practice round stops (`PracticeClock` in `engine/practice.h`).

Trivia's hold went on 2026-12-24: the owner held while a question was out, saw nothing and
couldn't get out, because the hold asked for a break after the question. A hold there
opens the menu, and a break is asked for on a phone until a game can put a line of its own
in the menu.

What this takes away, when the guide is applied: Trivia's hold for a break and Starts
With…'s hold for its own menu, which become lines of the action menu; a hold that leaves
a game before and after play ("Hold to leave"); "Abandon game?" as a page of its own; and
the hold that does nothing in a horse race, a round of Ravenous Raptors and Hot Potato's
hand-over, which the builder put there on 2026-12-22 in case a grip was read as a hold.

## Back

### Agreed (owner, 2026-12-23)

- **A swipe to the right goes back.** In a game it undoes a choice, as it does now, and
  in the games it goes back up to the round, which a hold did before.
- **There must be something to see that says so.** What that is has not been discussed.

### Open

1. **What shows that a swipe to the right goes back.** For later. Today a game that can
   undo has a "<" that pulses at the left of the glass.

## A controller

### Agreed (owner, 2026-12-23)

- **The Menu button, the one with three lines, opens the action menu.**
- **B goes back**, as a swipe to the right does.
- The d-pad or the left stick twists and A taps, as now. B is no longer a hold.

## Choices

### Agreed (owner, 2026-12-24)

- **One way of working every choice.** A twist moves a highlight. A tap on any option
  that is on the glass takes that option.
- **The highlighted option is always the one a tap will take** (owner, 2026-12-24).
  Touching an option moves the highlight to it as the finger goes down, and lifting takes
  it, so nobody takes an option they didn't see highlighted first.
- **An option's touch area is its whole row, from edge to edge of the glass, with no gaps
  between rows.** A near miss takes the nearer option.
- **A tap on no option does nothing, and the hand feels the "no".** This replaces "a tap
  anywhere else takes the highlighted one", agreed earlier the same day. After a twist,
  the tap goes on the highlighted chip, which is the largest thing on the glass. Why: with
  four chips filling the glass, a finger that just missed one landed in a gap and took the
  highlighted one, which in Trivia is a wrong answer that can't be taken back. It also
  went against "everything that can be tapped is a chip and nothing else is".
- **Answers on the glass can be changed, and twisted to, a tap anywhere gives the
  highlighted one** (owner, 2026-12-27; `engine/answers.h`, on the DEV Knob and not yet
  tried by people). People tapped the answer next to the one they meant, and a tap log on
  the DEV Knob showed why: Trivia's rows are 4.8 mm high, taps landed across the whole of
  a row with no steady offset, and four of twelve were within 0.4 mm of the next answer.
  So an answer given on the knob stays a chip, and a tap on another, or a twist, changes
  it until the question closes. A question that would end early waits 3 seconds after the
  knob's last answer, shown as a bar that shortens under "Tap another to change it".
  Phones and controllers still answer once. After a twist and before an answer is given,
  a tap gives the highlighted answer wherever it lands (owner: twist and tap "ought to
  give preferential treatment to the highlighted one"), which goes back on the point
  above for answers only: its reason was that a wrong answer couldn't be taken back, and
  now it can. What a twist and a tap do, the clicks and the wait are the engine's, so
  every game with answers on the glass has them. The 3 seconds, the bar, a twist moving
  an answer once it is given, and the tap landing even on another answer after a twist
  were the builder's.
- **A drag up or down is a twist done with a finger.** The list follows the finger, the
  hand feels a click for each option passed, and lifting after a drag takes nothing.
  - In a scroller the list moves under the highlighted place in the middle. Where every
    option is on the glass nothing scrolls, so the highlight follows the finger from
    option to option.
  - A drag has no momentum: the list stops where the finger lifts. The longest list is
    Trivia's 24 categories.
  - A drag cancels a hold that hasn't opened the menu yet, as a twist does.
  - A swipe to the right is still Back. A movement is a drag only when it goes more up or
    down than sideways.
  - Two options side by side take no drag.
- **A twist alone never decides anything.** Where a twist by itself sets something today
  (the length of a game, solo in Hot Potato, "Finish the game" in Round the Houses), it
  becomes a choice that a tap takes.
- **Every option is a chip, because a chip is what can be tapped.** The highlighted one
  is larger and filled. The others are outlined chips, not small grey words. The owner:
  "YES!"
- **Up to four options are all on the glass at once**, so each of Trivia's four answers
  can be tapped. Four is the builder's guess at what fits, to be drawn.
- **More than four is a scroller**: the highlighted chip in the middle, one above and one
  below, and a mark at the edge that shows how many there are and where you are in them.
  The action menu, categories, names and numbers are all this.
- **A scroller is drawn as a wheel, with dots down the right-hand edge** (owner,
  2026-12-24, of the first build on the DEV Knob: "it's not obvious there are more items
  below the one shown"). Beyond the chip above and the chip below there is a hint of the
  next one, faded into the ground, "as if on a wheel": only the near edge of the next chip, its border and the start of the curve at each end,
  cut off (owner, the same day, of a plain grey bar the builder drew first). The hold's
  menu has the same edge and not a smaller, dimmer chip, which the builder drew there
  first: an edge is "a hint there is more" (owner). A dot for each option runs down the right-hand edge, with the highlighted
  one larger and in gold. A long list's dots are closer together so they stay at the
  right. The sizes are the builder's, drawn and not yet agreed.
- **The cut-off edge has the near part of its chip's words in it** (owner, 2026-12-24:
  "that will help with making it clear what's going on"). The owner saw it in the menu on
  the DEV Knob and called the menu workable.
- **Every control is in the engine, and is written once** (owner, 2026-12-24: "I expect
  all these controls to be in the engine, so it's done once. DRY."). The builder had
  written the wheel once in the engine for the menu and again in the SDK for a game's
  lists, and then made the next change to both. It is one now: `engine/wheel.h` draws a
  chip and the wheel, the menu uses it, and a game reaches it through `chip`, `wheel` and
  `wheel_at`. A control a game draws for itself with the SDK's rectangles is a defect.
- **The wheel is to be a real cylinder that rolls** (owner, 2026-12-24, for later): the
  chips drawn on it at their true height as they go round, and rolling into place in
  place of being redrawn where they end up. The menu as it is, is workable until then.
- **Two options are side by side, in chips.** Where neither is the safe one, neither is
  highlighted to begin with, and a tap off both does nothing.
- **A choice stops at its ends and never goes round**, and the hand feels the stop.
- **What can't be undone asks once more, one way: the chip turns to "Sure?" and a second
  tap on it does it.** Abandon game and Safecracker's accusation are this. The two taps
  and two twists for a factory reset, an update and a clone stay as they are.
- **A setting that is on or off is a check**: its name, with a box that is ticked or
  empty, and a tap on it changes it. Cracker's "charades in or out" is this.

## What a screen shows

### Agreed (owner, 2026-12-24)

- **Everything that can be tapped is a chip, and nothing else is drawn as one.** So a
  screen with no chip on it is one where a tap does nothing. The owner: "visual cues are
  king".
- **"Go on" is a chip too, in the same place on every screen, and it says what comes
  next**: "Next question", "The scores", "Play again". It replaces the sixteen ways the
  dials say "Tap to go on" now.
- **A screen with a choice on it has no instruction.** The chips and the highlight say
  it. "Twist to choose, then tap" goes from every game. If people are struggling, a help
  film plays.
- **Where an instruction is still needed, it is one line, in one place, in one font and
  the quiet colour**, and it uses four words for what the hand does: Twist, Tap, Press and
  hold, Swipe. Never "Turn". A help film may go with it. The owner: a picture is worth a
  thousand words, and the films helped those who saw them a good deal.
- **A screen that waits for somebody else says who, and has no chip on it.**
- **Once a choice has been made and can't be changed, its options are no longer chips**
  (owner, 2026-12-24, of a mock-up of Trivia's answer shown as a green chip among the
  others: it "still looks like you can tap them because they are chips"). The answer
  shown is words, and the one chip on that screen is the way on. This changes the ruling
  of 2026-12-22 that a right answer is a green chip with a tick.
- **The right answer is shown on a green band that runs off both edges of the glass, with
  a tick and the words in black** (owner, 2026-12-24, who chose it over large green words
  from mock-ups of both). Under it, what you said, in red with a cross where it was wrong.
  A band is what states something, and a chip is what can be tapped.

- **Things that are read out and not chosen from are a list with a bullet before each**,
  the bullets in a column (owner, 2026-12-24, of Christmas Cracker's quiz answers, which
  ran on from the question as more lines of it). They are never chips, because nothing
  there can be tapped. `bulleted()` in `games/sdk/knob.h` draws it.

- **A touch or a twist that does nothing here is felt as a "no"**: a short buzz of its
  own, used for nothing else, that means "I felt that, and it does nothing here". A tap
  where a tap does nothing, a twist where there is nothing to twist and a twist past the
  end of a list all have it.
- **A help film plays by itself at three times.** In "What next", the film of a hold. At
  the start of every practice round, the film of a hold. And when someone has done three
  things in a row on one screen that did nothing, the film of what that screen does take:
  a twist, a tap, a swipe or a hold. The owner of the last: "Excellent".

## Colour

### Agreed (owner, 2026-12-23 and 2026-12-24)

- **A colour means one thing everywhere**, because colour tells people how they can
  interact.
- **Four colours are kept for one meaning each, and are declared once, in the SDK.** Gold
  is what you can act on now: the highlighted chip and the "go on" chip. Green is right.
  Red is wrong, and what can't be undone ("Sure?"). The quiet grey is an instruction and
  whatever isn't highlighted. No game declares a shade of its own for any of them.
- **Green and red are never on the glass before something is revealed.** An option is
  never green or red while it can still be chosen.
- **Right and wrong are never told by colour alone**: a tick with the green and a cross
  with the red.
- **Trivia's answers are chips like any others, each with its letter, A, B, X or Y.** The
  controller's four colours are only on a small round badge for the letter, drawn as the
  controller's button is, and only while a controller is playing.
- **Help is a yellow "?" in a circle**, on its line of the action menu, in the same gold.
- **A game's ground and the pictures of its play are its own, in any colour.** The four
  colours are kept for chips, marks and words.
- **Time running out turns red, and that is the engine's**, with the clock it tells.

## What the hand feels

### Agreed (owner, 2026-12-24)

- **A click on a control means one thing.** A tick: the highlight moved. A tap: something
  was taken. The "no": that did nothing here. No control clicks any other way.
- **The end of a list is the "no"**, the same one, and not a click of its own.
- **A hold is felt as it fills**: faint ticks while the ring fills and a tap when it is
  full, as an update's ring is felt now.
- **What is felt in play is the game's own**, as its look is. Safecracker's dial, with a
  click for how close the number is, is play.
- **The owner chooses each effect by feel on a knob before it is settled.** Three of the
  five now were chosen from the data sheet, and the "no" is not chosen at all.

## Type

### Agreed (owner, 2026-12-24)

- **A font is named for its job, and a game asks for the job**: a headline, a highlighted
  chip, another chip, an instruction, a person's name, a big number, and words to read at
  length. The sizes behind the jobs are set once.
- **Nothing that is a control or an instruction is smaller than 20 pixels.** The 12, 14
  and 16 are for words read at length, such as a description.
- **Words that don't fit are handled one way**: the largest size that fits, then two
  lines, then cut with "…". Nothing is cut with no mark that it was.
- **The engine says how wide a line may be at each height of the round glass**, and no
  words are placed without asking it.

## Words

### Agreed (owner, 2026-12-24)

- **It is "the screen" and "the knob".** Never "the glass", "the dial" or "the device", in
  anything a person reads.
- **A chip says what will happen and never how to make it happen**: "Next question",
  "Play again", "Abandon game". Never "Tap to…".
- **Each thing has one name, on the knob, a phone and the big screen alike**: Home, Help,
  Back, Carry on, Abandon game, System, the marshal, Today, the big screen, a practice
  round. The guide keeps the list, and a new name is added to it before it is used.
- **Sentence case, and no full stop or exclamation mark on a chip or a headline.**
- The four words for what the hand does are Twist, Tap, Press and hold, and Swipe ("What
  a screen shows").

## Movement

### Agreed (owner, 2026-12-24)

- **On a screen with controls, only three things move**: time running down, a hold
  filling, and the one thing that waits for you. Nothing moves for decoration. What moves
  in play is the game's own.
- **The one chip that waits for you pulses gently in gold**, which is the phones' `beckon`
  (owner, 2026-12-17) on the knob. One thing pulses at a time.

### Open

- **M3. The screen changes in the same moment as the click that goes with it**, and
  nothing slides or fades in a way that makes a twist or a tap wait. The owner:
  "Possibly, needs review".

## How long things are shown

### Agreed (owner, 2026-12-24)

- **Nothing that has to be read goes away by itself.** It stays until its "go on" chip is
  tapped.
- **Where something is shown for a set time, the time is drawn running down, and drawn
  the same way everywhere.** The owner: it needs to be consistent, and people didn't
  notice the countdown in Trivia on their phones. So this is for the phone's guide too.
- **When something goes wrong, the screen says what happened and what to do, in one
  layout**: a headline, one line of what to do, and a chip. A card that can't be read, a
  game that won't load and a low battery are all this.

## A game's page in the games

### Reported (owner, 2026-12-24)

The words about a game that roll up its page by themselves confused everyone, and will
almost certainly catch everyone. It probably needs an emergency remedy.

What the code does now (`credits()` and `credits_twisted()` in
`engine/navigator/drawing.cpp`): two seconds after a game's page is come to, its
description and how it is played roll up over its picture, once. While they roll, a twist
moves the words and does not go to the next game. Three seconds after the last twist the
words roll on and the twist is the games' again. So the same twist on the same page
sometimes changes the game and sometimes moves words, by timing nobody can see.

It also goes against two things agreed above: nothing moves by itself on a screen with
controls, and nothing that has to be read goes away by itself.

### Agreed (owner, 2026-12-24)

- **Nothing rolls.** A game's page is still: its picture and its name, as it was before
  2026-12-22. (The builder told the owner it had the description too. It hasn't: that
  left the page in an earlier change, and is on the phones' list of games.) How a game is
  played is on the phones' briefing and in the practice round, and on the knob it goes
  into Help when the action menu is built.
- Built on 2026-12-24 (`a_games_page_is_still` in `engine/games_level_test.cpp`). Tested
  and drawn on a computer, and not tried on a knob.

### Open

- **R3. Whether it goes out on 2026-12-24.** Releases stop after that day until the 27th
  or 28th, and a release is tried first on a Knob that stays with the owner.

## What this withdraws

When the guide is applied, these rulings in `CLAUDE.md` are changed to match it. Until
then they stand there as written.

- 2026-12-13, "The round of pages follows who is about".
- 2026-12-13, "A game leaves for the menu on a hold too", and "A hold goes back up".
- 2026-12-14 and 2026-12-22, the long hold of 2 seconds that stops any game, and "A hold a
  game has no use for asks whether to stop it".
- 2026-12-14, "B holds" on a controller.
- 2026-12-15, a break waits for a fair place to stop.
- 2026-12-15, "A hold on the knob's About page looks again" for an update.
- 2026-12-22, a game's words rolling up its page as credits, and a twist that follows
  them. This one is changed in `CLAUDE.md` already, because the remedy was built at once.
- 2026-12-22, "A right answer is … a green chip with a tick" in a choice on the dial. It
  is still green with a tick and bold, and no longer a chip.
