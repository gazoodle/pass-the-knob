// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The memory WAMR is given, from the C library, in place of WAMR's own way of asking it.
//
// WAMR wants each block on an 8-byte boundary and the knob's C library gives a 4-byte one, so
// a block's use starts a little way into what the library gave, behind a note of where that
// was. WAMR 2.4.0's own code for this on ESP-IDF (espidf_malloc.c) is wrong where a block
// grows: when the library moves the block to an address that lies the other way against the
// boundary, the use starts 4 bytes nearer or further in, and what the block held is not moved
// to match. Everything in it is then read 4 bytes out of place.
//
// The module loader grows its stacks of values and of blocks that way. So a sound module was
// now and then refused, as "br_table targets must all use same result type" or "stack size
// does not match block type", and loaded a moment later, when the heap lay differently: seen
// from 2026-12-16, and what a practice round that ended with no game was. On 2026-12-24,
// with the loader's memory in the PSRAM, the same thing crashed the firmware once. It was the
// same at every try within one event, and at the first load after every restart, because
// where the heap puts a block is the same then.
#ifndef ENGINE_RUNTIME_MEMORY_H
#define ENGINE_RUNTIME_MEMORY_H

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace engine::runtime_memory {

// The C library's three, which a test stands in for.
struct Library {
  void *(*take)(size_t) = std::malloc;
  void *(*grow)(void *, size_t) = std::realloc;
  void (*give)(void *) = std::free;
};
inline Library library;

// Just before a block's use: what the library gave, and how much of it is in use.
struct Note {
  char *given;
  uint32_t size;
};
constexpr size_t boundary = 8, spare = sizeof(Note) + boundary;

// Where the use of a block the library gave starts: past the note, on the boundary.
inline char *use_of(char *given) {
  char *const use = given + sizeof(Note);
  return use + (boundary - reinterpret_cast<uintptr_t>(use) % boundary) % boundary;
}

inline Note note_of(const void *use) {
  Note note;
  std::memcpy(&note, static_cast<const char *>(use) - sizeof note, sizeof note);
  return note;
}

inline void *noted(char *use, Note note) {
  std::memcpy(use - sizeof note, &note, sizeof note);
  return use;
}

inline void *take(unsigned size) {
  char *const given = static_cast<char *>(library.take(size + spare));
  return given ? noted(use_of(given), {given, size}) : nullptr;
}

inline void give(void *use) {
  if (use) library.give(note_of(use).given);
}

// The block with room for `size`, holding what it held. Nothing changes if there is no room.
inline void *grow(void *use, unsigned size) {
  if (!use) return take(size);
  const Note old = note_of(use);
  const size_t in = static_cast<char *>(use) - old.given;

  char *const given = static_cast<char *>(library.grow(old.given, size + spare));
  if (!given) return nullptr;

  // What the block held is as far into it as before. Where that is off the boundary now, it is
  // moved onto it: the step WAMR's own leaves out.
  char *const now = use_of(given);
  if (now != given + in) std::memmove(now, given + in, std::min<size_t>(old.size, size));
  return noted(now, {given, size});
}

}  // namespace engine::runtime_memory

#endif
