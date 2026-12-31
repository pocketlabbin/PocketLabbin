#pragma once
#include "playful.hpp"

namespace colour {
// Signed distance from the target, in thousandths of a row. Moving the
// logical target first lets the current picture survive a wrap or reversal.
struct Reel {
    int offset=0,origin=0;
    unsigned began=0;
    bool running=false;
    void reset() { offset=origin=0; }
    void tick(unsigned now) {
        if(!origin) return;
        unsigned age=now-began;
        if(age>=200) { reset(); return; }
        int t=int(age)*5;
        // Repeated input keeps its momentum instead of easing from rest
        // on every keyboard repeat.
        int weight=running?1000-(1000-t)*(1000-t)/1000:t*t*(3000-2*t)/1000000;
        offset=origin*(1000-weight)/1000;
    }
    void move(int delta,int count,unsigned now,bool instant) {
        if(instant || count<2) { reset(); return; }
        tick(now);
        running=(offset>0 && delta>0)||(offset<0 && delta<0);
        offset=(offset+delta*1000)%(count*1000);
        origin=offset;
        began=now;
    }
    template<class Draw>
    void rows(Canvas c,int row,int count,Pixel rule,Draw draw,bool card=false) const {
        c.top=19; c.bottom=115;
        // Secondary lists use a fixed outline so focus never relies on colour.
        if(!card) {
            capsule(c,5,52,230,2,1,rule);
            capsule(c,5,81,230,2,1,rule);
            chevron(c,12,67,1,rule);
        }
        int skip=offset/1000, rem=offset%1000;
        for(int i=-2;i<=2;i++) {
            if(count==1 && i) continue;
            int mid=67+32*i+(rem*32+(rem<0?-500:500))/1000;
            int index=(row+i-skip+count*2)%count;
            if(count>1 && index==0){
                const int y=mid-16;
                Pixel ink=rule==dark.rule?mint:rule==light.rule?navy:rule;
                c.box(42,y,70,1,ink);c.box(129,y,69,1,ink);
                for(int j=-2;j<=2;j++){
                    int d=2-(j<0?-j:j);
                    c.box(120-d,y+j,1,1,ink);c.box(120+d,y+j,1,1,ink);
                }
            }
            if(mid+8<19 || mid-8>=115) continue;
            draw(c,index,mid-7,mid>=51 && mid<83);
        }

    }
};
}
