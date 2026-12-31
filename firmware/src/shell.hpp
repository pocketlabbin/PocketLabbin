#pragma once
#include "catalog.hpp"
#include "icons.hpp"
#include "playful.hpp"
#include "reading.hpp"
#include "games.hpp"
#include "tools.hpp"
#include "time_tools.hpp"
#include "music_draft.hpp"
#include "safety.hpp"
#include "../../shared/joystick.hpp"
#include "reel.hpp"
#include "banner.hpp"
#include "activity.hpp"
#include "system_view.hpp"
#include "../../app-kit/runtime.hpp"

namespace colour {
enum class Page { Boot, Home, Settings, Dev, Bricks, Games, Tools, Explore, More, Clock, Zones };
// Centre and OK both activate. Help is available on Home.

enum class Brick { None, Stick, Reader };
struct Status {
    unsigned utcMinutes=263, battery=82;
    bool wifi=false, charging=false;
};
// A page snapshot owns no framebuffer or live inputs.
struct Scene {
    Page page=Page::Boot;
    Game game;
    bool playing=false,help=false,detail=false;
    int row=0,tool=0;
    unsigned changed=0;
    Reel focus;
    int depth() const {
        if(playing) return 2+(game.phase!=Phase::Setup)+(game.phase==Phase::Pause)+game.help;
        return 3*(page==Page::Zones)+(page!=Page::Home)+(page==Page::Tools || page==Page::More)+int(help)+int(detail);
    }
};
struct Shell : Scene {
    TimeTools clocks;
    MusicDraft music;
    Brick brick=Brick::None;
    Status status;
    bool card=false;
    int axisX=0,axisY=0;
    stick::Controller stickInput;
    unsigned stickTicket=0, dockSession=0, serial=0;
    void sample(unsigned ticket,int x,int y,unsigned buttons,unsigned now) {
        if(brick!=Brick::Stick || !stickInput.qualified(ticket,x,y,buttons,now)) return;
        auto command=stickInput.sample(ticket,x,y,buttons);
        if(host.valid() && library[host.active].kind==2 && banner.kind==Notice::None && !system.visible() && !quick.visible && !buttons) {
            host.x=x;host.y=y;return;
        }
        if(page==Page::Bricks && detail && !help && !buttons && banner.kind==Notice::None &&
           !system.visible() && !quick.visible && host.active<0) {
            axisX=x; axisY=y; return;
        }
        constexpr Key keys[]={Key::Centre,Key::Up,Key::Down,Key::Left,Key::Right,Key::Ok,Key::Back};
        if(command!=stick::Command::none) key(keys[unsigned(command)],now);
    }
    bool readerVisible() const {
        return brick==Brick::Reader && page==Page::Bricks && detail && !help &&
               !system.visible() && !quick.visible && host.active<0 && banner.kind==Notice::None;
    }
    void readFixture() {
        if(readerVisible()) card=true;
    }

    bool dev=false;
    int home=0;
    unsigned epoch=0;
    unsigned char choice[count(settings)]{};
    Scene outgoing;
    static constexpr unsigned duration=180;
    int direction=0,edited=-1;
    unsigned started=0,frozen=0;
    void settle() { direction=0; edited=-1; }
    SystemView system;
    bool off() const {return system.view==View::Off || system.view==View::Shutdown || system.view==View::Restart;}
    void showSystem(View v,unsigned now,unsigned value=0) {
        banner.tick(now);
        if(banner.kind==Notice::Removed && v==View::Find) banner.kind=Notice::None;
        if(banner.kind!=Notice::None || v>=View::Count)return;
        if(system.view==View::Locked || off())return;
        settle();quick.visible=false;
        if(playing)game.pause();
        system.attached=brick==Brick::None?nullptr:bricks[brick==Brick::Reader].title;
        system.open(v,now,value);
    }
    AppHost host;
    bool launch(unsigned i,unsigned now) {
        banner.tick(now);
        if(banner.kind!=Notice::None || system.visible() || quick.visible || page==Page::Boot)return false;
        settle();playing=false;prior.valid=false;
        enter(Page::Home,0,now);
        return host.start(i,now);
    }
    Quick quick;
    void shortcuts(unsigned now) {
        if(system.visible() || banner.kind!=Notice::None || page==Page::Boot)return;
        if(quick.visible){quick.visible=false;return;}
        if(playing)game.pause();
        settle();quick.open(now);
    }
    Banner banner;
    struct ReturnPoint {
        Page page=Page::Home;
        int row=0;
        bool help=false,detail=false,playing=false,valid=false;
    } prior;
    void resumePlace(unsigned now) {
        if(!prior.valid) return;
        enter(prior.page,prior.row,now);
        help=prior.help; detail=prior.detail; playing=prior.playing;
        prior.valid=false;
    }
    void notify(Notice value,unsigned now,bool right=false) {
        if(playing) game.pause();
        settle();
        banner.show(value,now,right);
        if(banner.kind==value && value!=Notice::Checking && value!=Notice::None)
            system.remember(banner.title());
    }
    void powerEvent(unsigned level,Notice event,unsigned now) {
        status.battery=level;
        banner.percent=level;
        status.charging=event==Notice::Charging;
        if(level<=5) {
            host.stop();quick.visible=false; playing=detail=help=false;
            prior.valid=false;
            enter(Page::Home,0,now);
            notify(Notice::Critical,now);
        } else if(level<=20 && event!=Notice::Hot && event!=Notice::Cold)
            notify(level<=10?Notice::VeryLow:Notice::Low,now);
        else if(event!=Notice::None) notify(event,now);
        else if(banner.battery() && !banner.blocked()) banner.kind=Notice::None;
    }
    void ready(safety::Controller &source,unsigned now,stick::Fit fit) {
        safety::Identity record;
        sync(source,now,fit);
        if(brick==Brick::None || !source.snapshot(now,record)) return;
        if(banner.kind==Notice::Checking) {
            banner.current(record.maxMa);
            notify(brick==Brick::Stick?Notice::Stick:Notice::Reader,now,fit.side==stick::Side::right);
        }
    }

    void reset(unsigned now,bool backHeld,bool warning=false) {
        settle();
        host.stop();system.open(View::Closed,now);quick.visible=false;
        banner.kind=warning?Notice::Stop:Notice::None; prior.valid=false;
        clocks={};music={};
        home=tool=0;
        playing=card=false; axisX=axisY=0; stickInput.detach(); stickTicket=dockSession=serial=0;
        dev=backHeld;
        brick=Brick::None;
        epoch=now;
        enter(Page::Boot,0,now);
    }
    // This unit's own serial and MAC for the dev menu. Both strings must outlive
    // the shell. Until called, the preview rows stay.
    Item unit{"Serial","Printed on the case",nullptr}, address{"MAC / chip ID",nullptr,nullptr};
    void device(const char *code,const char *mac) {
        unit.second=code && code[0] ? code : "Not set at factory";
        address.first=mac; address.second=mac ? "ESP32-S3" : nullptr;
    }
    // Index of the saved choice behind a settings row. -1 anywhere else.
    int choiceAt(int i) const {
        return page==Page::Settings?easy[i]:page==Page::More?extra[i]:-1;
    }
    int size() const {
        if(page==Page::Tools) return count(tools[tool].rows);
        if(page==Page::Settings) return count(easy);
        if(page==Page::More) return count(extra);
        if(page==Page::Dev) return count(diagnostics);
        if(page==Page::Games) return count(titles);
        if(page==Page::Zones)return count(zones);
        if(page==Page::Clock) return count(timers);
        if(page==Page::Bricks) return brick==Brick::None?2:1;
        return page==Page::Explore?count(tools):count(landing);
    }
    const Item &item(int i) const {
        if(page==Page::Tools) return tools[tool].rows[i];
        if(page==Page::Settings || page==Page::More) return choiceAt(i)<0?moreSettings:settings[choiceAt(i)];
        if(page==Page::Dev) {
            if(i==0 && unit.second) return unit;
            if(i==2 && address.second) return address;
            return diagnostics[i];
        }
        if(page==Page::Games) return titles[i];
        if(page==Page::Zones)return zones[i];
        if(page==Page::Clock) return timers[i];
        if(page==Page::Bricks) return brick==Brick::None?(i?musicItem:emptyDock):bricks[brick==Brick::Reader];
        if(page==Page::Home || page==Page::Boot) return landing[i];
        return apps[i];
    }
    // Stable two-bit choices. The high bits identify the catalog layout.
    static constexpr unsigned version=0x54000000u;
    // Accept the retired startup toggle in old records without using it.
    static_assert(count(settings)==13);
    unsigned preferences() const {
        unsigned packed=version;
        for(unsigned i=0;i<count(settings);i++) packed^=unsigned(choice[i]&3)<<(2*i);
        return packed^((unsigned(choice[9])>>2)<<27);
    }
    bool restore(unsigned packed) {
        packed^=version;
        if(packed>>29) return false;
        for(unsigned i=0;i<count(settings);i++) {
            unsigned v=(packed>>(2*i))&3;
            if(i!=9 && v && !settings[i].values[v]) return false;
        }
        for(unsigned i=0;i<count(settings);i++) choice[i]=(packed>>(2*i))&3;
        choice[9]|=(packed>>27)<<2;
        focus.reset(); settle();
        return true;
    }
    bool reduced() const { return choice[3]!=0 || choice[6]!=0; }
    void enter(Page p,int i,unsigned now) {
        page=p;
        row=i;
        help=detail=false;
        changed=now;
        focus.reset();
    }
    // Supply only already-qualified controller events. Never drive the dock.
    void sync(safety::Controller &source,unsigned now,stick::Fit fit) {
        safety::Identity r;
        Brick b=Brick::None;
        // A radio brick is powered and discoverable but has no screen yet.
        if(source.snapshot(now,r)) b=r.kind==1?Brick::Stick:r.kind==2?Brick::Reader:Brick::None;
        // A requalified module can have the same kind as its predecessor.
        const unsigned session=b==Brick::None?0:source.dockTicket();
        if(b!=Brick::None)music={};
        if(b==brick && serial==r.serial && session==dockSession) return;
        settle();
        if(brick==Brick::Stick && playing) game.pause();
        card=false; axisX=axisY=0; stickInput.detach(); stickTicket=0;
        if(b==Brick::Stick) stickTicket=stickInput.connect(fit);
        serial=r.serial; dockSession=session;
        host.x=host.y=0;brick=b;
        system.attached=b==Brick::None?nullptr:bricks[b==Brick::Reader].title;
        if(system.view==View::Find && system.row>=system.toolCount()) {
            system.row=0;system.scroll.reset();
        }
        if(page==Page::Bricks && prior.valid) resumePlace(now);
        if(page==Page::Bricks || (page==Page::Home && row>=size()))
            enter(Page::Home,2,now);
    }
    bool musicOpen() const {return page==Page::Bricks && brick==Brick::None && row==1 && detail;}
    void tick(unsigned now) {
        clocks.tick(now);
        if(musicOpen())music.tick(now);
        else music.running=false;
        if(!banner.blocked() && now-system.since>=900) {
            if(system.view==View::Restart && banner.kind==Notice::None)reset(now,false);
            else if(system.view==View::Shutdown)system.open(View::Off,now);
        }
        if(page==Page::Boot && now-epoch>=600) enter(dev?Page::Dev:Page::Home,0,now);
        if(direction && now-started>=duration) direction=0;
        if(edited>=0 && now-changed>=150) edited=-1;
        focus.tick(now);
        banner.tick(now);
        if(playing && !system.visible() && !quick.visible && banner.kind==Notice::None) game.tick(now);
    }
    void key(Key k,unsigned now) {
        tick(now);
        if(unsigned(k)>unsigned(Key::Help) || banner.blocked()) return;
        if(k==Key::Centre && system.view!=View::Locked) k=Key::Ok;
        if(k==Key::Help && (system.visible() || quick.visible || host.active>=0 || banner.kind!=Notice::None)) return;
        if(system.visible() && banner.kind==Notice::None){
            int found=system.input(k,now,reduced());
            if(found>=0){
                host.stop();playing=false;prior.valid=false;
                if(found==6 && brick!=Brick::None){
                    home=2;enter(Page::Bricks,0,now);detail=true;
                } else if(found<6){home=1;tool=found;enter(Page::Tools,0,now);}
            }
            return;
        }
        if(quick.visible && banner.kind==Notice::None) {quick.key(k,now,choice,status.wifi);return;}
        if(host.active>=0 && banner.kind==Notice::None){host.key(k,now,reduced());return;}
        const Scene before=*this;
        const bool interrupted=banner.kind!=Notice::None;
        edited=-1;
        dispatch(k,now);
        if(interrupted || reduced() || before.page==Page::Boot) { settle(); return; }
        int delta=depth()-before.depth();
        if(!delta) return;
        int next=delta>0?1:-1;
        // Smoothstep is symmetric. Mirroring elapsed time keeps both pages
        // at exactly the same pixels on a mid-slide reversal.
        // A second open in the first half keeps the outgoing panel moving.
        // The new destination replaces the narrow incoming edge immediately.
        if(next==direction && now-started<duration/2) return;
        unsigned age=0;
        if(direction==-next && outgoing.depth()==depth() && outgoing.page==page) {
            age=duration-(now-started);
            if(!playing && row==outgoing.row) focus=outgoing.focus;
        }
        frozen=now;
        outgoing=before;
        direction=next;
        started=now-age;
    }
    void dispatch(Key k,unsigned now) {
        if(banner.kind!=Notice::None) {
            if(banner.kind==Notice::Checking && k==Key::Ok) return;
            bool open=banner.identified() && k==Key::Ok && brick!=Brick::None;
            banner.kind=Notice::None;
            if(open && system.view!=View::Locked && system.view!=View::Off) {
                host.stop();system.open(View::Closed,now);
                quick.visible=false;
                if(page!=Page::Boot && page!=Page::Bricks)
                    prior={page,row,help,detail,playing,true};
                playing=false;
                enter(Page::Bricks,0,now);
                detail=true;
                return;
            }
            // A notice may sit above a lock, an app or quick controls.
            // Its dismissal must never reach the hidden menu below them.
            if(system.visible() || quick.visible || host.active>=0 || k==Key::Back || k==Key::Ok) return;
        }
        if(page==Page::Bricks && prior.valid && !help && (k==Key::Back || k==Key::Left || k==Key::Ok)) {
            resumePlace(now); return;
        }
        if(page==Page::Boot) { enter(dev || k==Key::Back?Page::Dev:Page::Home,0,now); return; }
        if(playing) {
            if(!game.input(k,now)) { playing=false; enter(Page::Games,row,now); }
            return;
        }
        changed=now;
        if(k==Key::Help) {
            if(page!=Page::Home || row!=count(landing)-1 || !detail) help=!help;
            return;
        }
        if(help) { help=false; return; }
        if(detail && k!=Key::Back){
            if(page==Page::Clock){clocks.key(row,k,now);return;}
            if(musicOpen()){music.key(k,now);return;}
        }
        if(detail) { detail=false; return; }
        if(k==Key::Back || (k==Key::Left && (choiceAt(row)<0 || !item(row).values[1]))) {
            if(page==Page::Zones) enter(Page::More,0,now);
            else if(page==Page::Tools) enter(Page::Explore,tool,now);
            else if(page==Page::More) enter(Page::Settings,count(easy)-1,now);
            else if(page!=Page::Home) enter(Page::Home,page==Page::Dev?0:home,now);
            return;
        }
        if(k==Key::Up || k==Key::Down) {
            int delta=k==Key::Down?1:-1;
            row=(row+size()+delta)%size();
            focus.move(delta,size(),now,reduced());
            return;
        }
        if(page==Page::Home) {
            home=row;
            if(row==count(landing)-1) { detail=true; return; }
            constexpr Page destinations[]={Page::Games,Page::Explore,Page::Bricks,Page::Clock,Page::Settings};
            enter(destinations[row],0,now);
            return;
        }
        if(page==Page::Explore) {
            tool=row;
            enter(Page::Tools,0,now);
            return;
        }
        if(page==Page::Settings && choiceAt(row)<0) { enter(Page::More,0,now); return; }
        if(page==Page::Zones){choice[9]=row;enter(Page::More,0,now);return;}
        if(choiceAt(row)==9 && k==Key::Ok){enter(Page::Zones,choice[9],now);return;}
        if(choiceAt(row)>=0) {
            const int id=choiceAt(row);
            int n=0;
            while(n<4 && item(row).values[n]) ++n;
            if(id==9)n=count(zones);
            if(n>1) {
                choice[id]=(choice[id]+n+(k==Key::Left?-1:1))%n;
                if(!reduced() && id!=3) edited=row;
                focus.reset();
                return;
            }
        }
        if(page==Page::Games) {
            playing=true; game.instant=reduced(); game.start(row,now,false,now); game.phase=Phase::Setup;
            return;
        }
        detail=true;
    }
    // Shared by the pixel renderer and the preview's spoken description.
    const char *pageTitle() const {
        if(page==Page::Tools) return tools[tool].title;
        if(page==Page::Zones)return "Time zone";
        if(page==Page::Clock) return "Clock";
        if(page==Page::Games) return "Games";
        if(page==Page::Explore) return "Explore";
        if(page==Page::Boot) return brand;
        return page==Page::Home?brand:page==Page::Dev?"Dev mode":
            page==Page::Settings?"Settings":page==Page::More?"More":"Bricks";
    }
    const char *action() const {
        if(detail && !help && page==Page::Clock)return clocks.hint(row);
        if(musicOpen() && !help)return music.hint();
        if(help || detail) return "Back to close";
        if(page==Page::Zones)return "OK to set";
        if(choiceAt(row)>=0 && item(row).values[1]) return "OK to change";
        return "OK to open";
    }
    const char *firstLine() const {
        if(help && page==Page::Tools) return "Just a demo";
        if(help && choiceAt(row)==4 && reduced()) return "Scrolling is paused";
        if(help && choiceAt(row)>=0 && item(row).values[1]) return "Use Left or Right";
        return item(row).first;
    }
    const char *secondLine() const {
        if(help && page==Page::Tools) return guidance[tool];
        if(help && choiceAt(row)==4 && reduced())
            return choice[3]?"Check Less motion":"Check Power saving";
        if(page==Page::Bricks && brick==Brick::Reader) return card?"Demo 01-23-45-67":"No card yet";
        if(page==Page::Dev && row==5 && brick!=Brick::None) return bricks[brick==Brick::Reader].title;
        return item(row).second;
    }
    unsigned localMinutes() const {
        return (int(status.utcMinutes%1440)+1440+zoneMinutes[choice[9]])%1440;
    }
    void line(Canvas &c,int x,int y,int limit,const char *s,Pixel ink,unsigned elapsed,bool active=true) const {
        int overflow=measure(s,2)-(limit-x);
        int offset=marquee(overflow,elapsed,choice[4],active,reduced());
        c.text(x-offset,y,s,ink,2,x,limit);
    }
    void bar(Canvas &c,Palette p) const {
        unsigned minutes=localMinutes();
        char time[]="00:00";
        time[0]+=minutes/600; time[1]+=minutes/60%10;
        time[3]+=minutes%60/10; time[4]+=minutes%10;
        // Tool pages hold examples only, so a badge takes the clock's place.
        if(page==Page::Tools) {
            capsule(c,6,2,measure("Demo")+10,14,5,lemon);
            c.text(11,4,"Demo",navy);
        } else c.text(9,4,time,p.muted);
        const char *title=pageTitle();
        c.text(120-measure(title)/2,4,title,p.ink);
        if(clocks.alert() || clocks.busy()) {
            const Pixel ink=clocks.alert() && !choice[0]?lemon:p.ink;
            // The Demo badge and the long Time zone title leave room for a picture only.
            if(page==Page::Tools || page==Page::Zones) icon(c,48,1,Icon::Clock,ink);
            else c.text(45,4,clocks.alert()?"Time up!":"Clock",ink);
        } else if(status.wifi && page!=Page::Tools) icon(c,48,1,Icon::Wifi,p.ink);
        unsigned n=status.battery>100?0:status.battery;
        char percent[]="000%";
        percent[0]+=n/100; percent[1]+=n/10%10; percent[2]+=n%10;
        const char *value=status.battery>100?"--%":percent+(n<100)+(n<10);
        const int left=208-measure(value);
        c.text(left,4,value,p.ink);
        if(brick!=Brick::None) icon(c,left-(status.charging?27:19),1,Icon::Brick,p.ink);
        c.box(213,5,17,9,p.ink); c.box(214,6,15,7,p.paper); c.box(231,8,1,3,p.ink);
        c.box(215,7,13*n/100,5,p.ink);
        if(status.charging) {
            for(int i=0;i<4;i++) {
                c.box(left-5-i,5+i,2,1,p.ink);
                c.box(left-5-i,10+i,2,1,p.ink);
            }
            c.box(left-9,9,6,1,p.ink);
        }

    }
    Icon symbol(int i) const {
        using I=Icon;
        static constexpr I homeIcons[]={I::Radio,I::Remote,I::Wifi,I::Usb,I::Mesh,I::Cloud};
        static constexpr I gameIcons[]={I::Fruit,I::Trail,I::Echo};
        static constexpr I settingIcons[]={I::Theme,I::Sun,I::Clock,I::Pause,I::Speed,I::Tone,I::Moon,
            I::Globe,I::Talk,I::Clock,I::Key,I::Update,I::Reset};
        static constexpr I devIcons[]={I::Log,I::Chip,I::Chip,I::Chip,I::Search,I::Brick,I::Battery,I::Check,I::Log};
        static constexpr I toolIcons[][4]={
            {I::Radio,I::Radio,I::Signal,I::Lock},{I::Remote,I::Sun,I::Info,I::Lock},
            {I::Wifi,I::Radio,I::Signal,I::Lock},{I::Usb,I::Log,I::Check,I::Lock},
            {I::Mesh,I::Mesh,I::Trail,I::Signal},{I::Cloud,I::Key,I::Lock,I::Log}
        };
        static_assert(count(homeIcons)==count(apps) && count(gameIcons)==count(titles));
        static_assert(count(settingIcons)==count(settings) && count(devIcons)==count(diagnostics));
        static_assert(count(toolIcons)==count(tools) && count(toolIcons[0])==count(tools[0].rows));
        if(page==Page::Tools) return toolIcons[tool][i];
        if(page==Page::Dev) return devIcons[i];
        if(page==Page::Games) return gameIcons[i];
        if(page==Page::Settings || page==Page::More) return choiceAt(i)<0?I::Sliders:settingIcons[choiceAt(i)];
        if(page==Page::Zones)return choice[9]==i?I::Check:I::Clock;
        if(page==Page::Clock)return i==0?I::Clock:i==1?I::Speed:I::Game;
        if(page==Page::Bricks) return brick==Brick::None?(i?I::Tone:I::Brick):brick==Brick::Stick?I::Stick:I::Card;
        if(page==Page::Home) {
            constexpr I icons[]={I::Game,I::Search,I::Brick,I::Clock,I::Sliders,I::Info};
            return icons[i];
        }
        return homeIcons[i];
    }
    void render(Pixel *pixels,unsigned now) {
        tick(now);
        Canvas c{pixels};
        auto p=choice[0]?light:dark;
        if(banner.kind!=Notice::None) {
            banner.draw(c,p,now,reduced()); return;
        }
        if(system.visible()){system.draw(c,p,now,reduced(),localMinutes());return;}
        if(quick.visible){quick.draw(c,p,now,choice,status.wifi);return;}
        if(host.valid()){host.draw(c,p,now,reduced(),brick==Brick::Stick);return;}
        if(host.active>=0)host.stop();
        if(page==Page::Boot) {
            c.box(0,0,width,height,dark.paper);
            const unsigned age=now-epoch;
            int rise=reduced() || age>=240?0:int((240-age)*(240-age)/3600);
            int x=(width-60-measure(brand,4))/2;
            for(int j=0;j<48;j++) for(int i=0;i<48;i++)
                if((bear[j]>>i)&1) c.box(x+i,43+j+rise,1,1,apricot);
            c.text(x+60,49,brand,dark.ink,4);
            return;
        }
        c.box(0,0,width,height,p.paper);
        if(direction) {
            unsigned t=now-started;
            constexpr unsigned cube=duration*duration*duration;
            int travel=int((width*t*t*(3*duration-2*t)+cube/2)/cube);
            Scene &active=*this;
            const Scene incoming=active;
            active=outgoing;
            c.shift=-direction*travel;
            panel(c,p,frozen,false);
            active=incoming;
            c.shift+=direction*width;
        }
        panel(c,p,now,true);
    }
    void panel(Canvas c,Palette p,unsigned now,bool live) const {
        if(playing) { game.draw(c,p); return; }
        if(detail && !help && page==Page::Clock){clocks.draw(c,p,row,now,reduced());return;}
        if(musicOpen() && !help){music.draw(c,p,reduced());return;}
        // The edge marker compresses into its final width as the page seats.
        int gap=c.shift<0?-c.shift:c.shift;
        int pulse=gap<24?(gap*(24-gap)+24)/48:0;
        bar(c,p);
        unsigned elapsed=now-changed;
        if(help || detail) {
            auto &a=item(row);
            badge(c,9,23,help?Icon::Info:symbol(row),pulse);
            c.text(40,25,a.title,p.ink,2);
            // Only the selected informational field can move. Tool, lock
            // and warning copy always uses complete static rows.
            int rows=wrapped(c,53,firstLine(),p.ink);
            bool scroll=(page==Page::Dev && row==0) || choiceAt(row)==4;
            if(scroll && !reduced()) line(c,20,53+20*rows,232,secondLine(),p.muted,elapsed);
            else rows+=wrapped(c,53+20*rows,secondLine(),p.muted);
            if(!help && rows<=2) {
                using A=Activity;
                if(page==Page::Tools) {
                    constexpr A map[]={A::Wave,A::Beam,A::Rings,A::Cable,A::Mesh,A::Cloud};
                    auto anim=tool<2 && row==3?A::Locked:tool==2 && row==1?A::Orbit:map[tool];
                    activity(c,p,anim,elapsed,reduced());
                }
                if(page==Page::Bricks && brick==Brick::Stick)
                    activity(c,p,A::Axis,elapsed,reduced(),axisX,axisY);
                if(page==Page::Bricks && brick==Brick::Reader && card)
                    activity(c,p,A::Card,elapsed,reduced());
            }
        } else {
            // The selection stays fixed. The list moves behind its two rounded ends.
            const int progress=focus.offset<0?-focus.offset:focus.offset;
            const int priorIndex=(row+size()-(focus.offset>0?1:-1))%size();
            const Pixel selection=blend(tint(symbol(row)),tint(symbol(priorIndex)),
                progress>=1000?15:unsigned(progress*15/1000));
            capsule(c,6,52,228,31,10,selection);
            focus.rows(c,row,size(),p.rule,[&](Canvas clip,int i,int y,bool active) {
                auto &a=item(i);
                const char *value=page==Page::Zones?a.first:choiceAt(i)==9?zones[choice[9]].first:choiceAt(i)>=0?a.values[choice[choiceAt(i)]]:nullptr;
                int end=value?222-measure(value):210;
                int bounce=0;
                if(!reduced() && i==row && elapsed>=140 && elapsed<300)
                    bounce=int((elapsed-140)*(300-elapsed)/2300);
                badge(clip,12,y-5,symbol(i),bounce);
                // Clip twice at the selection boundary to avoid a flash of low-contrast text.
                auto paintRow=[&](int top,int bottom,Pixel ink) {
                    if(y+17<top || y-4>=bottom) return;
                    Canvas band=clip;band.top=top;band.bottom=bottom;
                    line(band,43,y-2,end,a.title,ink,elapsed,i==row);
                    if(value) {
                        int lift=live && edited==i && elapsed<150?int(elapsed*(150-elapsed)/1875):0;
                        band.text(end+5,y+2-lift,value,ink);
                    }
                };
                paintRow(19,52,p.muted);
                paintRow(52,83,navy);
                paintRow(83,115,p.muted);
            },true);
            if(!item(row).values[0] && page!=Page::Zones) {
                int rem=focus.offset%1000;
                if(rem<0) rem=-rem;
                chevron(c,222+rem*(1000-rem)/90000,67,1,navy);
            }
        }
        c.box(9,115,222,1,p.rule);
        if(!help && !detail) {
            // A row of dots makes position visible even before a child can read.
            int n=size(), span=7*n;
            for(int i=0;i<n;i++) {
                int x=120-span/2+7*i;
                capsule(c,x,123,i==row?6:3,3,1,i==row?p.ink:p.rule);
            }
        }
        if(help || detail) c.text(10,120,action(),p.ink);
        else {
            c.text(10,120,page==Page::Home?"Up / Down":"<  Back",p.muted);
            c.text(230-measure(action()),120,action(),p.ink);
        }
    }
};
}
