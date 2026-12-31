#pragma once
// v1 has no app-supplied callbacks. Work per event is bounded by the
// manifest limits. The shell supplies already-qualified simulation samples.
namespace colour {
struct AppSpec {
    const char *id,*name,*version;
    Icon icon;
    unsigned char kind,size;
    struct Row { const char *name,*description; } rows[8];
};
inline constexpr AppSpec library[]={
#ifdef KIT_SELECTION
#include "selection.inc"
#else
#include "registry.inc"
#endif
};
static_assert(count(library)>0 && count(library)<=16);
struct AppHost {
    int active=-1,row=0,x=0,y=0;
    unsigned since=0,ran=0;
    unsigned char storage[count(library)]{};
    bool running=false,dialog=false;
    Reel reel;
    void stop() { active=-1;running=dialog=false;x=y=0;reel.reset(); }
    bool valid() const {
        if(unsigned(active)>=count(library))return false;
        auto &app=library[active];
        return app.kind<4 && app.size<=8 && unsigned(row)<app.size;
    }
    bool start(unsigned i,unsigned now) {
        stop();if(i>=count(library))return false;
        active=i;row=0;since=now;ran=0;
        if(!valid()){stop();return false;}
        if(library[i].kind==1 && !storage[i])storage[i]=30;
        return true;
    }
    unsigned elapsed(unsigned now) const {return ran+(running?now-since:0);}
    void key(Key key,unsigned now,bool still) {
        if(!valid()){stop();return;}
        if(dialog){dialog=false;return;}
        if(key==Key::Back){stop();return;}
        auto &app=library[active];
        auto &v=storage[active];
        if(key==Key::Centre){dialog=true;return;}
        if(app.kind==0) {
            if(key==Key::Ok){dialog=true;return;}
            int step=key==Key::Down||key==Key::Right?1:-1;
            row=(row+step+app.size)%app.size;reel.move(step,app.size,now,still);
        } else if(app.kind==1) {
            if(key==Key::Ok){
                if(elapsed(now)>=v*1000u){running=false;ran=0;}
                ran=elapsed(now);since=now;running=!running;
            } else if(!running) {
                int n=v+(key==Key::Up||key==Key::Right?5:-5);
                if(n>=5 && n<=250)v=n;
                ran=0;
            }
        } else if(app.kind==3) {
            if(key==Key::Left||key==Key::Down){if(v)--v;}
            else if(v<255)++v;
        }
    }
    void draw(Canvas c,Palette p,unsigned now,bool still,bool stick) {
        if(!valid()){stop();return;}
        auto &app=library[active];
        c.box(0,0,width,height,p.paper);
        icon(c,7,1,app.icon,p.ink);
        c.text(29,6,app.name,p.ink);
        c.text(230-measure(app.version),6,app.version,p.muted);
        c.box(8,18,224,1,p.rule);c.box(8,115,224,1,p.rule);
        auto centre=[&](int y,const char *s){c.text((width-measure(s,2))/2,y,s,p.ink,2);};
        const char *hint="OK Details   Back Apps";
        if(dialog){
            centre(40,app.rows[row].name);centre(74,app.rows[row].description);
            hint="OK / Back Close";
        } else if(app.kind==0) {
            reel.tick(now);
            reel.rows(c,row,app.size,p.muted,[&](Canvas clip,int i,int y,bool selected){
                auto s=app.rows[i].name;
                int offset=marquee(measure(s,2)-200,now-since,0,selected,still);
                clip.text(19-offset,y,s,selected?p.ink:p.muted,2,18,225);
            });
        } else if(app.kind==2){
            centre(37,stick?"Simulated stick":"Attach joystick");
            centre(66,stick?app.rows[0].description:"Waiting for ID");
            if(stick)activity(c,p,Activity::Axis,0,still,x,y);
            hint="Centre Help    Back Apps";
        } else {
            unsigned v=storage[active];
            const bool timer=app.kind==1;
            if(timer){
                unsigned total=v*1000u;
                if(elapsed(now)>=total){running=false;ran=total;}
                v=(total-elapsed(now)+999)/1000;
            }
            char digits[]="000";digits[0]+=v/100;digits[1]+=v/10%10;digits[2]+=v%10;
            centre(36,timer&&!v?"Time up":app.rows[0].name);
            centre(69,digits+(v<100)+(v<10));
            if(timer) {
                c.box(20,99,200,4,p.rule);c.box(20,99,200*v/storage[active],4,crimson);
                hint=running?"OK Pause    Back Apps":"Arrows Set    OK Start    Back Apps";
            } else hint="OK Add    Left Undo    Back Apps";
        }
        c.text(8,122,hint,p.ink);
    }
};
}
