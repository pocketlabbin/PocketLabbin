#pragma once
#include "icons.hpp"

namespace colour {
constexpr Pixel apricot=rgb(0xffae66), navy=rgb(0x102e30), mint=rgb(0xa3f1d6);
constexpr Pixel lemon=rgb(0xffdb70), lilac=rgb(0xc5bcff), sky=rgb(0x95dcff);
inline void capsule(Canvas c,int x,int y,int w,int h,int r,Pixel ink) {
    c.box(x,y+r,w,h-2*r,ink);
    for(int j=0;j<r;j++) {
        int k=r;
        while(k && (k-1)*(k-1)+(r-j-1)*(r-j-1)>=r*r) --k;
        c.box(x+r-k,y+j,w-2*r+2*k,1,ink);
        c.box(x+r-k,y+h-1-j,w-2*r+2*k,1,ink);
    }
}
inline void chevron(Canvas c,int x,int y,int dx,Pixel ink) {
    for(int i=-4;i<=4;i++)c.box(x-dx*(i<0?-i:i),y+i,2,1,ink);
}
inline Pixel tint(Icon i) {
    switch(i) {
        case Icon::Game:case Icon::Sun:case Icon::Trail:return lemon;
        case Icon::Search:case Icon::Stick:case Icon::Radio:return mint;
        case Icon::Brick:case Icon::Fruit:case Icon::Remote:return apricot;
        case Icon::Sliders:case Icon::Echo:case Icon::Mesh:return lilac;
        default:return sky;
    }
}
// A little enamel badge with a distinct silhouette for each first choice.
inline void badge(Canvas c,int x,int y,Icon i,int hop) {
    y-=hop;
    Pixel base=tint(i);
    capsule(c,x,y,24,24,8,base);
    if(i==Icon::Game) {
        capsule(c,x+2,y+6,20,12,5,navy);
        c.box(x+5,y+11,6,2,lemon); c.box(x+7,y+9,2,6,lemon);
        capsule(c,x+13,y+12,3,3,1,mint);
        capsule(c,x+16,y+9,3,3,1,apricot);
    } else if(i==Icon::Brick) {
        for(int j=0;j<3;j++)c.box(x+5+5*j,y+5,4,4,navy);
        capsule(c,x+4,y+8,16,11,2,navy);
        c.box(x+7,y+11,2,3,apricot);c.box(x+15,y+11,2,3,apricot);
        c.box(x+10,y+15,4,1,apricot);
    } else if(i==Icon::Search) {
        capsule(c,x+4,y+3,14,14,7,navy);
        capsule(c,x+6,y+5,10,10,5,65535);
        for(int j=0;j<6;j++) c.box(x+13+j,y+14+j,3,2,navy);
        c.box(x+8,y+7,3,2,sky);
    } else icon(c,x+4,y+4,i,navy);
}
}
