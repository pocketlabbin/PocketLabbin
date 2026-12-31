#pragma once
#include "pixels.hpp"

namespace colour {
// One pixel at a time with a dwell at both ends and a continuous return.
inline int marquee(int overflow,unsigned elapsed,unsigned speed,bool selected,bool reduce) {
    if(!selected || reduce || overflow<=0) return 0;
    constexpr unsigned dwell=900;
    unsigned step=speed==1?64:speed==2?20:36;
    unsigned leg=dwell+unsigned(overflow)*step;
    unsigned t=elapsed%(2*leg);
    bool reverse=t>=leg;
    if(reverse) t-=leg;
    int offset=t<=dwell?0:int((t-dwell)/step);
    return reverse?overflow-offset:offset;
}

// Static word wrap at the normal 2x body size. Split long IDs at glyph
// boundaries only. Count rows even when measuring without a framebuffer.
// Pass a UTF-8 range directly. No temporary row buffers.
inline int wrapped(Canvas c,int y,const char *s,Pixel ink) {
    int rows=0;
    while(*s) {
        while(*s==' ') ++s;
        if(!*s) break;
        const char *p=s,*space=nullptr;
        int width=0;
        while(*p) {
            const char *start=p;
            int nextWidth=width+next(p,2).advance;
            // A separator just outside the clip still ends a complete word.
            // Keep that word on this row instead of rewinding one word too far.
            if(nextWidth>212) { p=(*start==' ' || !space)?start:space; break; }
            if(*start==' ') space=start;
            width=nextWidth;
        }
        if(c.pixels) c.text(20,y+rows*20,s,ink,2,20,232,p);
        s=p;
        ++rows;
    }
    return rows;
}
}
