# Starts With…: decisions

The owner's rulings for this game, moved here word for word from `CLAUDE.md` on 2026-12-15. What every game shares is still there.

- **Starts With…** (owner, 2026-12-14; built the same day as `games/startswith/`, and the
  owner approved its questions):
  - A short game unless the marshal chooses the long one (owner, 2026-12-15). Why: twelve
    rounds of eighteen is a long evening.
  - Up to 12 rounds. The knob is spun for a random letter, never the same one twice in a game
    and never Q, U, V, X, Y or Z, and every answer in the round must start with it.
  - A round has 18 questions, each under six words. There are 216 in twelve fixed sets, so a
    boy's name and a girl's name are never in the same round. Some letters have no answer to
    some questions, and that is accepted.
  - The table may choose a short game instead: up to 8 rounds of 12 questions, the first 12
    of each set.
  - Everyone has a phone and their own sheet, the same for all, written in 3 minutes (owner, 2026-12-14; it was 2½, and is still to
    be tuned in play). A box takes anything, and hints to everyone when an answer does not
    start with the letter. When the time is up the boxes can no longer be changed.
  - A point is for an answer the table judges valid and that nobody else gave.
  - Sides are only a way of scoring: any arrangement of any sizes, each person scoring for
    themselves as well. A side's score is the average of its members', so it is fractional.
    Why: with a sum the bigger side would win however badly it played.
  - Marking is a question at a time, with everyone's answers to it on the phones and the big
    screen at once (owner, 2026-12-15; built the same day). An answer stands unless a phone
    challenges it, and exact matches are paired at once, by name. A phone may say its answer
    is the same as another's. A tap on the knob goes on to the next question. Why: it was
    each person reading in turn with every answer entered on the knob, 162 taps a round for
    four people, and a first playtest got through 7 questions in 20 minutes and nobody would
    play again. The owner chose this over one tap an answer: anyone can still read theirs
    out, there is no ambiguity, and it plays as paper can't, so it uses the technology.
    Nothing is struck out silently, as before.
  - **A challenge, or a claim that two answers are the same, is a vote on the phones**
    (owner, 2026-12-17; built the same day), not a twist and a tap on the knob, which it
    replaces. Everyone votes but the people the answers belong to, and whoever challenged
    has voted against. The vote ends when everyone with a page open has voted, or after 20
    seconds, and the majority of the votes given decides. A tie leaves things as they were:
    the answer stands, and two answers are not the same. Several raised at once are voted on
    in turn. Why: on 2026-12-15 the second player didn't understand the challenge, and once
    they had challenged they were also holding the knob, which confused them completely.
    The owner: "you needed the phone to challenge, so the resolution stays there".
    - The vote is open: every page shows each person's face on the side they voted for as
      they vote (owner: "it's there for fun").
    - A vote is final (owner). An answer a vote has settled can't be challenged again, and
      two answers a vote said differ can't be claimed the same again. It replaces putting a
      decision right by raising it again.
    - A phone has one "Challenge an answer" button, which lists what it may challenge or
      claim is the same as its own, with answers already settled left out (owner). It pulses
      gently while nothing is being voted on. The vote's buttons pulse until the phone has
      voted. A big screen shows the vote large, and between votes says that a challenge is
      made on a phone.
    - Each question waits at least 15 seconds before the knob may go on from it, to give
      time to read the answers and challenge one (owner: "there has to be time to review and
      interact"). Every phone has "Looks fine", and once everyone with a page open has
      pressed it the wait ends. A vote holds the wait. The time is on every page and round
      the dial, and the dial says "Give them a moment" until it is over. Only the vote's time
      is felt on the knob, because a click a second through every question would be too
      much. 15 and 20 seconds are numbers to tune (`review_ms` and `vote_ms` in `game.h`).
    - A vote's opening and its end are a tap on the knob, and a phone that can vibrate does
      as a vote opens (an iPhone can't, from a page).
    - Builder's choices: someone seated with no phone has no vote, and challenges out loud
      for someone with a phone to raise. With two at the table a challenge always wins,
      since only the challenger votes.
  - The dial shows the letter as large as it can, with a ring that starts full and empties
    with the time. The big screen shows the questions in two columns, with the names of those
    who have typed anything against each and never an answer, a bar that shortens with the
    time, and a tick for the last seconds (to be tried on a television).
  - **The letter is on an ivory tile, on the dial and on every page** (owner, 2026-12-15;
    built 2026-12-16): a slightly rounded off-white square with a dark letter, as in a word
    game. Why: an "O" beside the bar of the time looked like the time remaining.
  - **A round everyone has finished ends early** (owner, 2026-12-16; built the same day):
    once every box at the table is filled, the writing ends 3 seconds after the last
    change, and the time on every page flashes "Everyone has finished. Ending in 3" (the
    kit's `Countdown`, `notice`). The dial says "Everyone has finished". The builder's
    choices: each change starts the 3 seconds again, because the last box is filled by its
    first letter while the rest of the word is still being typed, and an emptied box gives
    the round its time back. `all_done_ms` in `game.h` is the number to tune.
  - **The whirl before a letter is in no order** (owner, 2026-12-16), and never the same
    letter twice running. Why: it went through the letters in order, and the owner saw A to Z.
  - During the game a player sees their own total and nobody else's. The leaderboard is shown
    at the end only. Why: so nobody gives up part way. The evening's medals go to people, not
    sides, and the sides' table is shown beside them.
  - A hold on the dial during a game opens a menu (carry on, end the round, end the game,
    leave), the game's own until the engine has one for every game (below).
  - It needed nothing new from the engine: the sides are the game's own, and the leaderboard
    is held back by not reporting scores until the end. The letter is drawn at 96 pixels,
    the largest font there is; a 128-pixel one is in `BACKLOG.md`.
- **Two answers are the same whatever their capitals, accents, punctuation, a leading "the",
  "a" or "an", or "and"** (owner, 2026-12-29: "accents count as the same", and of "The
  Mouse" and "Mouse", "the Mouse ruling stands"; `plain()` in `games/sdk/typed.h`, which
  Pub Quiz shares). Why: on 2026-12-27 an iPhone's curly apostrophe kept two answers apart.
  Nothing more of a sentence is taken apart (plurals, word order, abbreviations), which was
  the builder's: a rule there starts to pair answers that differ, and a claim is for those.
- **The marking goes on from the phones** (owner, 2026-12-29; `go_on()` in `game.h`,
  `await()` in `main.cpp`): the next question comes when everyone with a page open has
  said "Looks fine", and otherwise on the go-ahead once the wait to read is over, which is
  the marshal's on their phone, or a tap on the knob with no marshal. Why: the ruling that
  the knob is only for a spin in a game played on phones (`docs/style/knob.md`). The
  go-ahead for a table where someone hasn't pressed was the builder's.
- **Two answers one slip of the thumb apart are put to the table's vote by the game**
  (owner, 2026-12-29; `spot()` in `game.h`, with `slip()` from `games/sdk/typed.h`), as a
  claim nobody made, when their question comes to be marked. The game never decides it
  alone, and answers are not checked against a dictionary. Why: on 2026-12-27 a misspelt
  answer scored beside the one it was meant to be, and only one of the two could say they
  were the same. A dictionary would call the names and places that are the best answers
  wrong. Not with two at the table, where nobody is left to vote, which was the builder's.
