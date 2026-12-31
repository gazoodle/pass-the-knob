# Changelog

What changed in each release of Pass the Knob, for the people who own a Knob. `CLAUDE.md`
says how it is kept.

## Unreleased

## 2026.12.13

Only the new game is fetched: nothing else has changed.

- **Heads, Bodies and Legs: a new game, for two to twelve on phones.** Everyone draws a head
  on their phone with a finger, then a body, then legs, seeing only the strip at the bottom
  of the part above, and can put emoji on it. Each creature is then unrolled on every phone,
  the big screen and the Knob, and the table votes for the best. While you wait for the
  others you can doodle for the big screen. Tried on one Knob with a phone on 2026-12-31,
  and changed since in ways tried only on a computer: it has not been played by a table.

- **Knob OS: the battery's line on the card is written every minute.** It was written every
  65 seconds, so the lines at `/log` missed a minute in every thirteen. Not yet tried on a Knob.

## 2026.12.12

- **Let this update run to its end, with the Knob plugged in.** It fetches Knob OS and every
  game again, about 60 MB, which takes some minutes. A Knob whose update was cut short has
  only to run it again from its Update page.
- **What has been tried.** A Knob on 2026.12.11 took a build of this release as its update
  on 2026-12-30. What was added the day after ran on one Knob that day: the move to a
  stronger access point, the battery's record, the message for an old browser and Horse
  Race's keys. Each line below says what was tried of it.

The Knob:

- **A Knob whose ring has stopped twisting can twist again.** The Knob has two switches
  that feel the ring, one for each of its chips, and until now only one was used, so when
  it broke the ring did nothing. Now the Knob uses whichever works: after about four clicks
  with nothing from the one it was using it changes to the other, and remembers that. Tried
  on one Knob whose switch had broken, which twisted again at its fourth click, and on one
  whose switches both work, which went on using its own.
- **A fast spin of the ring counts every click.** A hard flick used to move a list about
  ten places however far the ring went, because the Knob missed most of a spin. It is now
  told of every click as it happens, and the list of games moves a game for each. Slow
  clicks are as before. Tried by hand on one Knob.
- **A Knob carried away from the access point it joined moves to the strongest.** In a
  home with more than one access point, a Knob switched on in one room and carried to
  another kept the first room's however poor its signal became: an update crawled and
  phones dropped off its page. It now joins again once its signal has fallen, though never
  during a game or an update, and its log page says the signal as it is. Tried once on one
  Knob, in a home with three access points: carried from one room to the next, it moved
  within three seconds of its signal falling. Not tried with a game on.
- **The Knob remembers the last four Wi-Fi networks it was given.** It kept one, so a Knob
  taken out and given another Wi-Fi had to be set up again at home. Now it listens when it
  starts and joins the newest of them that is there. A Knob with one network starts as
  before. Tried on one Knob, which found its own network with a made-up one saved after it.
- **The settings page lists the Wi-Fi networks the Knob can hear, and shows the password as
  it is typed.** "Look for networks" shows them, the strongest first, and a press puts one
  in the name box, which can still be typed in. Phones on the Knob's own Wi-Fi wait for the
  three seconds it listens. The password was hidden, and a phone offered to make up a
  strong one: a tick hides it again. Tried on a Knob that was on a home network, and not
  on one that was its own Wi-Fi.
- **A game can be sent to the Knob from your phone.** Under Games on the settings page,
  "Choose a pack" sends a pack file that is on the phone, over the Knob's own Wi-Fi, so the
  Knob needs no home network and no internet. Before, the Knob could only fetch a pack
  from an address it could reach. Built and not yet tried on a Knob.
- **A Knob on its battery keeps a line a minute of how it ran down.** Each says how long
  the Knob had been up, the battery's voltage and bars, and what the Knob was doing: the
  game, how many phones had its page open, and whether the screen was dimmed. The lines are
  on the card, so they are still there after the Knob is switched off, and the Knob's log
  page shows the last eight hours of them. Before, the battery was logged only when a bar
  went, and switching off lost it. Tried on one Knob, for ten minutes on its battery
  through a game, and its earlier lines were still there after it was switched off.

The games:

- **Shove Off: a new game, a sliding puzzle for one.** Slide the pieces about until every
  coloured one has gone out through the gate of its colour. It is played on the Knob by
  dragging a piece with a finger or with a tap and a twist, or on a phone by dragging, and
  a big screen shows the same board. The pieces are monsters and robots. There are 40
  levels, which start very easy. One child has played it on a Knob, dragging the pieces.
- **Every game: the end of a game is announced.** The final scores used to appear as a
  plain list. Now every phone and the big screen read the places out from last to first,
  and then the winner arrives large, with their picture. The big screen plays a film
  behind it, and a short tune if its sound is on. It goes away after 20 seconds, or at
  "Done" on a phone, and the game's own scores are underneath. Seen on a Knob with phones
  and a big screen on 2026-12-31, at the end of a horse race's cup.
- **Starts With…: each round ends by showing who won it.** Nobody knew who had won a round.
  Every phone and the big screen now show the round's winner large, and what everyone
  else got in it. Totals are still each player's own until the end.
- **Starts With…: the answers are gone through on the phones, with no tap on the knob.**
  Each question waited for whoever held the knob to tap it on, while everyone else was
  looking at their phones. The next question now comes when everyone has pressed "Looks
  fine". If someone hasn't, the marshal has "Next question" on their phone once there has
  been time to read the answers, and with no marshal a tap on the knob still does it.
  Tried in the tests and by a script on a computer, and not by people.
- **Starts With…: two answers are the same whatever their apostrophes, accents or "the".**
  An iPhone types a curly apostrophe, so "O’Brien" from one phone and "O'Brien" from
  another both scored, as did "café" and "cafe", and "The Mouse" and "Mouse". They are now
  one answer, as are "a", "an" and "and" ("Ant & Dec", "Ant and Dec"). Pub Quiz, which
  already did this, now also takes accents such as those of "Łódź". Tried in the tests on
  a computer and not on a Knob.
- **Starts With…: the game asks the table about two answers that are nearly the same.**
  "Girafe" and "Giraffe" both scored unless one of the two people owned up, and nobody else
  could say so. When a question is marked, the game now puts such a pair to the table's
  vote on the phones, as "Same" or "Different". It needs three or more people. Tried in
  the tests on a computer, and not on a Knob or by people.
- **Starts With…: a menu left open as the writing ends no longer does the wrong thing.**
  The menu a hold opens has "End this round" only while people are writing. If it was open
  when the time ran out, the line chosen became the next one down, so a tap meant to end
  the round ended the game. The menu now shuts when the writing starts or ends. Found by a
  test that plays at random, and tried there and not on a Knob.
- **Trivia: an answer tapped on the Knob can be changed.** The four answers on the Knob's
  screen are small, and people tapped the one next to the one they meant, which was final.
  Now the answer stays lit, and a tap on another, or a twist, changes it until the question
  closes. When everyone has answered, the question waits three seconds after the Knob's
  answer, shown as a bar that shortens. After a twist, a tap anywhere on the screen gives
  the lit answer. Phones and controllers still answer once. Tried in the tests and on a
  drawn screen, and not yet by people.
- **Trivia: phones and the big screen show which category the knob is on.** While a category
  is picked on the knob, the one it is on is lit in the list on every page, and moves as the
  knob is twisted. Before, only whoever held the knob could see where they were going.
  Tried in the tests, and not yet by people.
- **Trivia and Pub Quiz: the list of categories no longer wipes out the heading above it.**
  Once the knob had been twisted two or more categories down the list, the middle of "Pick a
  category" was painted over. Seen on a Knob before, and the fix only in drawn pictures so far.
- **Horse Race: on a computer, < and > gallop as well as the arrow keys.** The space bar
  jumps, as before. Not yet tried in a race.

The big screen, and other browsers:

- **The big screen keeps a television awake during play.** A Samsung TV started its screen
  saver after two minutes even while the game was running. A film one pixel high across
  the top of the page stops that. Tried on a Samsung TV on 2026-12-29, which stayed awake.
- **A browser too old to show the pages says so.** A television's own browser showed a red
  box that said "This page could not start. Close it and open it again", with an error
  underneath, twenty seconds after opening the Knob's address. It now says at once that
  the browser is too old and to open the address on a phone, a tablet or a computer, in
  words large enough to read from across the room. Tried on that television.

Setting up a new Knob:

- **From a Mac, the one-line command works again after a few days.** A Mac clears old files
  out of its temporary folder, and the command then stopped with "Python installation is
  missing a `_sysconfigdata_` file" until its folder there was deleted by hand. It now
  fetches what has gone. Tried on a Mac. The same check is in the Windows command, where
  it has not been tried.

## 2026.12.11

- **Breaking:** a Knob that has not been updated since it was given can't take this release
  from its Update page, which stops at "console.pack was not fetched" and changes nothing.
  It takes Knob OS first, from its settings page, and then the rest from the new Update
  page. https://passtheknob.com/update.html says how. Found on the evening of 2026-12-24,
  after this was published: a Knob on 2026.12.10 takes it as it is.
- **Let this update run to its end, with the Knob plugged in.** It changes every game and
  Knob OS together, and the new games need the new Knob OS. A Knob whose update was cut
  short has only to run it again from its Update page.
- **What has been tried.** All of this was built on 2026-12-24 and tried the same day by
  the tests on a computer, by scripts on a Knob and as pictures of every page at a
  phone's, a tablet's and a television's size. The owner has worked the Knob's side by
  hand. None of it has been played by a table of people, and the pages have not been
  used on a real phone.

The Knob:

- **A press and hold opens a menu, wherever you are**: Carry on, Back, Home, Help, Joining
  codes and System, with Abandon game in Home's place while a game is played. A twist
  moves the highlight, a tap on a line takes it, and a swipe to the right puts the menu
  away. Gold dots run round the edge of the screen while the finger is down, and the menu
  opens when they meet. Before, a hold did a different thing on each page and in each
  game, and nothing showed until it had. "Hold to leave" is gone from every game.
- **System, in that menu, has the settings code, Look for an update, About, Restart and
  the factory reset**, whoever is at the table. Before, the settings code and the reset
  were there only while nobody was about, and a Knob could be restarted only with its
  switch. Restart and Abandon game ask "Sure?" and take a second tap.
- **A game stands still while the menu is open over it.** Its clock stops, every phone
  and big screen says "Paused", and it carries on from where it was when the menu is
  shut. The marshal's phone has "Carry on" there too. Before, the game's time ran on.
- In a horse race, a round of Ravenous Raptors and Hot Potato's hand-over, where the Knob
  is gripped, the menu opens on a hold of two seconds.
- **A list to choose from shows every option as a chip**: the highlighted one filled in,
  the ones above and below in outline, the edge of the next beyond them, and a dot for
  each option down the right-hand edge. The menu, Trivia's and Pub Quiz's categories and
  Safecracker's suspects are these. "Twist to choose, then tap" is gone from them.
- **Trivia: all four answers are on the Knob's screen at once, and a tap on one gives it.**
  Before, a tap anywhere gave the answer in the chip. A tap that misses every answer now
  gives nothing, and the Knob buzzes. A hold opens the menu while a question is out, where
  it used to ask for a break, which is asked for on a phone.
- **A right answer is on a green band across the screen, with a tick**, in Trivia and
  Christmas Cracker, and a wrong one that was given is under it in red. It was a green
  chip, which looked as if it could be tapped.
- **The way on is a gold chip that says what comes next**, such as "Start", "Next question"
  or "Play again". It was a line of words, "Tap to start". The Knob's own questions,
  such as "Practice round first?", have chips for their answers too.
- **The ring that fills as a passed Knob is taken goes the whole way round.** It stopped
  short. How Much of a Knob? passes the Knob with that ring now, as every other game does.
- **Christmas Cracker: a quiz question's answers each have a bullet before them.** They
  read as more of the question.
- **A Knob whose ring has stopped working can still be played.** A finger dragged round
  the edge of the glass twists the Knob as the ring does, with a tick for each step. It
  works from when the Knob is switched on until the ring itself is felt to turn, so a
  Knob whose ring works is as it was. Not yet tried by hand: how wide the edge is and how
  far a finger must go are guesses.

Phones and tablets:

- **Every page has the same bar at the top**, with your face and name and four buttons:
  Back, Home, Help and More. The thing to do now fills the page under it. Nudges,
  shouting, your selfie, the scores and the marshal's part are behind More, and how the
  game is played is behind Help. Before, all of those ran down the page under the game.
  A tablet or a phone on its side has More open at the right.
- **A game's time is a bar across the top of the page**, with the seconds in it, red for
  the last ten. Before, each game put its time somewhere of its own, and on a long page
  it could scroll out of sight.
- **A phone with no seat is told "You are watching"**, with who is playing and a place to
  give a name. What the game shows it can't be pressed. Before, Trivia showed its four
  answers switched off, with no words.
- **A phone that comes back with no seat is asked "Are you one of these?"**, with the
  people whose pages are closed. Two taps on yourself and you are back in your seat with
  your points. Before, it had to type its name exactly as before, or it became a second
  player.
- **"Leave the table" is at the foot of More.** Before, only the marshal could take a
  seat away. Most games keep their seats while they are played, and the phone says so.
- **A marshal who starts a game from their phone is asked "Practice round first?" on
  it.** In ten of the games the phone said "Looking for the knob" until someone tapped
  the Knob.
- **"Lost touch with the knob" has the page to itself**, with what to check and a "Try
  again" button. It was a red strip above a game that no longer answered.
- **Every button is at least as tall as a thumb, and a page in play can't be zoomed,
  selected, pulled down to load again or left by a swipe back.**

The big screen:

- **It has the same bar for a game's time and the same "Lost touch with the knob".** Its
  answers are plain panels, which nobody would take for buttons.
- **One opened part way through a game no longer has "how to play" over the question.**
  It stayed there until the next go-ahead, which in Trivia is a round away.

## 2026.12.10

- **Knob OS: a game no longer uses up the memory the Wi-Fi and the card need.** With several
  phones at the table, starting a second or third game could leave the Knob with none: a
  phone was shown a plain page saying the card "has no pages for this yet" and stayed on it,
  a phone that had dropped off couldn't get back, and an update wouldn't start. Games are now
  kept in the Knob's larger memory. Measured on the development Knob on 2026-12-24 with
  seven phones in a browser on a computer, and tried there by the owner. Not yet tried with
  a table of people, over the cable or when cloning a Knob.
- **A game that is sound always loads.** Now and then the Knob refused a game whose file
  was sound, said it "couldn't be started" and went back to the games, and the same game
  started at the next tap. It showed most as a practice round that ended with its game never
  starting, and once, on a development build, it crashed the Knob. The cause was a fault in
  how the part that runs games asks for memory, which is mended. A game that still won't
  load is read from the card and tried again, twice, before the Knob gives up. Tried on the
  development Knob on 2026-12-24 with games started by a script, and not yet by people.
- **Knob OS: after a crash, the Knob's log says where it crashed.** Before, a Knob that
  crashed kept the log from before it and nothing of the crash itself. The log at `/log` now
  has the kind of fault, the task it was in and the addresses it was at. Tried on the
  development Knob on 2026-12-24 with a crash made on purpose.
- **A game's page in the games stays still.** Before, two seconds after you came to a game,
  what it is and how it is played rolled up over its picture, and while the words rolled a
  twist moved them and didn't go to the next game. It confused everyone it was shown to.
  Now nothing moves and a twist always goes to the next game. How a game is played is on
  the phones and in its practice round. Tried on the development Knob by the owner on
  2026-12-24.
- **A nudge makes its noise on a phone.** No phone ever had, though a computer did. The
  page now lets itself make sound when a finger is lifted, and tries again at each touch,
  so a phone whose screen locked makes the noise again too. Yule's own sounds had the same
  fault and the same mend. Measured in a browser on a computer, with a touch, and not yet
  tried on an iPhone or an Android phone. An iPhone still doesn't buzz.
- **Knob OS: the Knob's log keeps its last warnings and errors apart, at the top of `/log`.**
  Before, a busy Knob wrote over them within minutes, and why a game had failed to start
  was gone before anyone could read it. A game that won't start, or fails as it is played,
  is now among them. Tried on the development Knob, where the section shows; no game has
  failed there since.
- **Knob OS: the signal that tells phones the Knob is still there can't stop for good.**
  If one was ever lost, no more were sent until the Knob was switched off and on, and every
  phone showed "Lost touch with the knob" every twelve seconds. It has only been seen on a
  build made for filming. Tried on the development Knob.
- **The flasher makes a sound when it wants you.** A chime each time it asks for something,
  such as the USB-C plug turned over, a fanfare when the Knob is done, and a low note if it
  stops. Before, its window had to be watched. The sounds are the computer's own on a Mac
  and on Windows, and the terminal's bell on Linux. Heard on a Mac, not tried on Windows or
  Linux, and not yet through a whole flash.
- **The flasher keeps what it downloads.** A release's files are kept in the computer's
  temporary folder, so a second run, or a second Knob another day, fetches only what a newer
  release has changed. Before, all 145 MB were fetched again each time it was started. Tried
  against a release served from a computer, not yet from GitHub or through a whole flash.

## 2026.12.9

- **Safecracker: a new game, played on the Knob as it is passed round.** The Knob is a
  safe's dial with three numbers, found by feel: a noisy safe clicks at every number but
  the right one and a quiet one clicks only there, and nobody is told which they have. A
  turn is 25 seconds, which is too short to find all three, so each person says what they
  found as they pass it on, and need not tell the truth. Whoever opens the safe shares
  the loot or pockets it in secret, and if it goes missing the table names one person.
  Three safes make a game. Its clicks need this release's Knob OS: on an older one they
  are all the same strength. Played through by `tools/test` and `tools/monkey` and looked
  at in pictures. On a Knob only its dial has been tried, by the owner, and not by a table.
- **Every game but Noughts and crosses: a practice round.** Before a game starts the Knob
  asks "Practice round first?", with Yes chosen the first time a game is played on it and
  No after that. In a practice the Knob and every page say what each step is and wait for
  "Got it", which is a tap on the Knob or a button on the marshal's phone. Nothing starts
  while that is being read, everything timed lasts twice as long, what a game keeps
  secret is told this once, and no points, medals,
  records or used-up questions are kept. At its end the Knob asks whether to play for
  real, practise again or leave. Before, a game began at once, and the first person to
  play one alone didn't know what to do. Played by `tools/monkey` and looked at in
  pictures, not tried by people or on a Knob. The words it says are the builder's.
- **A choice can be undone with a swipe to the right**, while a "<" pulses at the left of
  the screen: the category in Trivia until its first question is asked (or "Change category" on the
  phone that picked it), the category in
  Pub Quiz until the quizmaster has read the question out, and "Play charades too?" in
  Christmas Cracker while the first cracker is being pulled. Before, a slip of the finger
  stood. Not tried on a Knob.
- **Christmas Cracker: "Would you rather…?" is answered with hands.** The card says "Read
  both out, then count to three", "Put one hand up for" the first "and two hands for" the
  second, and "1 … 2 … 3 …". Before, it asked for one finger or two. And a charade or a
  word to describe says "Swipe any way to skip", where it said "Swipe for another one" and
  the practice round's film showed a swipe upwards. Looked at in pictures, not on a Knob.
- **Trivia, Pub Quiz, How Much of a Knob? and Christmas Cracker: a game no longer begins
  with what its practice round has just shown.** A practice uses nothing up, so the game
  after it dealt the same joke, question or word first. A practice now takes from further
  on in the shuffle. What a practice showed can still come later in the evening.
- **Trivia, Pub Quiz and Christmas Cracker share one list of the questions already asked**,
  so a question asked in one doesn't come in another until all of its category have.
  Before, each kept its own. Not tried on a Knob.
- **The films of a twist, a tap, a swipe and a pass are played**, in a practice round,
  before the words about the step they show. Not tried on a Knob.
- **Every game: a choice shows what is above and below it, and a tap on one takes it.**
  The one chosen is large in a chip with its neighbours smaller, in Trivia's answers and
  categories and Pub Quiz's categories. Wrong and Right, and Yes and No, are two chips that
  a tap takes without a twist. Before, one choice showed at a time over a row of dots, and
  people didn't see that a twist would show another. Seen in pictures, not on a Knob.
- **Trivia and Christmas Cracker: the right answer is a green chip with a tick.** In Trivia
  a wrong answer is above it in red with a cross and the whole rim lights green or red.
  Played on the Knob alone, a tap on the answer goes to the next question, where there was
  an eight-second wait. Seen in pictures, not on a Knob.
- **A game's credits follow a twist.** While they roll up a game's page, a twist moves them
  a line at a time and they wait there. Left alone for three seconds they roll on, and the
  twist chooses a game again. Not tried on a Knob.
- **A hold asks "Abandon game?" in any game**, with "Carry on" and "Abandon it" to twist
  between. It took a two-second hold that nothing
  mentioned. Where a game has its own use for a hold, as Trivia's break has, and while the
  Knob is gripped in a race, a round of Ravenous Raptors or a Hot Potato hand-over, it is
  still the two-second hold. In Christmas Cracker any hold used to leave the game at once,
  so a finger held on a question to keep a place in it ended the game: it asks now too,
  though a hold still leaves from "Play charades too?", which says so. Every game's credits
  now end by saying so. Not tried on a Knob.
- **Christmas Cracker: 48 crowns and 50 "Would you rather…?"**, where there were 10 and 12,
  which a table of eight would have seen twice in an evening. A charade or a word to
  describe that is no good to whoever has it is swapped with a swipe while it still shows.

- **The Knob switches itself off before its battery is run flat.** At 3.2 volts it shows
  "Battery empty" for a few seconds and goes dark. Charge it, then switch it off and on.
  Before, it ran until the battery gave out, which wears the battery, and then tried to start
  again and again on what was left. Not yet tried on a Knob.

- **The Knob: every game says how it is played before you start it.** Stay on a game's
  page for two seconds and its instructions roll slowly up over its picture, as a film's
  credits do, for whoever holds the Knob to read out. Twist on or tap to play whenever you like.
  Before, a table with no phones or big screen was told nothing. Tried on the computer, not
  yet on a Knob.

- **The Knob: passing it says "Press and hold the screen", and shows how.** It said "Hold the
  glass to take it", which people didn't understand. A tap or a twist there now plays a
  short film of a finger held on the screen, and a tap on Christmas Cracker's fortune fish
  plays one of the Knob resting on a palm. Not yet tried on a Knob.

- **Every game words a choice the same way: "Twist to choose, then tap".** Yule, Trivia, Pub
  Quiz and Starts With… each had their own, and Yule said "Turn" where the rest say "Twist".
  Christmas Cracker's first screen now says "Hold to leave", as the others do.

- **Christmas Cracker: every cracker holds a joke and something else, and charades are
  asked about first.** As with a real cracker, whoever takes the knob gets a question, a
  word to describe, the fortune fish, a crown, a "Would you rather…?" or a charade, and then a joke to read
  out. Whoever starts the game is asked "Play charades too?": they mean getting up to act,
  which doesn't suit everyone at the lunch table, so the answer starts on No. Each cracker
  is pulled on the glass with a bang you feel, and says what it is and how to tell the
  table. Before, a cracker was one thing, the joke was one of them, and the contents were
  simply there. Played once on a Knob, before the last of these changes.

- **The Knob: it says "Updating. Keep me switched on" and does nothing else while a firmware
  is being written, however the install was started.** A twist, a touch and a controller
  are all ignored until it has finished. Before, an install started from the settings page
  gave no sign on the screen and didn't lock the twist, and a twist during one could hang
  the Knob, which then restarted on its old firmware. Not yet tried on a Knob.

- **The Knob: its battery is no longer judged from one reading.** The bars are made from
  half a minute of readings, and on the battery they only go down until the Knob is plugged
  in. For the first half minute after it is switched on or unplugged, the About page says
  "Reading…" for the power. Before, one low reading could warn that a battery was empty when it had
  a bar left, and a battery at the edge of its last bar was warned of again and again.
  Not yet tried on a Knob.

- **The Knob: its About page is drawn at once.** It used to ask the second chip for its
  version each time the page was drawn, with the page before it left on the glass
  meanwhile, for a second if the second chip didn't answer. The Knob now asks when the
  second chip starts or stops, and the page changes if the answer does. The settings and
  About pages on a phone load sooner for the same reason.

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
