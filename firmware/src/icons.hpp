#pragma once
#include "icon_masks.hpp"
#include "pixels.hpp"

namespace colour {
inline void icon(Canvas c,int x,int y,Icon symbol,Pixel ink) {
    if(unsigned(symbol)>=unsigned(Icon::Count)) return;
    auto &mask=masks[unsigned(symbol)];
    for(int j=0;j<16;j++) for(int i=0;i<16;i++)
        if(mask[j]&(1u<<i)) c.box(x+i,y+j,1,1,ink);
}
}
