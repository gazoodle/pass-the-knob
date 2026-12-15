# Colossal Cave: decisions

The owner's rulings for this game, moved here word for word from `CLAUDE.md` on 2026-12-15. What every game shares is still there.

- **Track the Colossal Cave artwork, including its full-resolution masters and previews**
  (owner, 2026-12-13). Start knob integration from the
  [artwork handover](games/colossal-cave/README.md).
- **Colossal Cave** (owner, 2026-12-13, after two rounds of its dial with Codex):
  - The room has two lists, Move and Interact, and a swipe left or right changes between
    them. Why: as tabs to tap they were 3 mm high, and a tap beside them walked into a room.
  - A way out is called by its compass direction where it has one, with the room's name under
    it once the player has been there.
  - A thing is chosen first, in the room or in the inventory, and then what to do with it.
    The same verbs are offered for every thing, so the list gives no puzzle away.
  - A thing lying in a room keeps its place while the player stays there.
  - The room shows the start of the game's words at 14 pixels, cut at a word, and the full
    text keeps the game's paragraphs. A swipe up or down reads on by a page.
  - A magic word the game has said, or the player has typed, is offered as an action from
    then on. A phone at the table can type a command, and so can the dial, a letter at a time.
  - The adventure is kept on the card after every command, and starting the game again
    offers Continue or a new one. What is kept is the seed and the commands, played again
    (`games/colossal-cave/journal.h`). Why: nothing of the game's insides is saved, so a new
    build can read an old save, and it is exact even in the middle of a question.
  - The card was cleared of everything on 2026-12-13, the demo files it shipped with
    included, to make room. Its backup is where the paragraph above on `/card` says.
- **Colossal Cave is hidden** (owner, 2026-12-14): its pack has a `hidden` file, so a knob
  leaves it out of its games, and `tools/sim` shows it all the same. Why: it is too hard to
  play as it is, there is no time to mend it before Christmas 2026, and it can only be mended
  where it can be played.
