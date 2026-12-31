#pragma once
#include "bear.hpp"
#include "ui_font.hpp"

namespace colour {
using Pixel=unsigned short;
constexpr int width=240, height=135;
constexpr Pixel rgb(unsigned hex) {
    return Pixel(((hex>>8)&0xf800)|((hex>>5)&0x7e0)|((hex>>3)&31));
}
constexpr Pixel crimson=rgb(0xc81d4e);
struct Palette { Pixel paper, ink, muted, rule; };
constexpr Palette dark{rgb(0x10282b),rgb(0xfffbec),rgb(0xb1cbc4),rgb(0x355152)};
constexpr Palette light{rgb(0xfff8eb),rgb(0x10282b),rgb(0x405d59),rgb(0xcedbd1)};

// Consume one UTF-8 sequence, using a single question mark for missing glyphs.
inline const Glyph &next(const char *&s,int scale=1) {
    unsigned cp=(unsigned char)*s++;
    if(cp>=128) {
        int n=cp<194 || cp>244?0:cp<224?1:cp<240?2:3;
        unsigned minimum=n==1?128:n==2?2048:65536;
        cp&=63>>n;
        while(n--) {
            if((*s&192)!=128) { cp=0; break; }
            cp=(cp<<6)|(*s++&63);
        }
        if(cp<minimum) cp='?';
    }
    unsigned index='?'-32;
    if(cp>=32 && cp<127) index=cp-32;
    else if(cp>=160 && cp<256) index=95+cp-160;
    else if(cp>=256) {
        unsigned i=95+96;
        for(auto code:bitmap::extra) {
            if(code==cp) { index=i; break; }
            ++i;
        }
    }
    return (scale==4?bitmap::face4:scale==2?bitmap::face2:bitmap::face1)[index];
}
inline int textWidth(const char *s,int scale=1) {
    int w=0;
    while(*s) w+=next(s,scale).advance;
    return w;
}
inline int measure(const char *s,int scale=1) { return textWidth(s,scale); }

inline Pixel blend(Pixel bg,Pixel fg,unsigned alpha) {
    if(alpha==15) return fg;
    auto mix=[&](unsigned shift,unsigned mask) {
        return (((bg>>shift&mask)*(15-alpha)+(fg>>shift&mask)*alpha+7)/15)<<shift;
    };
    return Pixel(mix(11,31)|mix(5,63)|mix(0,31));
}
struct Canvas {
    Pixel *pixels;
    int top=0,bottom=height,shift=0;
    void box(int x,int y,int w,int h,Pixel ink) {
        for(int j=y;j<y+h;++j) if(unsigned(j)<height && j>=top && j<bottom)
            for(int i=x;i<x+w;++i) if(unsigned(i)<width && unsigned(i+shift)<width)
                    pixels[j*width+i+shift]=ink;
    }
    // y is the top of the 10, 19 or 38 pixel line box (scale 1, 2 or 4).
    void text(int x,int y,const char *s,Pixel ink,int scale=1,int left=0,int right=width,
              const char *end=nullptr) {
        const auto *alpha=scale==4?bitmap::alpha4:scale==2?bitmap::alpha2:bitmap::alpha1;
        while(s!=end && *s && x<right) {
            const auto &g=next(s,scale);
            if(x+g.advance>left) for(int row=0;row<g.rows;++row) {
                int j=y+g.top+row;
                if(unsigned(j)>=height || j<top || j>=bottom) continue;
                for(int col=0;col<g.advance;++col) {
                    int i=x+col;
                    if(i<left || i>=right || unsigned(i)>=width || unsigned(i+shift)>=width) continue;
                    int k=row*g.advance+col;
                    unsigned a=(alpha[g.offset+k/2]>>(4*(k&1)))&15;
                    if(a) {
                        auto &dst=pixels[j*width+i+shift];
                        dst=blend(dst,ink,a);
                    }
                }
            }
            x+=g.advance;
        }
    }
};
}
