// Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
#include "Scene.h"
#include <algorithm>
#include <cmath>
#include <new>

namespace demo {
namespace {
constexpr float Tau = 6.283185307f;
int clamp(int n) { return std::min(255, std::max(0,n)); }
int mix(int a, int b, int t) { return a + ((b-a)*t >> 5); }
uint16_t flip(uint16_t c) { return uint16_t(c<<8 | c>>8); }

struct Stop { int index, r, g, b; };
const Stop ramps[][11] = {
    {{0,6,5,14}, {13,25,20,34}, {26,61,31,37}, {42,112,41,31},
     {64,177,49,17}, {90,236,63,7}, {120,255,103,7}, {154,255,168,18},
     {190,255,211,61}, {224,255,239,134}, {255,255,253,218}},
    {{0,7,5,18}, {13,27,16,42}, {26,58,24,57}, {42,96,24,77},
     {64,162,28,92}, {90,236,42,99}, {120,255,82,106}, {154,255,126,104},
     {190,255,171,126}, {224,255,212,159}, {255,255,250,232}},
    {{0,4,5,17}, {13,14,20,43}, {26,27,43,78}, {42,34,58,119},
     {64,31,81,192}, {90,18,119,244}, {120,17,168,255}, {154,37,206,255},
     {190,90,244,251}, {224,165,255,248}, {255,236,255,255}}
};
} // namespace

bool Scene::begin(int w, int h) {
    if (w<160 || w>480 || h<90 || h>270) return false;
    frame_.reset(new(std::nothrow) uint8_t[W*H]);
    hearth_.reset(new(std::nothrow) uint8_t[W*H]);
    noise_.reset(new(std::nothrow) uint8_t[Stride*Stride]);
    if (!frame_ || !hearth_ || !noise_) {
        frame_.reset();
        hearth_.reset();
        noise_.reset();
        return false;
    }
    w_ = w;
    h_ = h;
    carry_ = tick_ = theme_ = boost_ = 0;
    gx_ = gy_ = 0;
    paused_ = false;
    buildHearth(hearth_.get());
    makeNoise();
    makePalette();
    draw();
    return true;
}

void Scene::makePalette() {
    const auto& stops = ramps[theme_];
    for (int i=0; i<10; ++i) {
        const Stop& a = stops[i];
        const Stop& b = stops[i+1];
        for (int k=a.index; k<=b.index; ++k) {
            int t = (k-a.index)*32/(b.index-a.index);
            int r = mix(a.r,b.r,t), g = mix(a.g,b.g,t), blue = mix(a.b,b.b,t);
            uint16_t c = uint16_t((r>>3)<<11 | (g>>2)<<5 | (blue>>3));
            palette_[0][k] = c;
            palette_[1][k] = flip(c);
        }
    }
}

void Scene::nextTheme() {
    theme_ = (theme_+1)%3;
    makePalette();
}

void Scene::tilt(float x, float y) {
    if (paused_) return;
    gx_ = std::max(-1.f, std::min(1.f, x*config::TiltGain));
    gy_ = std::max(-1.f, std::min(1.f, y*config::TiltGain));
}

void Scene::action() { if (!paused_) boost_ = Burst; }

void Scene::update(uint32_t dt) {
    if (paused_ || !frame_) return;
    if (dt>=Cycle*StepMs) boost_ = 0;
    carry_ += dt%(Cycle*StepMs);
    int steps = int(carry_/StepMs);
    carry_ %= StepMs;
    tick_ = (tick_ + steps)%Cycle;
    boost_ = std::max(0,boost_-steps);
    draw();
}

void Scene::composeRows(int y, int count, uint16_t* out, bool swap) const {
    if (!out || !frame_ || y<0 || y>=h_ || count<1 || count>h_-y) return;
    const auto* colors = palette_[swap ? 1 : 0];
    for (int j=y; j<y+count; ++j) {
        const auto* row = frame_.get()+(j*H/h_)*W;
        if (w_ == W) {
            for (int i=0; i<W; ++i) *out++ = colors[row[i]];
        } else {
            for (int i=0; i<w_; ++i) *out++ = colors[row[i*W/w_]];
        }
    }
}

// Tile four sizes of smooth value noise. The tile wraps in both directions.
void Scene::makeNoise() {
    auto point = [](int x, int y) {
        uint32_t v = uint32_t(x & (N-1))*17389u + uint32_t(y & (N-1))*37049u;
        v = (v ^ (v>>11)) * 0x9e3779b9u;
        return int(v >> 24);
    };
    auto smooth = [](int f) { return (f*f*(96-2*f)) >> 10; };
    // Repeat the first row and column at the far edges for filtering.
    for (int y=0; y<=N; ++y) {
        for (int x=0; x<=N; ++x) {
            int total = 0;
            for (int s=16; s>=2; s/=2) {
                int a = x & -s, b = y & -s;
                int u = smooth(32*(x-a)/s), v = smooth(32*(y-b)/s);
                int top = mix(point(a,b), point(a+s,b), u);
                int bottom = mix(point(a,b+s), point(a+s,b+s), u);
                total += s*mix(top,bottom,v);
            }
            noise_[y*Stride+x] = uint8_t(total/30);
        }
    }
}

// Fixed point, five fractional bits. Bilinear filtering avoids jumping tips.
inline int Scene::sample(int u, int v) const {
    const auto* p = noise_.get() + ((v>>5)&(N-1))*Stride + ((u>>5)&(N-1));
    return mix(mix(p[0],p[1],u&31), mix(p[Stride],p[Stride+1],u&31), v&31)-127;
}

void Scene::draw() {
    // Scroll each layer by a whole number of tiles per cycle.
    const int time = tick_*N*32;
    const int slow = time/Cycle, medium = time*2/Cycle;
    const int fast = time*3/Cycle, detail = time*5/Cycle;
    const float phase = Tau*tick_/Cycle;
    const int flare = std::min({(Burst-boost_)*4, 40, boost_});
    const int wind = int(gx_*224);
    const int cooling = 116 + int(gy_*17) - flare/2;
    int16_t reflected[W], source[W];
    for (int x=0; x<W; ++x) {
        int d = std::abs(x-120);
        int flicker = sample(9*x,medium) + sample(15*x,fast-480)/2;
        reflected[x] = int16_t(255 + flicker*2/3 + flare);
        source[x] = int16_t(251 - d*d/42 + sample(63*x,slow+670)/2
                    + int(22*std::sin(.217f*x+.72f*std::sin(phase*3+.07f*x))));
    }

    for (int y=0; y<H; ++y) {
        const int z = 99-y;
        const int drift = (z*wind)>>4;
        const int rise = fast - z*16;
        const int curl = medium - z*21;
        for (int x=0; x<W; ++x) {
            int i = y*W+x;
            int base = hearth_[i];
            int l = ((base&127)*reflected[x]) >> 7;
            if (!(base&Solid) && z >= 0) {
                // A slow eddy displaces the hot layer moving through it.
                int u = x*32 - drift;
                int bend = sample(u*3/4,curl);
                int warped = u + (bend*(38+z) >> 5) + (sample(u/2,rise)*z >> 5);
                int fuel = source[std::max(0, std::min(W-1, warped>>5))];
                int heat = sample(warped*2,rise+bend*3);
                int fine = sample(warped*3+1317,detail-z*31);
                int energy = fuel - ((z*cooling)>>5) + heat + fine/2 + flare;
                l += std::max(0,energy-49)*5/4;
            } else if (y>=74 && y<=120 && x>=38 && x<=201 && l>=45) {
                // Independent pockets of embers pulse at the base.
                int pulse = sample(x*55,y*76+medium);
                l += (l*pulse)>>8;
            }
            // A second, smaller flame front curls over the glowing bark.
            if (x>76 && x<164 && y>=68 && y<=100) {
                int h = 100 - (x-86)/11 - y;
                if (h>=0 && h<28) {
                    int w = x*49 + sample(x*26, curl+561)*3;
                    int core = sample(w+370, rise*2+436) + sample(w,1940+slow)/2;
                    int d = std::abs(x-120);
                    int lick = 38 + flare + core*2 - h*7 - d;
                    int edge = std::min({8, 44-d, 28-h});
                    l += std::max(0,lick)*edge/8;
                }
            }
            frame_[i] = uint8_t(clamp(l));
        }
    }
    sparks(phase);
}

void Scene::sparks(float phase) {
    for (int i=0; i<24+(boost_ ? 35 : 0); ++i) {
        bool burst = i>=24;
        int life = burst ? 43 + i%14 : 64 + (i%2)*16;
        int age = burst ? (Burst-boost_)-i%9 : (tick_+i*37)%life;
        if (age<0 || age>=life) continue;
        float t = float(age)/life;
        int x = 56 + (i*73)%128 + int((gx_*30 + (i%11-5)*3)*t
                                     + 5*std::sin(phase*6+i+t*4));
        int y = 98 - int((burst ? 99 : 66+i%24)*t*(1.55f-.55f*t));
        if (x<=24 || x>=215 || y<12 || y>=116) continue;
        int pos = y*W+x;
        if (hearth_[pos]&Solid) continue;
        int power = int(255*(1-t*t));
        for (int v=-2; v<=2; ++v) {
            for (int u=-2; u<=2; ++u) {
                int offset = pos+v*W+u;
                int add = power/(1+5*(u*u+v*v));
                frame_[offset] = uint8_t(clamp(frame_[offset]+add));
            }
        }
        if (i%3) frame_[pos+W] = uint8_t(clamp(frame_[pos+W]+power/2));
    }
}
} // namespace demo
