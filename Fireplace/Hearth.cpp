// Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
#include "Hearth.h"
#include <algorithm>
#include <cmath>

namespace demo {
namespace {
constexpr int W = HearthWidth, H = HearthHeight;

int grain(int x, int y) {
    uint32_t v = uint32_t(x) * 0x9e3779b9u + uint32_t(y) * 0x85ebca6bu;
    v ^= v >> 16;
    v *= 0x7feb352du;
    return int((v ^ (v >> 15)) & 255);
}

uint8_t solid(int l) {
    return uint8_t(Solid | (std::min(254, std::max(0, l)) >> 1));
}

// Recessed firebricks, an arch with a bevel facing the fire, and two jambs.
// All expensive stone and wood detail is evaluated only at startup.
uint8_t stone(int x, int y) {
    const int d = std::abs(2*x - 239) / 2;
    const int fleck = grain(x, y) % 8 + grain(x/3, y/2) % 7 - 6;
    if (y >= 119) {
        const int row = y - 119;
        const int joint = (x + 25 + (120-x)*row/72) % 49;
        int shine = std::max(0, 100 - d);
        int l = 16 + fleck + shine / 6;
        if (row < 6) l += shine * (8-row) / 11 + 12;
        if (row == 6) l += 19 + shine/3;
        if (row == 7) l += 8;
        if (row == 8) l -= 10;
        if (joint < 2) l = l * (joint+1) / 4;
        if (d >= 87) l /= 2;
        return solid(l);
    }

    const int arch = 11 + d*d / 262;
    if (d < 96 && y >= arch) {
        const int side = std::max(0, d-76);
        const int row = y - side*(y-62)/72;
        const int a = (x + (row/12%2)*15) % 31, b = row%12;
        int l = std::max(0, 32 - d/4 - (90-y)*(90-y)/112);
        l += side * std::max(0, y-44) / 38;
        if (a == 0 || b <= 1) l = l * 2/3;
        if (b == 11) l += l/6;
        if (y < arch+6) l /= 3;
        if (side > 17) l += 24;
        return uint8_t(std::max(0, l + fleck/2 + int(grain(x/4, y/3)%5)));
    }
    if (y >= 44 && d >= 96) {
        const int u = d - 96;
        const int v = (y-50+16)%16;
        int l = 18 + (24-u)*(24-u)/16 + grain(x/25,y/16)%8 + fleck;
        if (u == 0) l += 105;
        if (u == 1) l += 61;
        if (u > 18) l /= 2;
        if (v == 0 || v == 15) l /= 3;
        if (v == 14) l += 16;
        if (y <= 50 || y >= 112) {
            const int trim[] = {16,44,25,23,19,64,5};
            l = trim[y <= 50 ? y-44 : y-112] + fleck + (23-u)*2;
        }
        return solid(l);
    }

    const int inset = arch-y;
    if (inset > 22 || d >= 96 + inset) {
        int l = 15 + fleck + grain(x/32, y/12)%8;
        if (y%12 <= 1 || (x+y/12*15)%32 <= 1) l = 6;
        return solid(l);
    }
    // Project radial joints onto each course. Offset the centre by half a stone.
    const int wedge = 9 + d*114/(114+inset);
    int l = 27 + grain(wedge/18, x/120)%14 + fleck;
    if (inset < 6) l += 98 - inset*13;
    else if (inset == 6) l += 34;
    else l += 19-inset;
    if (inset == 0) l += 42;
    if (wedge%18 == 16) l += 13;
    if (wedge%18 >= 17 || wedge%18 == 0) l /= 4;
    return solid(l);
}

void emberBed(uint8_t* dst) {
    // Layer differently sized, dark-centred coals over a radiant bed.
    for (int y=103; y<119; ++y) {
        for (int x=26; x<214; ++x) {
            int l = 185 - std::abs(x-120) + grain(x,y)%50;
            dst[y*W+x] = solid(l);
        }
    }
    for (int i=0; i<270; ++i) {
        int x = 30 + grain(i,76)%181, y = 104 + grain(i,42)%15;
        int r = 2 + grain(i,12)%6, h = 1 + grain(i,47)%3;
        int light = (grain(i,60)%3 == 0 ? 85 : 2) + grain(i,53)%26;
        for (int v=-h; v<=h; ++v) {
            for (int u=-r; u<=r; ++u) {
                if (std::abs(u)*h + std::abs(v)*r > r*h + grain(u,i)%3) continue;
                int edge = v == -h || std::abs(u) == r;
                dst[(y+v)*W+x+u] = solid(light + edge*72 + grain(u,v)%19);
            }
        }
    }
}

// u runs down the axis of the log, from the visible end towards the fire.
void timber(uint8_t* dst, int x, int y, int dx, int dy, int radius, int seed) {
    int length = std::abs(dx);
    for (int u=0; u<=length; ++u) {
        int cx = x + (dx<0 ? -u : u), cy = y + u*dy/length;
        int r = radius - u*3/length + grain(u/5,seed)%2;
        for (int v=-r; v<=r; ++v) {
            int vein = v + 18 + int(1.3f*std::sin(u*.16f + v*.23f + seed)
                                      + .8f*std::sin(.39f*u+v*.45f+seed));
            int block = (u + grain(vein/4,seed)%19 + (vein%4))/11;
            int bark = grain(vein,seed+block);
            int l = 3 + bark%17 + grain(u,vein)%8;
            if (v < 0) l += v*v*(28+bark%54)/(r*r);
            if (v == -r) l = 172 + bark%74;
            else if (v == 1-r) l += 60;
            else if (v == r) l += 52;
            // A fissure glows between separate flakes of charcoal.
            else if ((vein%4 == 0 && bark > 146) ||
                     ((u + vein*2 + seed)%27 == 0 && bark>114)) {
                l = 25 + bark/2 + grain(u,v)%40;
            } else if (vein%4 == 1) l /= 2;
            dst[(cy+v)*W+cx] = solid(l);
        }
    }
    // End grain, a charred rim and radial splits.
    int a = radius*4/5;
    for (int v=-radius; v<=radius; ++v) {
        for (int u=-a; u<=a; ++u) {
            float px = float(u)/a, py = float(v)/radius;
            float dist = std::sqrt(px*px + py*py);
            if (dist > 1.02f) continue;
            int rings = int(dist*24 + px*2 + grain(u,v)%2);
            int l = 48 - v*3 + grain(u,v)%10 - (rings%6 < 2 ? 26 : 0);
            if (dist > .77f) l = 8 + grain(u,v)%16;
            if (dist > .89f && v < 1) l += 70 - v*6;
            if ((u == v/2 && v > 0) || (v == -u/3 && u < -1)) l = 5;
            dst[(y+v)*W+x+u] = solid(l);
        }
    }
}

void ironwork(uint8_t* dst) {
    for (int x=32; x<208; ++x) {
        const int d = std::min(x,239-x);
        for (int y=79; y<=123; ++y) {
            int l = -1;
            if (d >= 38 && y>=112 && y<=116) {
                const int rail[] = {110,29,4,6,40};
                l = rail[y-112];
            }
            if (d>=60 && (d-60)%24 < 5 && y>=105 && y<=115)
                l = y==105 ? 154 : ((d-60)%24==4 ? 56 : 6);
            const int u = d-39, v = y-86;
            if (u*u+v*v <= 49) {
                l = 10 + std::max(0, u*8 - v*5);
                if (u*u + v*v >= 33) l += u>=0 ? 91 : 18;
                if ((u-3)*(u-3)+(v+3)*(v+3) <= 4) l = 220;
            } else if (y>=93) {
                int w = y>=120 ? 7 : y>=117 || y==94 || y==96 ? 5 : 3;
                if (std::abs(u)<=w) {
                    l = u==w ? 126 : u==w-1 ? 54 : u==-w ? 29 : 6;
                    if (y==94 || y==117 || y==120) l += 52+u*5;
                    if (y==123) l = 4;
                }
            }
            if (l>=0) dst[y*W+x] = solid(l);
        }
    }
}
} // namespace

void buildHearth(uint8_t* dst) {
    for (int y=0; y<H; ++y)
        for (int x=0; x<W; ++x)
            dst[y*W+x] = stone(x,y);
    emberBed(dst);
    timber(dst, 60, 99, 107, -14, 12, 3);
    timber(dst, 179, 101, -98, -16, 12, 7);
    timber(dst, 86, 107, 66, -6, 7, 11);
    ironwork(dst);
}
} // namespace demo
