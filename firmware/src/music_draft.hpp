#pragma once
#include "playful.hpp"
#include "games.hpp"
namespace colour {
// Silent UI prototype. Titles and durations are fixtures. No media or bus access.
struct MusicDraft {
    unsigned track=0,position=0,stamp=0;
    bool running=false;
    const char *name() const {
        constexpr const char *songs[]={"Mango Moon","Paper Kites","Rainy Sunday"};
        return songs[track];
    }
    unsigned duration() const { return 120000+track*30000; }
    void tick(unsigned now) {
        if(!running)return;
        unsigned delta=now-stamp;stamp=now;
        if(delta>=duration()-position){position=duration();running=false;}
        else position+=delta;
    }
    void key(Key k,unsigned now){
        tick(now);
        if(k==Key::Ok){
            if(position==duration())position=0;
            running=!running;stamp=now;
        } else if(k==Key::Left || k==Key::Right){
            track=(track+(k==Key::Left?2:1))%3;position=0;
        }
    }
    const char *hint() const {return running?"Left / Right   Song     OK   Pause":"Left / Right   Song     OK   Play";}
    void draw(Canvas c,Palette p,bool still) const {
        c.box(0,0,width,height,p.paper);
        c.text(10,5,"SD music",p.ink);
        c.text(230-measure("Silent draft"),5,"Silent draft",p.muted);
        capsule(c,10,25,55,55,10,track==0?apricot:track==1?mint:lilac);
        capsule(c,18,33,39,39,19,navy);
        for(int i=0;i<5;i++) {
            int h=running&&!still?4+int((position/135+i*7)%15):5+(i%3)*4;
            c.box(28+i*4,53-h/2,3,h,lemon);
        }
        c.text(75,31,name(),p.ink,2);
        c.text(75,58,running?"Playing preview":"OK to play",p.muted);
        unsigned sec=position/1000;
        char t[]="0:00";
        t[0]+=sec/60;t[2]+=sec/10%6;t[3]+=sec%10;
        c.text(10,93,t,p.ink);
        capsule(c,43,95,185,6,3,p.rule);
        c.box(43,95,185*position/duration(),6,p.ink);
        c.text(10,120,"Back",p.muted);
        c.text(230-measure(hint()),120,hint(),p.ink);
    }
};
}
