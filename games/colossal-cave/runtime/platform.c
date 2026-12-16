// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "platform.h"
#include "hdr.h"
#include "extern.h"

// suspend.mjs resolves these module-local functions after Binaryen instruments the runtime.
#define CAVE_IMPORT(name) __attribute__((import_module("cave"), import_name(#name)))
CAVE_IMPORT(pause) void pause_runtime(void);
CAVE_IMPORT(begin_unwind) void begin_unwind(void *stack);
CAVE_IMPORT(end_unwind) void end_unwind(void);
CAVE_IMPORT(begin_rewind) void begin_rewind(void *stack);
CAVE_IMPORT(end_rewind) void end_rewind(void);

static struct {
  uintptr_t start, end;
  uint64_t data[4096];
} continuation;
static char output[8192];
static size_t output_size;
static char command[128];
static const char *input = command;
static int suspended, rewinding, finished, confirming;
static int departure, transition, pirate;

__attribute__((export_name("cave_yield")))
void cave_yield(void) {
  if (rewinding) {
    rewinding = 0;
    end_rewind();
    return;
  }
  suspended = 1;
  continuation.start = (uintptr_t)continuation.data;
  continuation.end = continuation.start + sizeof continuation.data;
  begin_unwind(&continuation);
}

// The Asyncify pass excludes this outer frame. It enters the game again to restore its stack.
__attribute__((noinline))
void cave_run(void) {
  if (suspended) {
    suspended = 0;
    rewinding = 1;
    begin_rewind(&continuation);
  }
  cave_adventure();
  if (suspended) end_unwind();
}

void cave_begin(uint32_t seed) {
  srand(seed);
  cave_run();
}

void cave_command(const char *words) {
  if (finished) return;
  snprintf(command, sizeof command, "%.125s\n", words);
  input = command;
  departure = loc;
  transition = pirate = 0;
  output[0] = '\0';
  output_size = 0;
  cave_run();
}

int cave_getchar(void) {
  if (!*input) pause_runtime();
  return (unsigned char)*input++;
}

void cave_confirming(int on) { confirming = on; }

int cave_putchar(int ch) {
  if (output_size + 1 < sizeof output) {
    output[output_size++] = (char)ch;
    output[output_size] = '\0';
  }
  return ch;
}

int cave_printf(const char *format, ...) {
  va_list args;
  va_start(args, format);
  int count = vsnprintf(output + output_size, sizeof output - output_size, format, args);
  va_end(args);
  if (count > 0) {
    size_t remaining = sizeof output - output_size - 1;
    output_size += (size_t)count < remaining ? (size_t)count : remaining;
  }
  return count;
}

_Noreturn void cave_exit(int status) {
  if (status) cave_printf("\nThe adventure stopped with an internal error.\n");
  finished = 1;
  for (;;) pause_runtime();
}

_Noreturn void cave_err(int status, const char *format, ...) {
  if (format) {
    va_list args;
    va_start(args, format);
    vsnprintf(output + output_size, sizeof output - output_size, format, args);
    va_end(args);
    output_size = strlen(output);
  }
  cave_exit(status);
}

int ran(int range) { return rand() % range; }

void cave_note_location(int room, int forced_move, int is_dark) {
  if (forced_move && room != 31) transition = room;
  if (!forced_move && !transition && !is_dark) departure = room;
}

void cave_note_message(int message) {
  if (message == 127 || message == 128 || message == 186) pirate = 1;
}

struct CaveState cave_state(void) {
  struct CaveState state = {
    .location = loc ? loc : 1,
    .departure = departure,
    .transition = transition,
    .dark = loc && dark(),
    .opening = !loc && !finished,
    .confirming = confirming,
    .finished = finished,
    .pirate = pirate,
  };
  if (dflag >= 2 && !closed) {
    for (int i = 1; i <= 5; ++i) {
      if (dseen[i] && dloc[i] == loc) ++state.dwarves;
    }
  }
  memcpy(state.place, place, sizeof state.place);
  memcpy(state.fixed, fixed, sizeof state.fixed);
  memcpy(state.property, prop, sizeof state.property);
  return state;
}

int cave_open_exit(const char *direction) {
  if (loc <= 0 || loc >= LOCSIZ || dark()) return 0;
  const int motion = vocab(direction, -1, 0);
  if (motion <= 0) return 0;

  // Offer obvious routes. Conditional passages and magic words stay with the parser.
  for (const struct travlist *entry = travel[loc]; entry; entry = entry->next) {
    if (entry->tverb != motion) continue;
    if (entry->conditions || entry->tloc <= 0 || entry->tloc >= LOCSIZ || forced(entry->tloc)) return 0;
    return entry->tloc;
  }
  return 0;
}

// Whether the player has stood in this room with a light, so its name is no secret.
int cave_seen(int room) { return room > 0 && room < LOCSIZ && abb[room] > 0; }

const char *cave_output(void) { return output; }
