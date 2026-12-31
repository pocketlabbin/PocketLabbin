#pragma once
#include "icons.hpp"
namespace colour {
// Small offline illustrations. Progress is entry time, never a reading.
enum class Activity { Wave, Beam, Rings, Orbit, Cable, Mesh, Cloud, Locked, Card, Axis, Sound, Muted };
inline void activity(Canvas c,Palette p,Activity a,unsigned ms,bool still,int x=0,int y=0,int offset=0) {
    // Vertical translation is applied to the small illustration only.
    int t=still||ms>=180?16:int(ms*16/180);
    auto dot=[&](int u,int v){c.box(u-1,v-1,3,3,crimson);};
    auto ring=[&](int u,int r){
        for(int d=-r;d<=r;d++) for(int e=-r;e<=r;e++) {
            int q=d*d+e*e;
            if(q>=r*r-r && q<=r*r+r) c.box(u+d,102+e,1,1,p.ink);
        }
    };
    switch(a) {
    case Activity::Wave:
        for(int i=0;i<16;i++) {
            constexpr int bars[]={1,2,4,7,5,3,2,1};
            int h=i<t?bars[i%8]:1;
            c.box(88+i*4,102-h,2,2*h,i==t-1?crimson:p.muted);
        } break;
    case Activity::Beam:
        c.box(142,95,4,15,p.ink);
        for(int i=0;i<4;i++)c.box(75+i*12+t,101,7,3,crimson);
        break;
    case Activity::Rings:case Activity::Sound:case Activity::Muted:
        ring(120,3);if(t>4)ring(120,6);if(t>10)ring(120,9);
        if(a==Activity::Muted)for(int i=-9;i<=9;i++)c.box(120+i,102-i,2,2,crimson);
        else dot(120,102);
        break;
    case Activity::Orbit:{
        constexpr int s[]={0,3,6,7,8,7,6,3,0,-3,-6,-7,-8,-7,-6,-3};
        for(int i=0;i<16;i++)c.box(120+s[i]*3,102+s[(i+4)%16],1,1,p.muted);
        dot(120+s[t%16]*3,102+s[(t+4)%16]);break;}
    case Activity::Cable:
        c.box(85,101+offset,12+t,3,p.muted);c.box(96+t,98+offset,10,9,crimson);
        c.box(125,95+offset,5,15,p.ink);c.box(130,101+offset,24,3,p.muted);break;
    case Activity::Mesh:
        for(int i=0;i<3;i++)ring(96+24*i,4);
        c.box(100,102,t,1,crimson);c.box(124,102,t,1,crimson);break;
    case Activity::Cloud:
        ring(110,5);ring(120,8);ring(130,5);dot(120,110-t/2);break;
    case Activity::Locked:
        c.text(120-measure("Off until the board is tested")/2,99,"Off until the board is tested",p.ink);break;
    case Activity::Card:
        ring(132,8);c.box(85+t*2,96,18,13,p.ink);c.box(87+t*2,99,14,2,p.paper);
        if(t==16)icon(c,145,94,Icon::Check,p.ink);
        break;
    case Activity::Axis:
        c.box(94,102,53,1,p.muted);c.box(120,94,1,17,p.muted);
        dot(120+x*24/1024,102+y*7/1024);break;
    }
}
}
