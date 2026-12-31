#pragma once
#include "icons.hpp"

namespace colour {
enum class Notice { None, Checking, Stick, Reader, Unknown, Seat, Fault, Removed, Critical, Stop,
    Low, VeryLow, NoCharger, Unplugged, Charging, Full, Hot, Cold, Timeout };


// One visible message, no queue. Hardware faults must be handled by the
// controller before notifying this presentation layer.
struct Banner {
    Notice kind=Notice::None;
    unsigned since=0;
    unsigned percent=0;
    bool battery() const { return kind==Notice::Critical || (kind>=Notice::Low && kind<=Notice::Cold); }
    static int rank(Notice n) {
        if(n==Notice::Stop) return 5;
        if(n==Notice::Critical) return 4;
        if(n==Notice::Timeout || n==Notice::Fault || n==Notice::Seat || n==Notice::Unknown) return 3;
        if(n>=Notice::Checking && n<=Notice::Reader) return 2;
        return n==Notice::None?0:1;
    }
    bool right=false;
    char cost[32]{};
    bool blocked() const { return kind==Notice::Stop || kind==Notice::Critical; }
    bool identified() const { return kind==Notice::Stick || kind==Notice::Reader; }
    void show(Notice value,unsigned now,bool fromRight=false) {
        tick(now);
        if(value!=Notice::Removed && rank(value)<rank(kind)) return;
        if(value==Notice::Removed && blocked()) return;
        kind=value; since=now; right=fromRight;
    }
    void current(unsigned maxMa) {
        int n=0;
        auto number=[&](unsigned v) {
            if(v>=100) cost[n++]=char('0'+v/100);
            if(v>=10) cost[n++]=char('0'+(v/10)%10);
            cost[n++]=char('0'+v%10);
        };
        for(char ch:"up to ") if(ch) cost[n++]=ch;
        number(maxMa);
        for(char ch:" mA") cost[n++]=ch;
        cost[n]=0;
    }
    void tick(unsigned now) {
        if(kind!=Notice::None && !blocked() && now-since>=3000) kind=Notice::None;
    }
    const char *title() const {
        switch(kind) {
            case Notice::Checking:return "Checking...";
            case Notice::Stick:return "Joystick";
            case Notice::Reader:return "Card reader";
            case Notice::Unknown:return "Unknown brick";
            case Notice::Seat:return "Check fit";
            case Notice::Timeout:return "No reply";
            case Notice::Fault:return "Power limit";
            case Notice::Removed:return "Brick removed";
            case Notice::Critical:return "Battery critical";
            case Notice::Low:return "Battery low";
            case Notice::VeryLow:return "Very low battery";
            case Notice::NoCharger:return "Charging not fitted";
            case Notice::Unplugged:return "Cable removed";
            case Notice::Charging:return "Charging";
            case Notice::Full:return "Charged";
            case Notice::Hot:case Notice::Cold:return "Charging paused";
            case Notice::Stop:return "Safety stop";
            default:return "";
        }
    }
    const char *body() const {
        if(identified()) return "Ready to use";
        switch(kind) {
            case Notice::Checking:return "Finding your brick";
            case Notice::Seat:return right?"Press left to seat":"Press right to seat";
            case Notice::Unknown:return "Try another brick";
            case Notice::Timeout:case Notice::Fault:return "Dock switched off";
            case Notice::Removed:return "Brick input stopped";
            case Notice::Critical:return "Tools stopped";
            case Notice::Stop:return "Dock disabled";
            case Notice::Low:return "Plan a break";
            case Notice::VeryLow:return "Save your work";
            case Notice::NoCharger:return "USB data only";
            case Notice::Unplugged:return "On battery";
            case Notice::Charging:return "Cable connected";
            case Notice::Full:return "Battery full";
            case Notice::Hot:return "Battery too hot";
            case Notice::Cold:return "Battery too cold";
            default:return "";
        }
    }
    const char *hint() const {
        if(blocked()) return "Simulation paused";
        if(identified()) return "OK Open    Back Later";
        return kind==Notice::Checking?"Back Later":"OK / Back Close";
    }
    void draw(Canvas c,Palette p,unsigned now,bool still) const {
        int shift=0;
        unsigned age=now-since;
        if(kind==Notice::Checking && !still && age<200) {
            unsigned a=200-age;
            shift=(a*a*58)/40000;
        }
        c.box(0,0,width,height,p.paper);
        auto centre=[&](int y,const char *s,int scale,Pixel colour){
            c.text((width-measure(s,scale))/2,y,s,colour,scale);
        };
        if(kind==Notice::Critical && age>=1800) {
            centre(50,"Power off",2,p.ink);
            centre(82,"Restart to continue",1,p.muted);
            return;
        }
        if(battery()) {
            centre(5,kind>=Notice::Charging?"SIMULATED CHARGER":"SIMULATED POWER",1,p.muted);
            c.box(8,17,224,1,p.rule);
            const unsigned n=percent>100?0:percent;
            int y=27+(still||age>=180?0:int((180-age)*(180-age)/4050));
            c.box(72,y,56,25,p.ink); c.box(74,y+2,52,21,p.paper);
            c.box(129,y+7,4,11,p.ink);
            c.box(76,y+4,48*n/100,17,n<=20?crimson:p.ink);
            char digits[]="000%";
            digits[0]+=n/100; digits[1]+=n/10%10; digits[2]+=n%10;
            c.text(140,y+6,percent>100?"--%":digits+(n<100)+(n<10),p.ink,2);
            centre(64,title(),measure(title(),2)>224?1:2,p.ink);
            centre(88,body(),measure(body(),2)>224?1:2,p.muted);
            c.box(8,115,224,1,p.rule);
            centre(122,hint(),1,p.ink);
            return;
        }
        centre(5,"SIMULATED DOCK",1,p.muted);
        c.box(8,17,224,1,p.rule);
        // Host and module share one edge at the end of travel.
        c.box(95,25,50,29,p.ink);
        c.box(97,27,46,25,p.paper);
        c.box(100,30,26,15,p.muted);
        c.box(131,35,7,3,p.ink); c.box(133,33,3,7,p.ink);
        c.box(130,45,3,3,p.ink); c.box(136,45,3,3,p.ink);
        int x=right?145+shift:71-shift;
        Icon image=kind==Notice::Stick?Icon::Stick:kind==Notice::Reader?Icon::Card:
                   blocked()||kind==Notice::Fault?Icon::Lock:kind==Notice::Unknown?Icon::Info:Icon::Brick;
        if(kind==Notice::Removed || kind==Notice::Seat || kind==Notice::Fault || blocked()) x+=right?12:-12;
        if(kind!=Notice::Removed) {
            c.box(x,27,24,25,crimson);
            icon(c,x+4,31,image,65535);
        }
        centre(64,title(),2,p.ink);
        centre(88,body(),measure(body(),2)>224?1:2,p.muted);
        c.box(8,115,224,1,p.rule);
        centre(122,hint(),1,p.ink);
    }
};
}
