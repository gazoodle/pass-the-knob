# User feedback, 2026-12-23

The owner dropped off the gift Knobs on 2026-12-23 and showed Trivia, with seven people on
phones. The reception was good everywhere, and people were still confused about how to
work the system. This is what the owner reported on 2026-12-23 and 2026-12-24. Nobody but
the owner is named or described here.

What is being done about it is the style and UX guide (`docs/style/README.md`). A fault
that is not a matter of style is in `BACKLOG.md`.

## How the knob is worked

- An answer in green beside one in red made people think one was right and one wrong.
  Trivia's answers on the knob are coloured for A, B, X and Y on a controller, and no
  other game's are.
- An answer could not be tapped, though a twist and a tap work elsewhere.
- The help films helped those who saw them a good deal. People were often not looking,
  and missed them.
- A game's words rolling up its page by themselves confused everyone. Taken out on
  2026-12-24.
- Pages of the knob's round that come and go with who is about confused the owner and the
  table, and he couldn't explain it. He wanted the settings, they weren't there, and he
  set someone's home Wi-Fi only because he knew `/config`.

## Phones

- There was too much going on on the phone.
- People didn't notice the countdown in Trivia on their phones.
- No phone has ever made a nudge's noise. Mended on 2026-12-24, and not yet tried on a
  phone.
- **A phone stopped talking to the knob and wouldn't come back.** It was the owner's. It
  didn't refresh or do anything: it was jammed, while everyone else went on playing, and
  others said theirs was a bit sluggish. He restarted the knob, which brought the table
  back as it should. Later it happened again, and that time he cleared the table. His
  worry: that memory was traded for the speed of cloning a Knob, when buffers were made
  larger because copying took so long, and that it was taken from what real games need.
- **After the table was cleared, someone played Trivia on the knob, and every phone showed
  the answers, none of which worked.** The owner explained it away as their being
  observers. Found in the code: a phone with no seat gets Trivia's answers as buttons that
  are switched off, with no words to say why (`games/trivia/web/src/main.jsx`).
- **One person took a call and then couldn't find the way back to the game.**
- **One person locked their phone and then somehow joined again, which left a player
  nobody was.**
- **One person ended up off their page during the horse race.** The owner isn't sure what
  they had instead: a search page, or the address bar.

## Yule

The owner asked why Yule is still spoken of as though it were special. His ruling that it
look and feel as the prototype did was to stop it changing while it moved to this
repository. It is here now, it is a game like every other, and the rules apply to it too.
