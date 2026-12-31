#include "../src/shell.cpp"
using namespace colour;
namespace {
Shell ui;
// A deterministic host trace. No peripheral or real sample source exists.
struct DemoDock {
    safety::Controller source;
    unsigned kind=0,began=0,polled=0;
    bool waiting=false;
    stick::Fit fit{};
    void start(unsigned b,unsigned now) {
        if((ui.off() || ui.banner.blocked()) && b!=7) return;
        if(kind==12 && b!=0 && b!=7 && b!=8) {
            // No release edge, even if the user presses Attach repeatedly.
            source.seat(now,false);
            if(!source.powerRequested())source.retry(now);
            return;
        }
        kind=0;
        source.removed();
        source.stopped(now,safety::Load::Dock,source.dockTicket());
        ui.sync(source,now,fit);
        waiting=false;
        if(b==0 || b==7 || b==8) {
            ui.notify(b==0?Notice::Removed:b==7?Notice::Stop:Notice::Critical,now);
            return;
        }
        // The former fault belongs to a dock session that has ended.
        if(Banner::rank(ui.banner.kind)==3) ui.banner.kind=Notice::None;
        source.retry(now);
        kind=b; began=now; waiting=true;
        fit={b==1?stick::Side::right:stick::Side::left,b==3?stick::Turn::half:stick::Turn::upright};
        ui.notify(Notice::Checking,now,b==1);
    }
    void advance(unsigned now) {
        if(waiting && now-began>=210) {
            waiting=false;
            polled=began+210;
            for(unsigned i=0;i<=210;i+=10) source.seat(began+i,kind==5);
            if(source.state()==safety::Stage::Identify) {
                unsigned peak=kind==6?safety::peakMa+1:50;
                if(kind!=9 && kind!=10 && kind!=12)
                    source.hello(polled,{kind==4?9u:kind==2?2u:1u,513u,peak});
            }
            if(kind!=9 && kind!=10 && kind!=12) ui.ready(source,polled,fit);
            if(kind!=9 && kind!=10 && kind!=12 && ui.brick==Brick::None && ui.banner.kind==Notice::Checking)
                ui.notify(kind==5?Notice::Seat:kind==4?Notice::Unknown:Notice::Fault,polled);
        }
        // Hall samples keep arriving while a silent brick is waited for.
        auto hall=[&](){
            const auto before=source.state();
            if(now-polled<=60000) while(source.state()==before && now-polled>=safety::pollMs) {
                polled+=safety::pollMs;
                source.seat(polled,false);
            }
            source.seat(now,false);
        };
        if(source.state()==safety::Stage::Identify && (kind==9 || kind==10 || kind==12)){
            hall();
            if(!source.powerRequested())ui.notify(Notice::Timeout,now);
            return;
        }
        if(source.state()!=safety::Stage::Ready) return;
        if(kind==11){
            hall();
            if(!source.powerRequested()){
                ui.sync(source,now,fit);ui.notify(Notice::Timeout,now);
            }
            return;
        }
        // Replay identical periodic samples, bounded after a long tab suspension.
        if(now-polled<=60000) while(now-polled>=safety::pollMs) {
            polled+=safety::pollMs;
            source.seat(polled,false);
            if(source.state()!=safety::Stage::Ready)break;
            source.alive(polled);
        }
        if(now-polled>60000 || source.state()!=safety::Stage::Ready) {
            source.fault();
            ui.sync(source,now,fit);
            ui.notify(Notice::Timeout,now);
        }
    }
} demo;
struct Buffer { unsigned before; Pixel pixels[width*height]; unsigned after; };
Buffer frame{0x1234,{},0x5678};
}
extern "C" {
void boot(unsigned now,int back) { demo={}; ui.reset(now,back); }
void input(unsigned key,unsigned now) { demo.advance(now); if(key<=7) ui.key(Key(key),now); }
// Each selection replays a complete 210 ms synthetic qualification trace.
void dock(unsigned b,unsigned now) {
    safety::Controller source;
    stick::Fit fit{b==1?stick::Side::right:stick::Side::left,b==3?stick::Turn::half:stick::Turn::upright};
    if(b==0 || b>3) { ui.sync(source,now,fit); return; }
    if(ui.brick==Brick::Stick && b!=2) ui.sync(source,now,fit);
    for(unsigned i=0;i<=210;i+=10) source.seat(now-210+i,false);
    source.hello(now,{b==2?2u:1u,513u,50u});
    ui.sync(source,now,fit);
}
void fixture(unsigned b,unsigned now) { demo.start(b,now); }
void powerEvent(unsigned n,unsigned mode,unsigned now) {
    if(n>100 || mode>6 || ui.off() || ui.banner.blocked()) return;
    if(n<=5) { demo.start(8,now); demo.waiting=false; }
    ui.powerEvent(n,mode?Notice(unsigned(Notice::NoCharger)+mode-1):Notice::None,now);
}
int off(unsigned now) { return ui.banner.kind==Notice::Critical && now-ui.banner.since>=1800; }
void systemView(unsigned n,unsigned now,unsigned value){
    if(n>=unsigned(View::Count))return;
    ui.showSystem(View(n),now,value);
    if(ui.off() && ui.system.view==View(n)){
        demo={};ui.sync(demo.source,now,demo.fit);
        ui.playing=false;
    }
}
int view(){return int(ui.system.view);}
const char *viewText(int i){
    return !i?SystemView::title(ui.system.view):i==1?ui.system.line():ui.system.hint();
}
void quick(unsigned now) { ui.shortcuts(now); }
int wifiOn(){return ui.status.wifi;}
int quickRow(){return ui.quick.visible?ui.quick.row:-1;}
const char *quickText(int i){return i?ui.quick.value(ui.quick.row,ui.choice,ui.status.wifi):ui.quick.name(ui.quick.row);}
int sleeping() {return ui.system.view==View::Sleep && ui.banner.kind==Notice::None;}
int launch(unsigned i,unsigned now){return ui.launch(i,now);}
int activeApp(){return ui.host.active;}
int appCount(){return count(library);}
const char *appName(unsigned i,int id){return i<count(library)?(id?library[i].id:library[i].name):"";}
unsigned appValue(unsigned i){return i<count(library)?ui.host.storage[i]:0;}
void loadApp(unsigned i,unsigned n){
    if(ui.host.active==int(i))return;
    if(i<count(library) && n<=255 && (library[i].kind!=1 || (n<=250 && n%5==0)))ui.host.storage[i]=n;
}
int appX(){return ui.host.x;}
void corruptApp(){ui.host.row=99;}
int shellBytes(){return sizeof(Shell);}
int notice() { return int(ui.banner.kind); }
int attached() { return int(ui.brick); }
int isolatedLink(){return demo.source.isoRequested();}
int powered() { return demo.source.powerRequested(); }
const char *noticeText(int i) {
    return i==0?ui.banner.title():i==1?ui.banner.body():ui.banner.hint();
}
void card(unsigned now) { ui.readFixture(); if(ui.card)ui.changed=now; }
void gesture(int x,int y,unsigned buttons,unsigned now) {
    demo.advance(now);
    for(unsigned i=0;i<6;i++)
        ui.sample(ui.stickTicket,i<3?0:x,i<3?0:y,i<3?0:buttons,now-100+i*20);
}
int phase() { return ui.playing?int(ui.game.phase):-1; }
int readerOpen() { return ui.readerVisible(); }
int basket() { return ui.game.x; }
int gameScore() { return ui.game.score; }
int progress() { return ui.game.drops; }
int direction(unsigned i) { return int(arrows[ui.game.arrow(i)]); }
int moves() { return ui.game.moves; }
int lights() { return ui.game.lit; }
int win() { return ui.game.won; }
int fruit() { return ui.game.stone()?-1-ui.game.lane():ui.game.lane(); }
void status(unsigned time,unsigned battery,int wifi,int charge) {
    ui.status={time,battery,bool(wifi),bool(charge)};
}
Pixel *paint(unsigned now) { demo.advance(now); draw(ui,frame.pixels,now); return frame.pixels; }
int valid() { return frame.before==0x1234 && frame.after==0x5678 && ui.row>=0 && ui.row<ui.size() && ui.focus.offset>-14000 && ui.focus.offset<14000; }
void warningBoot(unsigned now) { demo={}; ui.reset(now,false,true); }
unsigned preferences() { return ui.preferences(); }
int restore(unsigned packed) { return ui.restore(packed); }
int offset(unsigned elapsed,int selected) { return marquee(30,elapsed,ui.choice[4],selected,ui.reduced()); }
int page() { return int(ui.page); }
int row() { return ui.row; }
int size() { return ui.size(); }
int overlay() { return ui.help?2:ui.detail?1:0; }
int value(unsigned i) { return i<count(settings)?ui.choice[i]:-1; }
int focus() { return ui.row*1000-ui.focus.offset; }
unsigned minutes() { return ui.localMinutes(); }
const char *label(unsigned part) {
    if(ui.host.valid()){
        auto &a=library[ui.host.active];auto &r=a.rows[ui.host.row];
        return part==0?a.name:part==1?r.name:part==2?r.description:"";
    }
    if(ui.playing) {
        auto &g=ui.game;
        const auto &title=titles[g.id];
        if(part==0) return title.title;
        if(part==1) return g.caption();
        if(g.phase==Phase::Setup || g.help) return part==3?title.first:part==4?title.second:"";
        if(part==2 && g.phase==Phase::Pause) return "Paused. Up or Down to select. OK to confirm.";
        return "";
    }
    if(part==0) return ui.pageTitle();
    if(ui.page==Page::Boot) return "";
    if(ui.detail && !ui.help){
        if(ui.page==Page::Clock && part==3)return ui.clocks.state(ui.row);
        if(ui.musicOpen() && part==3)return ui.music.name();
    }
    if(part==1) return ui.item(ui.row).title;
    if(part==2) return ui.action();
    if(part==3 && (ui.help || ui.detail)) return ui.firstLine();
    if(part==4 && (ui.help || ui.detail)) return ui.secondLine();
    if(part==5 && ui.page==Page::Zones)return zones[ui.row].first;
    if(part==5 && ui.choiceAt(ui.row)==9)return zones[ui.choice[9]].first;
    if(part==5 && ui.choiceAt(ui.row)>=0) return ui.item(ui.row).values[ui.choice[ui.choiceAt(ui.row)]];
    return "";
}
Pixel *sheet(int bone) {
    Canvas c{frame.pixels};
    auto p=bone?light:dark;
    c.box(0,0,width,height,p.paper);
    for(unsigned i=0;i<unsigned(Icon::Count);i++)
        icon(c,9+25*(i%9),10+30*(i/9),Icon(i),p.ink);
    return frame.pixels;
}
unsigned leftMs(){return ui.clocks.remaining();}
unsigned elapsedMs(){return ui.clocks.elapsed();}
unsigned lapCount(){return ui.clocks.laps();}
unsigned dieFace(){return ui.clocks.face();}
int timeUp(){return ui.clocks.alert();}
int failures() {
    for(int i=0;i<count(apps);i++) if(measure(apps[i].title,2)>177) return 1;
    for(auto &s:settings) {
        if(measure(s.title,2)>177) return 2;
        for(auto v:s.values) if(v && measure(s.title,2)+7+measure(v)>192) return 2;
    }
    for(auto &d:diagnostics) if(measure(d.title,2)>177) return 3;
    for(auto &b:bricks) if(measure(b.title,2)>177) return 4;
    if(measure(brand,4)+60>width || measure("100%")>30) return 5;
    for(auto &menu:tools) {
        if(measure(menu.title)>56) return 10;
        for(auto &a:menu.rows) {
            if(measure(a.title,2)>177 || measure(a.first,2)>212 || measure(a.second,2)>212) return 11;
            for(auto value:a.values) if(value) return 12;
        }
    }
    Shell fixture;
    if(wrapped({nullptr},0,"A short label",0)!=1 || wrapped({nullptr},0,"",0)!=0) return 13;
    for(auto &title:titles) if(measure(title.first,2)>224 || measure(title.second,2)>224) return 9;
    for(int page=int(Page::Home);page<=int(Page::More);page++) {
        fixture.page=Page(page);
        const int variants=fixture.page==Page::Tools?count(tools):4;
        for(int variant=0;variant<variants;variant++) {
            fixture.tool=fixture.page==Page::Tools?variant:0;
            fixture.brick=Brick(variant<3?variant:2);
            fixture.card=variant==3;
            fixture.choice[3]=variant%2;
            if(measure(fixture.pageTitle())>56) return 6;
            for(fixture.row=0;fixture.row<fixture.size();++fixture.row) {
                if(unsigned(fixture.symbol(fixture.row))>=unsigned(Icon::Count)) return 14;
                for(int mode=0;mode<3;++mode) {
                    fixture.help=mode==1; fixture.detail=mode==2;
                    if(wrapped({nullptr},0,fixture.firstLine(),0)+wrapped({nullptr},0,fixture.secondLine(),0)>3) return 7;
                    if(measure(fixture.action())+measure("Back")+8>224) return 8;
                }
            }
        }
    }
    return 0;
}
}
