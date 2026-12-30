// Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdint.h>

namespace demo {
constexpr int HearthWidth = 240, HearthHeight = 135;
// High bit marks pixels in front of the fire. Low bits store reflected light.
constexpr int Solid = 128;
void buildHearth(uint8_t* image);
} // namespace demo
