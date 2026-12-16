// NEVER TEST THIS
// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The end of a tools/playtest run: each player is asked about their evening, in character, and
// then one stronger model reads the whole run and writes the report. What players did counts
// for more than what they say, because a model asked whether it had fun tends to say yes.
import Anthropic from '@anthropic-ai/sdk';
import { playerModel } from './players.mjs';

const reportModel = 'claude-opus-5-5';
const fallback = { betas: ['server-side-fallback-2026-07-01'], fallbacks: 'default' };

const debriefSchema = {
  type: 'object',
  additionalProperties: false,
  required: ['confusions', 'annoyances', 'fun', 'would_play_again', 'why', 'best_moment', 'worst_moment'],
  properties: {
    confusions: { type: 'array', items: { type: 'string' }, description: 'Each thing that confused you, and roughly when' },
    annoyances: { type: 'array', items: { type: 'string' } },
    fun: { type: 'integer', description: '1 (dull) to 5 (great fun), as this person would honestly put it' },
    would_play_again: { type: 'boolean' },
    why: { type: 'string' },
    best_moment: { type: 'string' },
    worst_moment: { type: 'string' },
  },
};

export async function debrief(player, count) {
  count.calls += 1;
  const client = new Anthropic();
  const response = await client.beta.messages.create({
    model: playerModel,
    max_tokens: 4000,
    output_config: { effort: 'medium', format: { type: 'json_schema', schema: debriefSchema } },
    system: `You are ${player.name}, ${player.age}. ${player.about} You have just played on a games console called Pass the Knob, and someone asks you about it afterwards. Answer as this person honestly would, from what you remember below. Being polite about something dull is no help to whoever made it. Compare it with the other games and pastimes this person knows.`,
    messages: [{ role: 'user', content: `What you remember of the evening:\n${player.memory.join('\n')}\n\n${player.finished ? `You stopped because: ${player.finished}` : 'The playtest ended before you chose to stop.'}\n\nHow was it?` }],
    ...fallback,
  });
  const text = response.content.find(block => block.type === 'text')?.text;
  if (response.stop_reason === 'refusal' || !text) return { declined: response.stop_reason };
  return JSON.parse(text);
}

export async function writeReport({ run, people, rounds, debriefs, logs, faults }, count) {
  count.calls += 1;
  const client = new Anthropic();
  const evidence = `# The run
${run}

# The people (invented for the playtest)
${people.map(person => `- ${person.name}, ${person.age}: ${person.about}${person.phone ? '' : ' No phone.'}`).join('\n')}

# What each did, round by round (the engine's time in seconds)
${rounds.join('\n')}

# What the knob logged
${logs.map(entry => `${(entry.at / 1000).toFixed(0)}s ${entry.said}`).join('\n')}

# Faults the pages showed
${faults.join('\n') || 'None.'}

# What each said afterwards
${Object.entries(debriefs).map(([name, said]) => `## ${name}\n${JSON.stringify(said, null, 1)}`).join('\n\n')}`;

  const stream = client.beta.messages.stream({
    model: reportModel,
    max_tokens: 32000,
    output_config: { effort: 'high' },
    system: `You write up playtests of Pass the Knob, a games console: a round touch screen with a twisting ring that is passed round a table, with phones and sometimes a television. The players were Claude playing invented people, each shown only what that person would see. Write for the console's maker, in plain British English, as a person would say it.

Start with two or three sentences: how the run went and the most important thing found. Then the problems, most serious first. For each: what happened, who hit it and in which rounds, whether it was seen in what people did (stuck, wrong action, asked the table, gave up) or only said afterwards, and a suggested change. Something several people hit independently ranks above something one person said. Then what worked. Then fun, with the caveat that models playing people are poor judges of it. Then anything that looks like a bug rather than a design problem, such as a page fault or a log line that shouldn't be there. Say plainly where the evidence is thin. Don't invent anything that isn't in the record.`,
    messages: [{ role: 'user', content: evidence }],
    ...fallback,
  });
  const message = await stream.finalMessage();
  count.output += message.usage.output_tokens;
  return message.content.filter(block => block.type === 'text').map(block => block.text).join('\n');
}
