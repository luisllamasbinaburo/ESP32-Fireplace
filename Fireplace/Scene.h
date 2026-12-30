// Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdint.h>
#include <memory>
#include "Config.h"
#include "Hearth.h"

namespace demo {
class Scene {
public:
    bool begin(int width, int height);
    void update(uint32_t dt);
    void action();
    void tilt(float x, float y);
    void togglePause() { paused_ = !paused_; }
    void nextTheme();
    int width() const { return w_; }
    int height() const { return h_; }
    size_t memoryBytes() const { return sizeof(*this) + 2*W*H + Stride*Stride; }
    void composeRows(int y, int count, uint16_t* out, bool swap = false) const;

private:
    static constexpr int W = HearthWidth, H = HearthHeight;
    static constexpr int N = 128, Stride = N+1;
    static constexpr int StepMs = 25, Cycle = 320, Burst = 64;
    int w_ = 0, h_ = 0, theme_ = 0, tick_ = 0, boost_ = 0;
    uint32_t carry_ = 0;
    float gx_ = 0, gy_ = 0;
    bool paused_ = false;
    std::unique_ptr<uint8_t[]> frame_, hearth_, noise_;
    uint16_t palette_[2][256];
    void makePalette();
    void makeNoise();
    int sample(int u, int v) const;
    void draw();
    void sparks(float phase);
};
} // namespace demo
