// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#pragma once
#include "../../engine/board.h"

namespace steam {
void start(const engine::Frame &page);
bool active();
void turn(int detents);
// Milliseconds until the next frame, or -1 when the navigator should be restored.
int animate();
void stop();
}  // namespace steam
