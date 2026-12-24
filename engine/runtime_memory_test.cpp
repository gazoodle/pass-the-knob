// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// The memory WAMR is given (runtime_memory.h). The C library here is a stand-in that puts
// each block where the test says, a multiple of 8 or 4 past one, as the knob's library may.
// Prints nothing and exits 0 when it passes. Run it with tools/test.
#undef NDEBUG
#include <cassert>
#include <cstdint>
#include <cstring>
#include <map>
#include "runtime_memory.h"

using namespace engine;

namespace {

alignas(8) char ground[64 * 1024];
size_t used = 0;
size_t past = 0;                 // How far past a multiple of 8 the next block is put: 0 or 4.
bool moves = true;               // Whether a block that grows is put somewhere new.
std::map<void *, size_t> given;  // Every block out, and its size.

void *take(size_t size) {
  used = (used + 7) / 8 * 8 + past;
  void *const block = ground + used;
  used += size;
  assert(used <= sizeof ground);
  given[block] = size;
  return block;
}

void give(void *block) { assert(given.erase(block) == 1); }

void *grow(void *block, size_t size) {
  const size_t old = given.at(block);
  if (!moves) {
    assert(size <= old);  // The stand-in has no room after a block.
    given[block] = size;
    return block;
  }
  void *const moved = take(size);
  std::memcpy(moved, block, std::min(old, size));
  give(block);
  return moved;
}

bool on_boundary(const void *use) { return reinterpret_cast<uintptr_t>(use) % 8 == 0; }

// A block of bytes that count up from `first`.
void fill(void *use, unsigned size, uint8_t first) {
  for (unsigned at = 0; at < size; ++at) static_cast<uint8_t *>(use)[at] = static_cast<uint8_t>(first + at);
}
bool holds(const void *use, unsigned size, uint8_t first) {
  for (unsigned at = 0; at < size; ++at)
    if (static_cast<const uint8_t *>(use)[at] != static_cast<uint8_t>(first + at)) return false;
  return true;
}

// The fault this is for: a block that grows is moved to where the boundary lies the other way,
// and what it held must still be read where it was.
void a_block_that_moves_keeps_what_it_held() {
  for (const size_t from : {0, 4})
    for (const size_t to : {0, 4}) {
      past = from;
      void *use = runtime_memory::take(100);
      assert(use && on_boundary(use));
      fill(use, 100, 7);

      past = to;
      use = runtime_memory::grow(use, 300);
      assert(use && on_boundary(use) && holds(use, 100, 7));

      // Smaller, it keeps as much as there is room for.
      past = from;
      use = runtime_memory::grow(use, 40);
      assert(use && on_boundary(use) && holds(use, 40, 7));

      runtime_memory::give(use);
      assert(given.empty());
    }
}

void a_block_that_stays_is_left_alone() {
  past = 4, moves = false;
  void *const use = runtime_memory::take(64);
  fill(use, 64, 1);
  assert(runtime_memory::grow(use, 32) == use && holds(use, 32, 1));
  runtime_memory::give(use);
  moves = true;
}

void nothing_grows_into_a_block_and_nothing_is_given_back() {
  past = 0;
  void *const use = runtime_memory::grow(nullptr, 16);
  assert(use && on_boundary(use));
  runtime_memory::give(use);
  runtime_memory::give(nullptr);
  assert(given.empty());
}

}  // namespace

int main() {
  runtime_memory::library = {take, grow, give};
  a_block_that_moves_keeps_what_it_held();
  a_block_that_stays_is_left_alone();
  nothing_grows_into_a_block_and_nothing_is_given_back();
}
