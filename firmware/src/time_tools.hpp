#pragma once
#include "games.hpp"

namespace colour {
struct TimeTools {
private:
    enum class Mode { Ready, Running, Paused, Done };
    static constexpr unsigned minutes[]={1,2,3,5,10,15,20,30,45,60};
    static constexpr unsigned limit=359999000; // 99:59:59
    Mode timer=Mode::Ready,watch=Mode::Ready;
    unsigned last=0,preset=0,left=60000,total=0,lapCount=0,split=0,mark=0;
    unsigned seed=0x85ebca6bu,result=0,rolled=0;
    bool rolling=false;

    unsigned duration() const { return minutes[preset]*60000; }
    static void pair(char *at,unsigned n) {
        at[0]=char('0'+n/10%10);
        at[1]=char('0'+n%10);
    }
    static void format(char *out,unsigned ms,bool countdown=false) {
        unsigned sec=(ms+(countdown?999:0))/1000;
        bool hours=!countdown && sec>=3600;
        pair(out,hours?sec/3600:sec/60);
        out[2]=':';
        pair(out+3,hours?sec/60%60:sec%60);
        out[5]=countdown?0:hours?':':'.';
        pair(out+6,hours?sec%60:ms/10%100);
        out[8]=0;
    }
    static void centre(Canvas c,int x,int y,const char *s,Pixel ink,int size) {
        c.text(x-measure(s,size)/2,y,s,ink,size);
    }
    void die(Canvas c,Palette p,unsigned now,bool still) const {
        unsigned age=now-rolled;
        bool moving=rolling && age<480 && !still;
        unsigned n=moving?1+(result+age/60)%6:result;
        int t=int(age%240)-120;
        int y=40-(moving?10-t*t/1440:0);
        capsule(c,39,99,64,6,3,p.rule);
        capsule(c,39,y+4,64,58,13,apricot);
        capsule(c,39,y,64,58,13,lemon);
        auto pip=[&](int x,int row){capsule(c,66+x*17,y+24+row*16,10,10,5,navy);};
        if(n%2) pip(0,0);
        if(n>=2) { pip(-1,-1); pip(1,1); }
        if(n>=4) { pip(1,-1); pip(-1,1); }
        if(n==6) { pip(-1,0); pip(1,0); }
        if(!n) centre(c,71,y+10,"?",navy,4);
        for(int i=0;i<3;i++) {
            int x=i==0?22:i==1?111:119;
            int cy=i==0?69:i==1?42:87;
            int r=moving?3+int((age/60+i)%3):3;
            Pixel ink=i==1?lilac:apricot;
            c.box(x-r,cy-1,2*r+1,3,ink);
            c.box(x-1,cy-r,3,2*r+1,ink);
        }
        char number[]={char('0'+n),0};
        centre(c,175,38,moving?"...":n?number:"Go!",p.ink,4);
        centre(c,175,81,moving?"Rolling":n?"You rolled":"Try it",p.ink,1);
    }
public:
    unsigned remaining() const { return left; }
    unsigned elapsed() const { return total; }
    unsigned laps() const { return lapCount; }
    unsigned lastLap() const { return split; }
    unsigned face() const { return result; }
    bool alert() const { return timer==Mode::Done; }
    bool busy() const { return timer==Mode::Running || watch==Mode::Running || rolling; }

    void tick(unsigned now) {
        unsigned dt=now-last;
        last=now;
        if(timer==Mode::Running) {
            if(dt>=left) { left=0; timer=Mode::Done; }
            else left-=dt;
        }
        if(watch==Mode::Running) {
            if(dt>=limit-total) { total=limit; watch=Mode::Done; }
            else total+=dt;
        }
        if(rolling && now-rolled>=480) rolling=false;
    }
    void key(int id,Key k,unsigned now) {
        tick(now);
        if(id==2) {
            if(k!=Key::Ok) return;
            seed=seed*1664525u+1013904223u+now;
            seed^=seed>>16;
            result=1+(seed>>8)%6;
            rolled=now;
            rolling=true;
            return;
        }
        if(id!=0 && id!=1) return;
        auto &mode=id?watch:timer;
        if(k==Key::Ok) {
            if(mode==Mode::Done) {
                if(id) return;
                left=duration();
            }
            mode=mode==Mode::Running?Mode::Paused:Mode::Running;
        } else if(k==Key::Down && (mode==Mode::Paused || mode==Mode::Done)) {
            mode=Mode::Ready;
            if(id) total=lapCount=mark=split=0;
            else left=duration();
        } else if(!id && (mode==Mode::Ready || mode==Mode::Done) &&
                  (k==Key::Left || k==Key::Right)) {
            constexpr unsigned size=sizeof(minutes)/sizeof(minutes[0]);
            preset=(preset+(k==Key::Left?size-1:1))%size;
            left=duration();
            mode=Mode::Ready;
        } else if(id && k==Key::Up && mode==Mode::Running && lapCount<99) {
            split=total-mark;
            mark=total;
            ++lapCount;
        }
    }
    const char *state(int id) const {
        if(id==2) return result?"Rolled":"Ready";
        Mode mode=id?watch:timer;
        if(mode==Mode::Done) return id?"Full":"Time's up!";
        if(mode==Mode::Running) return "Running";
        return mode==Mode::Paused?"Paused":"Ready";
    }
    const char *hint(int id) const {
        if(id==2) return result?"OK roll again":"OK roll";
        Mode mode=id?watch:timer;
        if(mode==Mode::Done) return id?"Down reset":"OK repeat   Down reset";
        if(mode==Mode::Paused) return "OK resume   Down reset";
        if(mode==Mode::Running) return id && lapCount<99?"OK pause   Up lap":"OK pause";
        return id?"OK start":"Left / Right minutes   OK start";
    }
    void draw(Canvas c,Palette p,int id,unsigned now,bool still) const {
        c.box(0,0,width,height,p.paper);
        c.text(10,5,id==0?"Timer":id==1?"Stopwatch":"Roll a die",p.ink,2);
        Pixel accent=id==2?lemon:id==1?lilac:alert()?apricot:mint;
        capsule(c,151,5,80,19,9,accent);
        centre(c,191,9,id==2 && rolling && !still?"Rolling":state(id),navy,1);
        capsule(c,9,111,222,21,9,accent);
        centre(c,120,116,hint(id),navy,1);
        if(id==2) { die(c,p,now,still); return; }
        char digits[9];
        format(digits,id?total:left,!id);
        centre(c,120,33,digits,p.ink,4);
        if(!id) {
            if(timer==Mode::Ready || timer==Mode::Done) {
                chevron(c,30,52,-1,p.ink);
                chevron(c,208,52,1,p.ink);
            }
            // The little runner travels from the start to the finish.
            int x=23+int((duration()-left)*194/duration());
            capsule(c,18,88,204,7,3,p.rule);
            capsule(c,18,88,x-13,7,3,accent);
            int y=81-(timer==Mode::Running && !still && now%600<300?2:0);
            capsule(c,x-10,y,21,21,10,lemon);
            c.box(x-5,y+6,2,4,navy); c.box(x+4,y+6,2,4,navy);
            c.box(x-3,y+13,7,2,navy);
            c.box(x-4,y+12,2,2,navy); c.box(x+2,y+12,2,2,navy);
        } else if(lapCount) {
            char lap[]="Lap 00";
            pair(lap+4,lapCount);
            format(digits,split);
            capsule(c,23,78,81,25,9,mint);
            centre(c,63,81,lap,navy,2);
            centre(c,162,81,digits,p.ink,2);
        } else centre(c,120,84,watch==Mode::Done?"Finish!":"Up marks a lap while running",p.muted,1);
    }
};
}
