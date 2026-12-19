# Pick up and play

[Track the work on GitHub](https://github.com/gazoodle/pass-the-knob/issues/1)

Someone at a party asks what the Knob does. Hand it over. Can they get from
the end of the boot movie to a playable Trivia question in **30 seconds**,
without help or a phone? Can they tell how to answer and what happened next?

Every game should eventually support a whole game with nobody docked. Some
still need friends in the room. Phones add private information, individual
scores and simultaneous play. The big screen lets the room follow along.

## First release

### 1. Boot into the games

Hold the last frame of the movie until the first twist. On a new or reset
Knob, show the **What next?** pages until the owner taps **Acknowledge**.
That opens the illustrated carousel. Later boots go straight from the
first twist to the carousel. Twist either way to browse
the games on the card and tap to launch. Leaving a game returns to its cover.
Use the existing navigator and pack pictures. Give a blank card a clear way
to recover. Test the first-use guide and factory reset separately so a new
owner gets the same invitation to play.

Keep a small, discoverable menu affordance outside the run of covers. **Join**
shows the Wi-Fi step only if needed, then the page code. Back restores the
selected cover. A phone connecting must never take the dial away from someone
browsing. Keep the marshal's explicit game choice, the big screen's joining
codes and existing restrictions on settings and reset.

### 2. Make Trivia the worked example

Trivia comes first. All eleven packs have illustrated covers. After 15
seconds alone on a cover, [The Inspector](twiddle/eye.html) slides in,
looks around, blinks and squints. Tap to dismiss it or twist to browse.
Both poses live in the console pack. An older pack keeps the cover visible.
Check the title and focal point at arm's length on the round display.

![Round covers rendered by the engine and the idle eye](game-covers.png)

With nobody docked, try ten questions and one shared Knob score. Passing
the Knob changes who answers without asking for names. Use the real question
pack, timer, scoring and results. Keep the marshal's choices for group games.

| Moment | What the holder sees or does |
| --- | --- |
| Cover | Trivia. Tap to play. |
| Category | Pick a category with a twist and a tap. |
| Question | Read the question and current choice. Twist to browse. |
| Choice | Tap to answer. The first choice is tappable immediately. |
| Locked in | Show that the answer counted. Wait only for active players. |
| Reveal | Show the right answer and the result. Advance automatically. |
| Finish | Show the score. Offer another game with a way back to the covers. |

Give each screen one job. Keep the timer at the rim, bring back a hint
after hesitation and avoid colour-only feedback. Check long text on the
round display. A phone should say when to act or whose turn to watch.

### 3. Grow the game

Hold during a question to pause after the reveal. Hold again at the break
for codes. Tap to close them, then tap to resume. A phone arriving
independently can watch until the next
question. Start its score then. Keep earlier points with the Knob. Check
that reconnecting restores a seat and losing the last phone leaves a
playable game. Preserve answer secrecy, category turns and pause behaviour.

These are trial defaults. Record changes from the playtest in the game
decisions before copying the pattern.

## Work in order

1. [Open on a twist-to-browse, tap-to-play game carousel](https://github.com/gazoodle/pass-the-knob/issues/2)
2. [Put Wi-Fi and QR codes behind Join on the Knob](https://github.com/gazoodle/pass-the-knob/issues/3)
3. [Give Trivia its illustrated carousel cover](https://github.com/gazoodle/pass-the-knob/issues/4)
4. [Play a complete game of Trivia with nobody docked](https://github.com/gazoodle/pass-the-knob/issues/5)
5. [Make one action obvious at each step of Trivia](https://github.com/gazoodle/pass-the-knob/issues/6)
6. [Let people join a running Trivia game between questions](https://github.com/gazoodle/pass-the-knob/issues/7)
7. [Run an uncoached carousel and Trivia playtest on hardware](https://github.com/gazoodle/pass-the-knob/issues/8)
8. [Plan phone-free play and covers for the remaining catalogue](https://github.com/gazoodle/pass-the-knob/issues/9)

Ship the carousel and Join together. Cover art and dial-only rules can
progress independently once the launch path works. Bring them together for
the prompt pass. Test the full journey with late joining before rollout.

## Test at a table

On 19 December 2026 the USB dev Knob verified all eleven packs. On OS
2026.12.4-b3, four consecutive USB resets reached the Trivia cover in
11.08–11.11 seconds from boot, including the 84-frame movie (4.93 seconds).
The intermittent ping stack overflow seen on b2 did not recur after
suppressing the link's informational log. Repeat on battery power.

The host tests completed ten questions, timed out once, scored nine,
replayed and returned home. They also covered a remembered table, two late
arrivals, an early answer attempt, reconnecting and losing the last phone.
These checks leave the [uncoached hardware trial](https://github.com/gazoodle/pass-the-knob/issues/8)
open. The 30-second target still needs a first-time player.

From OS 2026.12.4-b4 the movie waits for a twist. Include the time spent
discovering that gesture in the 30 seconds.

Give a newcomer a switched-off Knob. Say nothing. Record the build, boot
state, time from movie end to question, time to answer, false starts and
any help needed. Watch whether they understand the reveal and can return
to the games. Then ask a friend to join while play continues. Repeat with
a fresh player after changes. Check both a new unit and one with remembered
seats. Run the existing connected game with phones, a controller and a TV.

## Beyond Trivia

The [catalogue review](https://github.com/gazoodle/pass-the-knob/issues/9)
tracks the remaining trials. These observations come from starting each
pack on the host with no seats. A complete game still needs to work from
the cover through the final score and back home.

| Game and trial | What happens today |
| --- | --- |
| [Horse Race](https://github.com/gazoodle/pass-the-knob/issues/10) | A solo tap starts the countdown. Follow “Twist right” and “Twist left” to gallop, then “Tap to jump” at a hurdle. The host test finishes three races and starts a new cup. Try it with a first-time rider. |
| [Hot Potato](https://github.com/gazoodle/pass-the-knob/issues/11) | Tap for a 30-second solo challenge or twist to pick “Pass it on”. Each completed task stops the fuse for a three-beat hand-off. The holder loses at the bang. Try passing the Knob with real hands. |
| [Round the Houses](https://github.com/gazoodle/pass-the-knob/issues/12) | Two people can share a score without choosing partners. Describe for a minute, tap for a point or swipe to skip. Swap roles after the score. Test whether a new describer keeps the next word private. |
| [How Much of a Knob?](https://github.com/gazoodle/pass-the-knob/issues/13) | With no phones, read aloud and tap, twist a secret score and tap to hide it. Pass the Knob. The next holder holds to guess from 5. Swap roles for the second turn. |
| [Pub Quiz](https://github.com/gazoodle/pass-the-knob/issues/14) | Pick one category and answer six questions aloud. Tap to reveal, twist to choose Wrong or Right and tap to mark. A second tap alone cannot mark the answer. |
| [Starts With…](https://github.com/gazoodle/pass-the-knob/issues/15) | One minute for up to twelve categories. Tap for a fresh answer. Twist left and tap to skip a duplicate, or twist right to undo the choice before tapping. |
| [Ravenous Raptors](https://github.com/gazoodle/pass-the-knob/issues/16) | The dial shows the moving food, gold bite zone and highlighted target. Check hits, misses and frame rate on the S3 against the TV view. |
| [Would I Lie to Yule?](https://github.com/gazoodle/pass-the-knob/issues/17) | The winking Santa cover opens a three-player gate. The secret bluff and private votes need a safe hand-off. |
| [Noughts and crosses](https://github.com/gazoodle/pass-the-knob/issues/18) | The X and O cover already goes straight to the board with “Your go”. |
| [Colossal Cave](https://github.com/gazoodle/pass-the-knob/issues/19) | This pack is hidden. With hidden packs enabled, the new cover leads to End of Road and Start exploring. |

### Local checks for 2026.12.5

The host ran the seven changed games above with no joined phones. The checks
included opposite secret ratings, a second tap at the quiz reveal, skipping
and reinstating a spoken answer, and matching a raptor bite to the highlighted
piece. Noughts and crosses accepted a corner, ignored a second tap on it,
finished, replayed and returned to the cover. Cave stayed out of the normal
carousel. With hidden games enabled, we entered the well house, paged through
long text, saved and resumed in the Debris Room.

These were simulated inputs. Coaching, hand-offs between people and the
Raptors refresh rate on the S3 still need checking in person.

### Three-person Yule trial before implementation

1. Number three places around the table. Use folded slips for two true stories
   and one bluff. Use a blank slip on top to stand in for the pass screen.
2. Pass clockwise. Only the next holder can lift the blank slip (hold), see
   their role and cover it again (tap). Tell the stories aloud.
3. Pass again to vote by number. Each holder records a private choice, covers
   it and passes on. Reveal the votes and the bluffer together at the end.
4. Repeat with a double tap, a backwards twist and an interrupted pass.
   Record when anyone needs help or sees a prior choice. The shared screen
   can show whose turn it is, but no private information.
