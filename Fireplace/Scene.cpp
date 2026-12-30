// SPDX-License-Identifier: Apache-2.0
#include "Scene.h"
#include <algorithm>
#include <cmath>
#include <new>

namespace demo {
namespace {
constexpr float tau=6.283185307f;
int sat(int n) { return std::max(0,std::min(255,n)); }
uint16_t rgb(int r,int g,int b) {
    return uint16_t((sat(r)>>3)<<11 | (sat(g)>>2)<<5 | (sat(b)>>3));
}
}
bool Scene::begin(int w,int h) {
    if (w<160 || w>480 || h<90 || h>270) return false;
    pixels_.reset(new(std::nothrow) uint16_t[W*H]);
    if (!pixels_) return false;
    w_=w; h_=h; carry_=tick_=0; gx_=gy_=0; paused_=false; theme_=boost_=0;
    draw();
    return true;
}
void Scene::tilt(float x,float y) {
    if (paused_) return;
    gx_=std::max(-1.f,std::min(1.f,x*config::TiltGain));
    gy_=std::max(-1.f,std::min(1.f,y*config::TiltGain));
}
void Scene::action() { if (!paused_) boost_=64; }
void Scene::update(uint32_t dt) {
    if (!paused_) {
        if (dt>=8000) boost_=0;
        carry_+=dt%8000;
        while (carry_>=25) {
            carry_-=25;
            tick_=(tick_+1)%320;
            if (boost_) --boost_;

        }
    }
    if (pixels_) draw();
}
void Scene::composeRows(int y,int count,uint16_t* out,bool swap) const {
    if (!out || !pixels_ || y<0 || y>=h_ || count<1 || count>h_-y) return;
    for (int j=y;j<y+count;j++) {
        const auto* row=pixels_.get()+(j*H/h_)*W;
        for (int i=0;i<w_;i++) {
            uint16_t c=row[i*W/w_];
            *out++=swap?uint16_t((c<<8)|(c>>8)):c;
        }
    }
}
void Scene::dot(int x,int y,uint16_t c) {
    if (unsigned(x)<W && unsigned(y)<H) pixels_[y*W+x]=c;
}
void Scene::box(int x,int y,int w,int h,uint16_t c) {
    int a=std::max(0,x),b=std::min(W+0,x+w);
    if (a>=b) return;
    for (int j=std::max(0,y);j<std::min(H+0,y+h);j++)
        std::fill(pixels_.get()+j*W+a,pixels_.get()+j*W+b,c);
}
void Scene::line(int x,int y,int u,int v,uint16_t c,int width) {
    int n=std::max(1,std::max(std::abs(x-u),std::abs(y-v)));
    for (int i=0;i<=n;i++) box(x+(u-x)*i/n-width/2,y+(v-y)*i/n-width/2,width,width,c);
}
void Scene::oval(int x,int y,int rx,int ry,uint16_t c) {
    for (int j=-ry;j<=ry;j++) {
        int r=int(rx*std::sqrt(1.f-float(j*j)/(ry*ry))+.4f);
        box(x-r,y+j,2*r+1,1,c);
    }
}

// A spatial hash keeps the grain fixed as the light moves.
static int grain(int x,int y) {
    uint32_t v=uint32_t(x)*347233u+uint32_t(y)*17431u;
    v=(v^(v>>13))*2654435761u;
    return int(v>>24);
}

void Scene::log(int x,int y,int length,int slope) {
    for (int u=0;u<length;++u) {
        int cy=y+u*slope/length;
        for (int v=-9;v<=9;++v) {
            int g=grain(u/9,v);
            int l=(10-v)*3+g/6;
            if (v>3 || g<42) l/=3;
            uint16_t c=rgb(24+l,10+l/3,16+l/8);
            if (v==-9 || (g>234 && v<1)) c=rgb(255,87+g/3,24);
            dot(x+u,cy+v,c);
        }
    }
    // Growth rings on the sawn end.
    int end=x+(slope>0?length:0);
    int cy=y+std::max(0,slope);
    for (int r=10;r>0;--r) {
        int l=r==10?0:(r%3==0?64:132);
        oval(end,cy,(r*3+2)/4,r,rgb(37+l,14+l/2,18+l/5));
    }
    line(end,cy,end+4,cy+7,rgb(48,17,19));
}

void Scene::draw() {
    const float p=tau*tick_/320.f;
    float flare=std::min(1.f,boost_/44.f);
    int light=int(12*std::sin(7*p)+7*std::sin(19*p)+35*flare);
    const uint16_t dark=rgb(18,9,21);
    // Staggered courses of masonry, with a recessed, soot-darkened firebox.
    for (int y=0;y<H;++y) {
        for (int x=0;x<W;++x) {
            int dx=std::abs(x-120);
            int arch=17+dx*dx/292;
            bool inside=dx<89 && y>=arch;
            int row=y/12, u=(x+17*(row%2))/34;
            int a=(x+17*(row%2))%34,b=y%12;
            int k=grain(u,row)%34+grain(x,y)%13;
            if (inside) {
                int glow=std::max(0,142-dx-(106-y)*(106-y)/57+light);
                int l=glow*(k+80)/145;
                if (b<2 || a<2) l=l*2/3;
                dot(x,y,rgb(15+l,7+l/4,18+l/12));
            } else {
                int l=46+k+std::max(0,111-dx)+light/3;
                if (a<2 || b<2) l=10;
                else if (b==2 || a==2) l+=28;
                else if (b>9) l-=22;
                dot(x,y,rgb(26+l,12+l/2,24+l/4));
            }
        }
    }
    // Bevelled voussoirs follow the curve above the opening.
    for (int x=14;x<=226;++x) {
        int d=x-120,arch=17+d*d/292;
        int depth=std::abs(d)<89?19:14;
        for (int i=0;i<=depth;++i) {
            int joint=(3000+d*100/(100+i))%15;
            int l=112+grain(x,i)%17+light/2;
            if (joint<=1 || i==depth) l=14;
            else if (i<2 || joint==2) l+=60;
            else if (i>depth-4) l-=40;
            dot(x,arch-i,rgb(37+l,16+l/2,21+l/4));
        }
    }
    for (int x : {12,206}) {
        for (int y=44;y<116;y+=14) {
            box(x,y,22,14,dark);
            box(x+1,y+1,20,11,rgb(135+light,64,43));
            box(x+1,y+1,20,2,rgb(196+light,103,63));
            box(x+(x<120?18:1),y+2,3,10,rgb(228+light,108+light,45));
        }
        box(x-3,40,28,8,dark);
        box(x-2,41,26,5,rgb(182,93,61));
        box(x-2,41,26,1,rgb(253,166,91));
    }

    const uint16_t palettes[][6]={
        {rgb(185,31,16),rgb(253,58,8),rgb(255,113,9),rgb(255,178,24),rgb(255,222,70),rgb(255,248,175)},
        {rgb(103,21,91),rgb(196,32,89),rgb(255,58,91),rgb(255,120,87),rgb(255,180,112),rgb(255,237,182)},
        {rgb(47,30,127),rgb(67,63,239),rgb(23,138,255),rgb(32,209,255),rgb(97,251,238),rgb(216,255,255)}
    };
    const auto& fire=palettes[theme_];
    // Merge overlapping tongues by maximum heat along each scanline.
    struct Flame { int x,h,r; float phase; };
    Flame flames[13];
    for (int i=0;i<13;++i) {
        int x=54+i*11;
        int h=62-std::abs(x-120)/2+(i%2?-13:0);
        h+=int(10*std::sin((4+i%4)*p+i*4)+7*std::sin(11*p+i)+16*flare-6*gy_);
        flames[i]={x,std::min(78,h),10+grain(i,4)%10,2.4f*i};
    }
    for (int z=0;z<80;++z) {
        uint8_t heat[W]={};
        float drift=gx_*z*.41f;
        for (const auto& f:flames) {
            if (z>=f.h) continue;
            float t=float(z)/f.h;
            float wave=f.phase+6*p-z*.126f;
            int cx=f.x+int(drift+(3+7*t)*std::sin(wave)+3*std::sin(2*wave+p));
            int radius=1+int(f.r*(1-t)*(1+.29f*std::sin(wave*2)));
            for (int j=-radius;j<=radius;++j) {
                int x=cx+j;
                if (x<35 || x>205) continue;
                int value=1+int(145*(1-t))+102*(radius-std::abs(j))/radius;
                heat[x]=std::max(heat[x],uint8_t(value));
            }
        }
        for (int x=35;x<=205;++x)
            if (heat[x]) dot(x,101-z,fire[heat[x]/42]);
    }

    box(0,116,W,19,dark);
    for (int j=0;j<4;++j) {
        box(j*60,116,59,13,rgb(104,48,37));
        box(j*60,116,59,3,rgb(192+light,96+light,47));
        box(j*60,126,59,3,rgb(65,30,32));
    }
    for (int i=0;i<230;++i) {
        int x=38+grain(i,7)%164,y=102+grain(i,8)%16;
        int k=int(2+2*std::sin(p*7+i));
        oval(x,y,1+i%4,1+i%2,i%3?fire[k]:dark);
    }
    log(65,88,111,15);
    log(60,105,98,-16);
    for (int x : {44,188}) {
        box(x,92,8,30,dark);
        box(x+5,95,2,20,rgb(103,55,55));
        oval(x+4,91,6,6,dark);
        oval(x+5,89,3,2,rgb(149,85,61));
        box(x-3,119,14,4,dark);
    }
    box(46,111,147,5,dark);
    box(48,111,144,1,rgb(208,98,38));
    for (int x=67;x<186;x+=21) {
        box(x,104,5,11,dark);
        box(x,104,5,1,rgb(249,155,66));
    }
    for (int i=0;i<28+int(flare*44);++i) {
        float age=((tick_+grain(i,12))%80)/80.f;
        int x=60+grain(i,11)%120+int(6*std::sin(i+8*p)+age*gx_*32);
        int y=99-int(age*(56+grain(i,13)%24));
        if (y<19+(x-120)*(x-120)/292 || x<36 || x>203) continue;
        box(x,y,1+i%2,2+i%3,fire[4-int(4*age)]);
        dot(x,y,fire[5-int(3*age)]);
    }
}
} // namespace demo
