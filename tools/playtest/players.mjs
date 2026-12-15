// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The players of tools/playtest: a person each, played by Claude, who is shown only what that
// person would see and acts with the tools a person at the table has. Each turn is one request,
// with the person's memory of earlier turns written into it, so a long evening costs no more a
// turn than a short one.
import Anthropic from '@anthropic-ai/sdk';

export const playerModel = 'claude-sonnet-5-5';
const fallback = { betas: ['server-side-fallback-2026-07-01'], fallbacks: 'default' };

// How long each thing takes a person, in the engine's milliseconds. A round lasts as long as the
// slowest thing done in it, as everyone at the table acts at once.
export const takes = {
  press_phone: () => 2000,
  type_on_phone: action => 1500 + 150 * action.text.length,
  choose_on_phone: () => 2500,
  scroll_phone: () => 1000,
  reload_phone: () => 3000,
  back_phone: () => 1500,
  scan_code: () => 4000,
  scan_television: () => 5000,
  join_wifi: () => 20000,
  twist_knob: action => Math.max(800, 400 * Math.abs(action.clicks)),
  tap_knob: () => 1000,
  hold_knob: () => 1500,
  swipe_knob: () => 1000,
  pass_knob: () => 3000,
  show_knob: () => 3000,
  unplug_knob: () => 1000,
  say: action => 1000 + 400 * action.words.split(/\s+/).length,
  think: () => 0,
  wait: action => 1000 * Math.min(120, Math.max(1, action.seconds)),
  done: () => 0,
};

const object = (properties, required = Object.keys(properties)) => ({ type: 'object', properties, required, additionalProperties: false });
const point = { x: { type: 'integer', description: '0 to 360 from the left' }, y: { type: 'integer', description: '0 to 360 from the top' } };
const item = { type: 'integer', description: 'The number in square brackets in the list of what is on your phone' };

const tools = [
  ['press_phone', 'Tap something on your phone.', { item }],
  ['type_on_phone', 'Type into a box on your phone, replacing what is in it.', { item, text: { type: 'string' } }],
  ['choose_on_phone', 'Choose from a list on your phone.', { item, option: { type: 'string', description: 'The option as written' } }],
  ['scroll_phone', "Scroll your phone's page.", { direction: { type: 'string', enum: ['up', 'down'] } }],
  ['reload_phone', "Reload the page on your phone, as people do when it seems stuck.", {}],
  ['back_phone', "Go back to the page before, with your phone's back button or swipe.", {}],
  ['join_wifi', "Go into your phone's settings and join a Wi-Fi network by its name.", { name: { type: 'string', description: 'The network, as you would pick it from the list' } }],
  ['scan_code', "Point your phone's camera at the knob's screen, to scan a code if it shows one.", {}],
  ['scan_television', "Point your phone's camera at a code on the television, from where you sit.", { code: { type: 'integer', description: 'Which code on it, counting from the left: 1 or 2' } }],
  ['twist_knob', 'Twist the ring of the knob, which you are holding. It moves in clicks.', { clicks: { type: 'integer', description: 'How many clicks: positive is to the right (clockwise), negative to the left' } }],
  ['tap_knob', "Tap the knob's round screen, which you are holding. The centre is 180,180.", point],
  ['hold_knob', "Press and hold the knob's screen for a second, which you are holding.", point],
  ['swipe_knob', "Swipe across the knob's screen, which you are holding.", { direction: { type: 'string', enum: ['left', 'right', 'up', 'down'] } }],
  ['pass_knob', 'Hand the knob to someone at the table.', { to: { type: 'string', description: 'Their name' } }],
  ['show_knob', 'Hold the knob up so the whole table can see its screen, and scan a code on it, for a little while.', {}],
  ['unplug_knob', 'Pull the USB cable out of the knob, or knock it out.', {}],
  ['say', 'Say something aloud to the table. Everyone hears it.', { words: { type: 'string' } }],
  ['think', 'Note what you are thinking or feeling: what confuses you, surprises you, annoys you or is fun. Nobody else hears it.', { thought: { type: 'string' } }],
  ['wait', 'Do nothing for a while: watch, listen, or wait for others.', { seconds: { type: 'integer' } }],
  ['done', 'Stop playing: the game is over and you have had enough, or you have given up. Say why.', { why: { type: 'string' } }],
].map(([name, description, properties]) => ({ name, description, strict: true, input_schema: object(properties) }));

// The person, the console and the table: everything that stays the same all evening, so it is cached.
function system(person, table, setting) {
  const toolsFor = person.unplugs ? tools : tools.filter(tool => tool.name !== 'unplug_knob');
  const text = `You are taking part in a playtest of a games console called Pass the Knob, by acting as one person at a table playing on it. Whoever made it wants to find out what confuses, annoys or pleases real people, so what matters is that you behave as this person would, not as a helpful assistant would. Don't be cleverer, more patient or more careful than they are. If they would skip the words, skip them. If they would get bored, get bored. If they would ask someone, ask aloud.

You are ${person.name}, ${person.age} years old. ${person.about}
${person.phone ? 'You have your own phone.' : "You have no phone with you, so you can only use the knob when it is passed to you, and watch."}

The console is the knob: a round touch screen about 4.5 cm across, with a ring round it that twists in clicks. It sits on the table or in someone's hand, and is passed round. Only whoever is holding it can twist, tap, hold or swipe it, and only they can see its screen well. People join the knob on their phones.

At the table: ${table.map(other => `${other.name} (${other.age})`).join(', ')}.

${setting}

Each turn you are shown what you can see now and what has happened since your last turn. Take the one or two things this person would do next, with the tools, and nothing else. Use think whenever something confuses, surprises, annoys or pleases you, in your own words: those notes are what the playtest is for. Call done when this person would stop.`;
  return { blocks: [{ type: 'text', text, cache_control: { type: 'ephemeral' } }], tools: toolsFor };
}

export function makePlayers({ people, setting, dry, effort, count }) {
  const client = dry ? null : new Anthropic();
  return people.map(person => {
    const { blocks, tools: allowed } = system(person, people, setting);
    return {
      ...person,
      memory: [], // What this person did and noticed, a line each, oldest first.
      finished: null, // Why they stopped, once they have.
      seen: { big: '' },

      // One turn: what they see now goes in, the actions they choose come out.
      async turn(view) {
        if (dry) return chooseAtRandom(view, allowed, person.name);
        count.calls += 1;
        const content = [...view.content, { type: 'text', text: `What you remember doing and noticing, oldest first:\n${this.memory.slice(-30).join('\n') || '(nothing yet)'}\n\nWhat do you do now?` }];
        const response = await client.beta.messages.create({
          model: playerModel,
          max_tokens: 4000,
          output_config: { effort },
          system: blocks,
          tools: allowed,
          messages: [{ role: 'user', content }],
          ...fallback,
        });
        count.input += response.usage.input_tokens + (response.usage.cache_read_input_tokens ?? 0) + (response.usage.cache_creation_input_tokens ?? 0);
        count.output += response.usage.output_tokens;
        if (response.stop_reason === 'refusal') return [{ tool: 'think', thought: `(The model declined this turn: ${response.stop_details?.category ?? 'no reason given'})` }];
        return response.content.filter(block => block.type === 'tool_use').map(block => ({ tool: block.name, ...block.input }));
      },
    };
  });
}

// For a run with no model: something a person might do, picked at random. It tries the plumbing
// and the clock, and says nothing about the games.
function chooseAtRandom(view, allowed, name) {
  const pick = list => list[Math.floor(Math.random() * list.length)];
  const names = new Set(allowed.map(tool => tool.name));
  const choices = [() => ({ tool: 'wait', seconds: 5 }), () => ({ tool: 'say', words: 'What do we do now?' })];
  if (!view.phoneOpen) choices.push(() => ({ tool: 'scan_code' }), () => ({ tool: 'scan_television', code: pick([1, 2]) }), () => ({ tool: 'join_wifi', name: 'Pass the Knob' }));
  if (view.controls.length > 0) choices.push(() => ({ tool: 'press_phone', item: 1 + Math.floor(Math.random() * view.controls.length) }), () => ({ tool: 'press_phone', item: 1 }));
  const box = view.controls.find(control => control.includes('a box to type in') && control.includes('holding ""'));
  if (box) choices.push(() => ({ tool: 'type_on_phone', item: Number(box.match(/\d+/)[0]), text: name }));
  const filled = view.controls.find(control => control.includes('a box to type in') && !control.includes('holding ""'));
  if (filled) choices.push(() => ({ tool: 'press_phone', item: Number(filled.match(/\d+/)[0]) + 1 }));
  if (view.holding) choices.push(() => ({ tool: 'twist_knob', clicks: pick([-1, 1, 2]) }), () => ({ tool: 'tap_knob', x: 180, y: 180 }), () => ({ tool: 'pass_knob', to: view.next }), () => ({ tool: 'show_knob' }));
  return [{ tool: 'think', thought: '(dry run)' }, pick(choices)()].filter(action => names.has(action.tool));
}
