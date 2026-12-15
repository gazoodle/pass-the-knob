// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The marshal's role in words, once, for the kit's Marshal and for table.js's own controls on
// the pages not yet moved to the kit. It was in table.js until that grew too long (2026-12-15).

// What a phone says of the marshal's role, and the button it offers, if any: `say` is what
// the button tells the knob. `turned_down` is that this phone asked and was not made the
// marshal. With a marshal, an asking is theirs to answer or the table's to overrule, and the
// knob's only once they have gone (engine/role.h, where `ask` in the table comes from).
export function role(table, turned_down) {
  const { you, marshal, asking, ask, table: names } = table;
  const pause = 'at the next pause if a game is in play';
  if (asking >= 0 && ask) {
    const mine = asking === you, theirs = marshal === you, knob = ask.by === 'knob';
    const more = ask.short === 1 ? 'one more person' : `${ask.short} more people`;
    const how = knob ? ` ${names[marshal]} has gone, so the knob asks whoever holds it to agree, ${pause}.`
      : ask.by === 'wait' ? ` ${names[marshal]}’s page is closed. If it stays closed for a minute, the knob asks whoever holds it.`
      : theirs ? '' : ` ${names[marshal]} can hand it over.`;
    const overrule = knob || theirs ? ''
      : mine ? ` Or the table can back you, which takes ${more}.`
      : ask.backed ? ` You back ${names[asking]}, and it takes ${more}.`
      : ` Or the table can overrule, which takes ${more}.`;
    return {
      words: `${mine ? 'You have' : `${names[asking]} has`} asked to be the marshal.${how}${overrule}`,
      button: knob || mine || ask.backed ? null : { say: 'support', words: theirs ? 'Hand it over' : `Back ${names[asking]}` },
    };
  }
  return {
    words:
      asking === you ? `You have asked to be the marshal. The knob asks whoever holds it to agree, ${pause}.`
      : asking >= 0 ? `${names[asking]} has asked to be the marshal. The knob will ask whoever holds it, ${pause}.`
      : marshal === you ? 'You are the marshal: you keep the table in order.'
      : turned_down ? 'You were not made the marshal. You can ask again in a little while.'
      : marshal >= 0 ? `${names[marshal]} is the marshal, who keeps the table in order.`
      : 'Nobody is the marshal yet. The marshal keeps the table in order: seats people with no phone, puts names right and picks the game.',
    button: marshal === you || asking >= 0 || turned_down ? null : { say: 'marshal', words: marshal >= 0 ? 'Ask to be the marshal instead' : 'Be the marshal' },
  };
}
