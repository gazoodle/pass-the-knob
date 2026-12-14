# Design notes: from one game to a games console

Brought over on 2026-12-12 from the notes of the prototype, a single game called Would I Lie to
Yule. They record what was learned from the first evening's play, what was proposed and the ideas
not yet tried. They were written before the decisions in CLAUDE.md, and CLAUDE.md wins where the
two differ: the console is now plain ESP-IDF, games are WebAssembly modules on the SD card, and
nothing here is built in this repository yet.

## What the first evening showed

The game was played at a table on 2026-12-11 and went down well. The stories held
everyone's attention without the phones taking over.

- **The concept that landed** is a controller that a table of people log into with their phones.
  That is worth more than the one game.
- **The nudge** (a taunt and a rude noise sent to a slow player's phone) was the favourite feature.
- **Going back was missing.** The knob went round the table and eager tappers skipped stages.
  Fixed in source: `back`, and a turn of the knob before the vote opens or the bluffer is revealed.
- **Starting before everyone was ready** made the round hard. Fixed in source: the first tap names
  and nudges the unready, the second starts anyway.
- **A player who left could not get back in**, and rejoining made a second player while the lost
  seat stayed in the round, once as the bluffer. Fixed in source: a name already at the table takes
  its seat back.
- **Elaborate stories were convincing whether true or not**, which makes the scoring worth
  rethinking (below).
- The owner tried those three fixes on the knob, and they work (confirmed 2026-12-12).

## The modes the console should have

The owner's list, with what each asks of the platform.

| | Mode | What it needs that we don't have |
|---|---|---|
| A | One player on the knob (give it to a child at the table) | A menu of games; touch positions, not just "a tap"; Wi-Fi off to save the battery |
| B | Hosted game: a quizmaster with the knob, players on phones | Exists. Needs the game separated from the table |
| C | Baton games: the knob passed round is the play | Nothing new beyond A; no phones |
| D | Maintenance: join the home network and update over the air | A deliberate mode that joins Wi-Fi, fetches a release from GitHub, and returns to being an access point |
| E | Remote players | A server on the internet. The knob cannot be reached from outside |
| F | Whatever else | See the ideas list |

### The seam: the table and the game

Today `yule.h` mixes two things. They should come apart before a second game is written.

- **The table (the console's own job):** the access point and QR codes, joining, seats, tokens,
  taking a seat back by name, nudges, the knob and its clicks, the screen and its fonts, settings,
  the screen flip, the menu of games, updates, serving pages and pictures.
- **A game:** a portable, host-tested state machine like `yule::Game`, plus what each seat may see,
  what a seat may do, what the knob does and shows, and the game's phone screens.

The engine already has the right properties for this: no board dependencies, deterministic,
privacy enforced by its accessors, every invalid call refused. Keep those as the rule for every game.

### Decisions still open

- **Stay on ESPHome or move to plain ESP-IDF?** Decided on 2026-12-12: plain ESP-IDF. ESPHome
  gave the prototype its display, touch, Wi-Fi and over-the-air updates in a day. Its web server
  was the weak part: no pushed state without another component, and about seven connections.
- **Pushed state.** Phones ask the knob once a second. That is fine for stories and votes and too
  slow for "first to buzz". A fastest-finger game needs a push channel or a much faster poll.
- **Remote play (E)** changes where the game runs: on a server, with the knob as one controller.
  Proposal: don't design for it now. Keeping engines portable C++ is what keeps the door open.
- **Twelve phones.** The knob's access point is set to take twelve, as many as the engine seats. The chip allows 15.

## Storage

Checked in the build on 2026-12-12.

- **Flash: 16 MB.** Two firmware slots of 7.75 MB each (one running, one for the update), and
  448 KB for settings. The firmware is 1.1 MB including the page and its three pictures, so about
  6.6 MB of each slot is free for more games, pictures and sounds, with no change to the layout.
- **Keeping pictures inside the firmware** means one update replaces everything together. A separate
  file area in flash is possible but shrinks the update slots.
- **The SD card slot is not used**, and its pins are not in the notes we have on the board. The card
  that shipped holds the original firmware's animations. ESPHome has no ready-made SD card support,
  so using it means writing that. Proposal: leave it until something needs more than about 6 MB.
- **The 8 MB of PSRAM is memory, not storage.** It is why the knob can hold whole screen images.
- **Also on the board and unused:** an I2S audio output and a second chip that plays Bluetooth
  audio. The knob could make its own noises.

## Pictures and animation on the phones

The phones can draw anything a web page can: high-resolution pictures, animation, canvas, sound.
The limit is getting it to them, because every byte comes from the knob over its own Wi-Fi.

- **Measured:** a 209 KB page took 0.75 to 2 seconds to load from the knob, one phone at a time.
  Ten phones loading together share that.
- **So:** high-resolution stills at about 100 KB each are fine, and so is animation made by the
  page itself (CSS, canvas, sprite sheets). Video is not: 5 MB would take half a minute or more.
- **What limits the speed is not known.** The measured rate, 100 to 280 KB a second, is far below
  what the radio can do. The likeliest cause is the network stack's small default send buffer
  (5,744 bytes), which with a computer's delayed acknowledgements gives about that rate. Raising
  it is a configuration change and untried. The web server also answers one request at a time.
  Flash, memory and the processor are not the limit: the page is stored already compressed.
- **The second chip** is not used yet. Since 2026-12-12 it runs only an update page on its own
  Wi-Fi (`os/esp32/`); what it shipped with is backed up. Read on 2026-12-12: it is an ESP32-U4WDH (a classic ESP32, revision 3.1, two cores at 240 MHz,
  Wi-Fi and Classic Bluetooth, 4 MB of flash in the package), on a serial link (pins 48 and 38
  on the S3). Its shipped firmware, "TAIJI_KNOB_32" (ESP-IDF 5.4, built 2025-04-18), is a
  Bluetooth audio receiver (A2DP with AVRCP) that writes to I2S and has its own knob and serial
  code. So the audio DAC may be wired to it rather than to the S3; one community survey has the
  S3 playing through it on pins 39 to 41. Unchecked. Ideas: join the home or venue network on its radio while the S3 stays an
  access point; play sound through a Bluetooth speaker. Whether those two pins are the only connection is unchecked.
  The link was measured on 2026-12-14 with a test firmware since removed. The second chip
  receives on its pin 18 and sends on 23, which that firmware found for itself. With the
  second chip's access point running, 256 KB each way in 1 KB frames: 44 KB a second at 460800
  baud, 96 at 1 megabaud and 190 at 2, with nothing damaged. At 3, 4 and 5 megabaud the S3
  still received everything (up to 451 KB a second), and the second chip lost 1, 2 and 5 frames
  of 256. 4 MB at 2 megabaud lost one frame of 4096 going to the second chip.
  Since then the link is a network of the two chips at 2 megabaud (`os/main/link.h`), by
  Espressif's `eppp_link`, so TCP sends again what is lost. Two things had to be put right on
  the second chip before a firmware would go through it, both in its log as UART overflows:
  the UART's interrupt has to be one that runs while the flash is written
  (`os/esp32/sdkconfig.defaults`), and its buffer has to be emptied at 32 bytes, not the
  driver's 120 (`os/esp32/main/main.cpp`). An 831 KB firmware then went through the S3 and the link in 6.7 seconds, three times, with
  no overflow. The link as it now runs was then measured with `/link` on the S3, 1 MB each
  way over TCP. Before the S3 had the same change to its buffer it overflowed from 3 megabaud
  up, and a megabyte from the second chip took 73 seconds at 4 megabaud and broke off at 5.
  With it, neither chip overflowed or had a damaged packet at any speed, and the rates to and
  from the second chip in KB a second were 93 and 89 at 1 megabaud, 181 and 157 at 2, 266 and
  215 at 3, 335 and 266 at 4, and 406 and about 300 at 5. The owner set the link to 4 megabaud: 5 gains little and leaves less room for a chip whose
  interrupts are busy. At 4 the second chip took its own firmware through the link in 4.7
  seconds with no overflow. Not tried: the S3 receiving while it writes its flash or card. The S3's UART interrupt is not yet
  one that runs during a flash write.
  The owner found that the way round the USB-C plug goes in chooses which chip the computer talks
  to, so the second chip is reached by turning the plug over. Confirmed on 2026-12-12: it then
  appears as `/dev/cu.usbserial-*`, and its flash was read and backed up that way.
- **Total budget** is the free flash, about 6.6 MB for everything across all games.
- **Phones should keep what they have fetched**, so a picture is only sent once. Not built: the
  page is one file, sent whole each time.
- **Phones on the knob's Wi-Fi have no internet** through it, so nothing can be fetched from
  elsewhere reliably.
- **On the knob's own screen**, a full redraw took 44 to 106 ms when measured, so 10 to 20 frames
  a second.

## A shared TV screen

The knob runs the game and could serve a `/tv` page for the story, scores and reveals. The page
polls for public game state, so secret phone submissions only reach the TV when the game reveals
them. The browser draws the big-screen graphics and animations. It can run on the TV itself or on
a device that shares the page over AirPlay or casts the browser tab. Rendering and streaming video
from the knob would add work for its processor and Wi-Fi.

The QR code points players to the knob's join page in every setup. The game and the phone screens
work the same way once players reach that page.

- **Knob Wi-Fi.** Phones join the knob's network, then scan the game QR. A TV with a compatible
  browser can join that network too and open `/tv`.
- **Join the TV's LAN.** Leave the TV on its existing house or guest LAN and join the knob to that
  same LAN. The TV can then open `/tv` from the knob. The game QR uses the knob's LAN address, so
  players already on that LAN can skip the Wi-Fi QR. Guest networks that isolate devices may block
  access to the knob.
- **Both networks.** Explore using the second ESP to join the TV's LAN while the S3 keeps
  hosting the phones on the knob's Wi-Fi. The second chip could serve the TV page and receive
  public game state over the serial link. That link and the second chip's Wi-Fi are untested.

## Scoring in Would I Lie to Yule

Undecided. What was seen: long, elaborate stories were persuasive regardless of truth.

- **Today:** everyone names one bluffer. A right guess scores a point; the bluffer scores a point
  for each wrong guess.
- **"Pick the truthful ones" on its own changes little.** With exactly one bluffer, choosing who
  told the truth is the same question asked backwards.
- **What would change the game** is not knowing how many are bluffing: none, one or two. Then each
  player judges each story true or false, scores for each right call, and a bluffer scores for
  each person fooled. A truth-teller whom most of the table called a liar could earn a bonus, which
  rewards having a true story too good to believe.
- **A timer per speaker** (60 to 90 seconds, shown on the knob and the phones, with a buzz at the
  end) limits the elaboration directly and keeps the evening moving. It is the cheapest thing to
  try first.
- **A grilling**: a short time for the table to question each speaker, as the television format has.
- Proposal: add the speaker's timer, play again, and only then decide on true-or-false judging.

## Games

The owner's starter list, then additions. The writing of questions and prompts is most of the work in
most of these.

**From the owner**
- Would I Lie to Yule
- Who am I
- What am I describing
- Drawing in turns
- A money-ladder quiz in the manner of the television one (our own name, look and questions)
- Any popular quiz format
- Music quizzes through the phones, or a jukebox at home

**Hosted, phones as satellites**
- Two truths and a lie: each player types three statements; the table votes
- "We asked the table": everyone answers a question privately, then guesses the commonest answer.
  The table writes the content, so no question bank runs dry
- Who is most likely to: everyone votes for a person; points for agreeing with the table
- Guess where on a scale: one player sees a point on a scale between two opposites and gives a clue;
  the others turn the knob to where they think it is. Made for a knob
- Fastest finger quiz with the phones as buzzers (needs pushed state)
- Draw and guess: one draws on a phone, the others see it appear and type guesses
- Higher or lower, and estimation: closest guess wins
- Bingo caller, secret Santa draw, who goes first

**Baton games, no phones**
- Hot potato: the knob ticks faster under the fingers and goes off on someone
- Just a minute: talk on a subject without hesitation while the knob times and the table challenges
- Truth-or-dare and forfeit spinner
- Reaction duels

**One player on the knob**
- Noughts and crosses, draughts and patience, as the owner listed; patience is cramped on a round screen
- Safe-cracker: turn slowly and feel for the click. Made for the haptics
- Snake (a sibling project already has one), a bat-and-ball game with the knob as the bat, a lander
- Simon-style memory with lights and clicks

**What the list asks of the platform**
- Text typed on phones and shown to others (two truths, draw and guess)
- Pushed state (buzzers, drawing)
- Timers the knob and phones agree on
- Touch positions on the knob (board games)
- Scores kept across power-off (single-player high scores)

## A proposed order of work

1. Separate the table from the game, with Would I Lie to Yule as the first game and a menu on the knob.
2. One small knob-only game, to prove modes A and C. Hot potato or safe-cracker.
3. Maintenance mode: join the home network, update from a GitHub release.
4. A second phone game of a different shape ("We asked the table"), to test that the seam holds.
5. Pushed state, when a game needs it.

## Ideas from before this session that are still open

- The Bakelite meter on the knob's own screen (a sibling project's prototype has the needle and the haptic
  knock; its dial face is drawn for watts and would need redrawing)
- Internet from the venue's Wi-Fi, through the knob. Argued against for the game's sake: one radio,
  a flaky venue network makes the knob flaky, phones would flood it, sign-ins expire. Worth it only
  where there is no mobile signal. If built: opt-in, off by default, one attempt
- A Settings screen with more than the screen flip
- The slowness seen when someone joins was never explained. The knob's redraw was ruled out
- New sounds only reach a phone after its page is refreshed; a restart of the knob does not reload it
- The keepsake picture has not been tried with the painted scene
- An absent speaker is skipped by tapping on; there is no way to remove a player from the table
- The drawn SVG scene (commit `48d38b2`) is kept as an alternative to the painted one

## What phone browsers could do for us, and the daft ideas

Added 2026-12-12. From general knowledge of browsers, not tested on the knob.

### The one big constraint: the page is not "secure"

The knob serves plain HTTP from 192.168.4.1. Browsers reserve their most interesting abilities for
pages served over HTTPS, so today the phones cannot use: motion and tilt sensors, the camera, the
microphone, keeping the screen awake, installing the page as an app, keeping files for next time
(a service worker), or the share sheet.

Serving HTTPS from the knob is possible and would unlock all of those. It needs a real domain name
that the knob's own DNS answers with 192.168.4.1, and a certificate for it, renewed every three
months through maintenance mode. The certificate's private key must never be in the public
repository. The chip can do the encryption; how it copes with ten phones is untested. This is the
single change that most widens what games can do.

### Works today, over plain HTTP

- 3D and fast 2D drawing (WebGL, canvas), at the phone's full frame rate
- Synthesised sound and music (already used for the nudge)
- The phone speaking text aloud in a built-in voice, without internet
- Multi-touch drawing
- WebAssembly, so the C++ engines could also run inside the phone
- Vibration on Android (not iPhone)
- Phones acting in time with each other, if each works out its clock's offset from the knob's

### Would work with HTTPS

- Tilt and shake: steer, roll dice, a shake-off race, a marble on a tilting table
- Camera: a selfie on each player's bauble, photo rounds, a group picture in the keepsake
- Microphone: a cheer-o-meter, hum that tune
- Screens that stay awake through a round
- The page installed like an app, with its pictures kept on the phone so it opens instantly

### Daft ideas

- **The table as one screen.** Phones laid in a row each show a slice of one scene: the train
  runs off one phone and onto the next, Santa flies round the table in seat order.
- **A handbell choir.** Each phone is one note of a carol and lights up when it's that player's
  turn to tap. The table plays the tune together, or wrecks it.
- **A wave.** Light, colour or sound passing from phone to phone round the table; every phone
  flashes red at the reveal; the speaker's phone glows.
- **A big-screen page.** A laptop or television browser on the knob's Wi-Fi opens a scoreboard
  and host view made for a large screen.
- **The knob speaks.** Phones, or the knob's own audio output, read the question aloud.
- **Two knobs.** Linked directly by radio with no network: team buzzers, table against table.
- **The second chip** as a Bluetooth audio source to a speaker on the table, or as the radio that
  joins the venue while the S3 looks after the players.
- **The knob as a Bluetooth keyboard or remote** for a laptop or television.

### The SD card

Its value is content without reflashing, and size. Gigabytes against 6.6 MB of free flash.

- **Game packs as files:** question sets, picture rounds and sound clips copied onto the card from
  a computer. New content without a firmware release
- **Sound and short video** for rounds, once the download speed is sorted out
- **A record of each evening:** scores, keepsakes and, with the camera, photos
- Needs: the card's pins found, a driver written, and a way for the web server to send files from it

### Real-time play

Polling once a second rules out anything fast. With a pushed channel (WebSockets), ten phones on
one access point should manage delays of a few tens of milliseconds: enough for buzzers, shared
drawing and simple action games passed between phones. Untested.

### Correction: photos do not need HTTPS

Only the live camera feed does. A file picker works on a plain page and on a phone offers "Take
Photo" as well as the library. So a selfie for each player is possible today: the page shrinks it to
a small square, the knob keeps twelve of them in memory, and they appear on the baubles, the
leaderboard, the nudge and the keepsake. Photo rounds ("whose pet is this?") work the same way.
To check first: how large an upload the knob's web server accepts in one request.

## A name for the console

**Decided by the owner on 2026-12-12: Pass the Knob.** Not yet applied to the repository, the access
point's name or the firmware. It has not been checked for other products of the same name.
The rest of the brainstorm is kept below.
Each game keeps its own name; this is for the thing they run on.

- **Round Robin**: a round device, turns that go round the table, and a robin for Christmas
- **Lazy Susan**: the turning thing in the middle of a restaurant table that everyone reaches for
- **Twiddle**: what you do to a knob. Short and easy to say
- **Dial In**: what the phones do
- **Pass the Knob**: says how it's played
- **The Doofer**: what the British call the thing whose name they've forgotten
- **Hubbub**, **Chinwag**, **Natter**: after the chatter it caused
- **Turntable**, **Round Table**, **Ringmaster**, **The Baton**, **Dial-a-Game**, **Bakelite Arcade**

## Colossal Cave

Added 2026-12-12. A target game; not started.

One player on the knob. The whole text adventure, with words chosen by
turning and tapping instead of typing. Optionally a picture of each location, made with an image
generator from the location's full description.
- Use the Open Adventure source, which is published under a BSD licence with its authors'
  permission, and keep its licence notice. Don't rewrite the game from memory.
- The game and its text are small and fit in flash easily.
- Input: the knob offers the words that make sense here (directions first, then verbs, then the
  things in view and carried), so nothing is typed. A phone could serve as a keyboard and a
  bigger page of text for those who want it.
- The round screen holds about eight short lines, so long descriptions scroll with the knob.
- Pictures: about 140 locations. At the knob's screen size, roughly 20 KB each, so under 3 MB
  and within the free flash. Larger ones for a phone would want the SD card.
- The twisty little passages, all alike, should of course all have the same picture.
