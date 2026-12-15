# tools/playtest

A table of invented people plays a game on the knob in `tools/sim`. Each person is played by
Claude, has their own phone in a headless browser, and can see the big screen. Afterwards each
says what confused, annoyed or pleased them, and a report pulls the run together. It is for
finding what a newcomer misreads or gets stuck on before real people do. `tools/monkey` checks
what must always hold, and this does something different: it shows what people make of the
games.

    tools/playtest/run --game yule                        newcomers, the family table
    tools/playtest/run --game yule --knowing              people who have read the help page
    tools/playtest/run --game yule --after <run folder>   the same people again, remembering that run
    tools/playtest/run --game horserace --power-cut 4     the USB cable comes out 4 minutes in
    tools/playtest/run --game horserace --power-cut 4,saving   ... while the knob is saving
    tools/playtest/run --game tictactoe --dry             random players and no model, to try the plumbing

Other options: `--table <file>` (default `tables/family.json`), `--calls <n>` (1200) and
`--minutes <n>` (120), the caps on a run; `--effort low|medium|high` for the players (medium);
`--seed <n>` for the knob's random numbers; `--port <n>` (8120; check it is free with `lsof`
first, since other sessions leave `tools/sim` running); `--home-network` to start the knob on
a home network, which skips its Wi-Fi code.

It needs the packs in `build/packs` (`tools/pack`) and Claude credentials: `ant auth login`, or
`ANTHROPIC_API_KEY` in the shell. `run` installs `@anthropic-ai/sdk` and `playwright-core` here
on first use, and uses the headless Chromium that Playwright keeps, as `tools/look` does.

## What a run is

- The players are Claude Sonnet 5.5. Each has their own time: a person is asked what they do
  next when what they last did is over, so whoever taps the knob is asked again a second
  later while someone else is still talking. A "round" in the record is one such asking, of
  whoever was free. A person sees only
  what they would see at the table: the knob's screen if they are holding it, or if whoever
  holds it has held it up in the last quarter of a minute, their own phone
  as a picture with a numbered list of what can be pressed or typed in, and the television
  when it changes. They hear what others say aloud. Their memory is a line for each thing they
  did and noticed, sent with every request. They are not Claude Code agents, so they can't
  read the repository.
- Their tools are what a person has: press, type, choose and scroll on the phone, reload it, go back,
  scan the knob's screen with its camera (only one they can see), or a code on the television from where they sit, twist, tap, hold and swipe
  the knob while holding it, hold it up for the table to see, hand it on, speak, think (notes only they see, which are what the playtest is for), wait,
  and stop. Someone marked `unplugs` may also pull the cable out.
- Joining works as it does on a knob out of the box. The knob is its own Wi-Fi, scanning the
  Wi-Fi code joins it, as does picking "Pass the Knob" in the phone's settings, and the page's
  code opens only on a phone that has joined.
- Everyone decides at once from the same moment. Then their actions are carried out in turn,
  whoever holds the knob first, and the engine's clock moves on by as long as the slowest of
  them takes a person (`takes` in `players.mjs`). While they think, the engine's time stands
  still, so a 60-second turn is 60 seconds of the players' actions, not of waiting for a model.
- A power cut stops the engine as the plug coming out would (`tools/sim.cpp`), and 15 seconds
  later whoever holds the knob pushes it back in. The phones lose the knob and find it again
  by themselves, as `web/table.js` does.
- Afterwards each person answers questions about the evening in character. Then Claude Opus
  5.5 reads the whole run (every action, the knob's log, page faults and the answers) and
  writes `report.md`. It ranks what several people did above what one person said.

## What a run leaves

A folder in `build/playtest/`: `report.md`, `rounds.txt` (every action and what came of it),
`debriefs.json`, `knob.log` (all the engine said), `faults.txt` (page errors and browser
dialogs, each saying when it came, and whether it was around a power cut or is a page only
Knob OS serves), `run.json` (the options, rounds, model calls and tokens), and `pictures/` (every
phone, the knob and the television, round by round). The calls and tokens are counted, and a
run cut short by a cap says so.

## What it can't tell you

- Fun, reliably. A model asked whether it enjoyed something tends to say yes. The report is
  told to weigh what people did over what they said, but treat its verdict on fun as a hint.
- Anything physical: the clicks, the haptics, the glare, a 4.5 cm screen at arm's length, the
  knob going round a table. A picture of the screen is not the screen in a hand.
- How a child or an old person really behaves. The personas are sketches, and a model playing
  a seven-year-old is a caricature. What their limits enforce is how much of a phone's words
  they are given (`reads`), but they still see the whole screenshot.
- Phones wandering off the knob's Wi-Fi during a power cut. Here every phone finds the knob
  again within seconds, which is kinder than real phones are.
- How hard a game against the clock is. Left alone the players are never lost for a word: a
  table of them filled every box of Starts With… in half a minute and ended the round early,
  which its owner has seen once in thirty years of playing. So each is told that being as
  slow and as stuck as their person is what the run is judged on, and each turn the harness
  throws the dice for them: their mind is blank, slow or clear, as often as the person's
  `blanks` in the table says (0.3 if it says nothing). It is still a guess at how people are,
  so be wary of what a run says about having time to spare.
- Codes shown during a game. A scan only finds the navigator's Wi-Fi, page and settings codes,
  and the two the console's page draws on a big screen.
- Knob OS's own pages other than `/help`. `/about` and `/config` aren't in the simulator.
- A real knob. The driver works the engine through `tools/sim.mjs` and sets its clock, so it
  can't be pointed at a knob's `/ws`.

The people in `tables/` are invented. Nobody real goes in a table, a run or a report.
