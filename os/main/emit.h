// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#pragma once
#include "../../engine/board.h"

namespace emit {
bool start(const engine::Frame &page);
bool active();
void stop();
int animate();
}
