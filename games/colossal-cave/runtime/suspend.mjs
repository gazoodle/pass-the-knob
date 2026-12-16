// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
import { readFileSync, writeFileSync } from 'node:fs';

const [tool, input, output] = process.argv.slice(2);
const { default: binaryen } = await import(tool);
const module = binaryen.readBinary(readFileSync(input));
module.setFeatures(binaryen.Features.All);

// Keep the outer frame live while the Adventure input path unwinds to or rewinds from it.
binaryen.setPassArgument('asyncify-imports', 'cave.pause');
binaryen.setPassArgument('asyncify-removelist', 'cave_run');
module.runPasses(['asyncify']);

// These imports are placeholders. Connect them inside the module so Knob OS needs no new ABI.
const targets = {
  pause: module.getExport('cave_yield'),
  begin_unwind: module.getExport('asyncify_start_unwind'),
  end_unwind: module.getExport('asyncify_stop_unwind'),
  begin_rewind: module.getExport('asyncify_start_rewind'),
  end_rewind: module.getExport('asyncify_stop_rewind'),
};

const placeholders = Array.from({ length: module.getNumFunctions() }, (_, index) =>
  binaryen.getFunctionInfo(module.getFunctionByIndex(index))).filter(info => info.module === 'cave');
for (const { name, base, params, results } of placeholders) {
  const target = binaryen.getExportInfo(targets[base]).value;
  const args = binaryen.expandType(params).map((type, index) => module.local.get(index, type));
  module.removeFunction(name);
  module.addFunction(name, params, results, [], module.call(target, args, results));
}

// wasi-libc links its optional stream polling path even for vsnprintf. The knob uses
// memory buffers for all Adventure I/O, so report WASI NOSYS for that path locally.
const poll = Array.from({ length: module.getNumFunctions() }, (_, index) =>
  binaryen.getFunctionInfo(module.getFunctionByIndex(index))).find(info =>
  info.module === 'wasi_snapshot_preview1' && info.base === 'poll_oneoff');
if (poll) {
  module.removeFunction(poll.name);
  module.addFunction(poll.name, poll.params, poll.results, [], module.i32.const(52));
}

for (const name of ['cave_yield', 'asyncify_get_state', 'asyncify_start_unwind', 'asyncify_stop_unwind',
  'asyncify_start_rewind', 'asyncify_stop_rewind']) module.removeExport(name);
module.runPasses(['strip-debug']);
if (!module.validate()) throw new Error('Adventure module is invalid after adding input suspension');
writeFileSync(output, module.emitBinary());
