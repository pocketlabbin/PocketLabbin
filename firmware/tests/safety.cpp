#include "../src/safety.hpp"
using namespace safety;
using L=Load;
using S=Stage;
#define CHECK(test) do { if(!(test)) return __LINE__; } while(false)

static Identity make(unsigned maxMa=50, unsigned kind=1, unsigned serial=513) {
    return Identity{kind,serial,maxMa};
}
static void qualify(Controller &c,unsigned t) {
    for(unsigned i=0;i<=200;i+=10) c.seat(t+i,false);
    c.seat(t+210,false);
}
static void attach(Controller &c,unsigned t,Identity id) {
    qualify(c,t);
    c.hello(t+210,id);
}
// Hall stays seated and no ping reply arrives, from t+10 up to and including end.
static void hold(Controller &c,unsigned t,unsigned end) {
    for(unsigned i=10;i<end;i+=10) c.seat(t+i,false);
    c.seat(t+end,false);
}
extern "C" int permits() {
    constexpr L loads[]={L::Network,L::SubGhzTx,L::Infrared};
    for(auto a:loads) for(auto b:loads) {
        Controller c;
        CHECK(c.state()==S::Off && !c.powerRequested() && !c.dockTicket());
        CHECK(!c.acquire(0,L::Dock) && !c.acquire(0,L(77)));
        unsigned old=c.acquire(0,a);
        CHECK(old && !c.stopped(0,a,old) && !c.stop(0,a,0));
        CHECK(!c.acquire(0,b) && c.stop(0,a,old));
        CHECK(!c.stopped(0,a,old+1) && !c.stopped(0,L::Receive,old));
        CHECK(!c.acquire(0,b) && !c.acquire(0,L::Receive));
        CHECK(c.stopped(0,a,old));
        unsigned next=c.acquire(0,b);
        CHECK(next && next!=old && !c.stop(0,a,old) && !c.stopped(0,b,old));
        CHECK(!c.acquire(0,a));
    }
    Controller c;
    unsigned rx=c.acquire(0,L::Receive);
    CHECK(rx && !c.acquire(0,L::Network) && !c.acquire(0,L::SubGhzTx));
    unsigned ir=c.acquire(0,L::Infrared);
    CHECK(ir && c.stop(0,L::Infrared,ir) && c.stopped(0,L::Infrared,ir));
    CHECK(c.stop(0,L::Receive,rx) && !c.acquire(0,L::Network));
    qualify(c,0);
    CHECK(c.powerRequested() && c.stopped(210,L::Receive,rx));
    CHECK(!c.acquire(210,L::Network));
    c.removed();
    c.seat(220,false);
    CHECK(!c.powerRequested());
    return 0;
}
extern "C" int budgets() {
    constexpr unsigned peaks[]={50,51,150,151,300};
    constexpr L loads[]={L::Network,L::SubGhzTx,L::Infrared,L::Receive};
    for(unsigned peak:peaks) for(auto load:loads) {
        Controller c;
        attach(c,0,make(peak));
        CHECK(c.state()==S::Ready);
        bool allowed=load==L::Receive || peak<=(load==L::Network?50u:150u);
        CHECK(bool(c.acquire(210,load))==allowed);
        unsigned old=c.dockTicket();
        CHECK(!c.stopped(210,L::Dock,old) && c.stop(210,L::Dock,old));
        CHECK(!c.powerRequested() && !c.acquire(211,L::Network));
        CHECK(!c.stopped(211,L::Dock,old+1) && c.stopped(211,L::Dock,old));
        CHECK(c.state()==S::Inhibited);
        if(!allowed) CHECK(c.acquire(211,L::Network));
    }
    return 0;
}
extern "C" int handoff() {
    // Both grant orders and both stop orders must preserve the other lease.
    constexpr L heavy[]={L::Infrared,L::Network,L::SubGhzTx};
    for(auto load:heavy) {
        Controller c;
        unsigned id=c.acquire(0,load);
        CHECK(id && bool(c.acquire(0,L::Receive))==(load==L::Infrared));
    }
    for(unsigned first=0;first<2;first++) {
        Controller c;
        attach(c,0,make(50));
        unsigned ir=c.acquire(210,L::Infrared);
        unsigned rx=c.acquire(210,L::Receive);
        CHECK(ir && rx && ir!=rx && !c.acquire(210,L::Receive));
        CHECK(c.stop(211,L::Infrared,ir) && c.stop(211,L::Receive,rx));
        CHECK(!c.stopped(211,L::Infrared,rx) && !c.stopped(211,L::Receive,ir));
        CHECK(c.stopped(212,first?L::Receive:L::Infrared,first?rx:ir));
        CHECK(!c.acquire(212,L::Network) && !c.acquire(212,L::Infrared) && !c.acquire(212,L::Receive));
        CHECK(c.stopped(213,first?L::Infrared:L::Receive,first?ir:rx));
        CHECK(c.acquire(213,L::Network));
    }
    Controller c;
    attach(c,0,make(300));
    unsigned rx=c.acquire(210,L::Receive);
    CHECK(rx && !c.acquire(210,L::Infrared));
    c.removed();
    CHECK(c.stopped(211,L::Dock,c.dockTicket()));
    CHECK(c.retry(212) && !c.acquire(212,L::Network));
    CHECK(c.stop(213,L::Receive,rx) && !c.retry(213));
    CHECK(c.stopped(214,L::Receive,rx) && c.state()==S::Off);
    return 0;
}
extern "C" int deadlines() {
    constexpr unsigned origins[]={0,~250u};
    const auto r=make();
    for(unsigned t:origins) {
        // Hall: the last sample may be at most pollMs old.
        Controller c;
        attach(c,t,r);
        const unsigned dock=c.dockTicket();
        c.tick(t+310); CHECK(c.state()==S::Ready);
        // An unsolicited ack at expiry cannot confirm a cutoff it triggers.
        CHECK(!c.stopped(t+311,L::Dock,dock));
        CHECK(c.state()==S::Cutting && c.dockTicket()==dock && !c.powerRequested());
        CHECK(!c.retry(t+311) && !c.acquire(t+311,L::Network));
        CHECK(c.stopped(t+312,L::Dock,dock) && !c.stopped(t+312,L::Dock,dock));
        CHECK(!c.retry(t+312)); c.seat(t+312,true); CHECK(c.retry(t+312));

        // Ping replies: at most aliveMs apart, whatever the Hall says.
        Controller d;
        attach(d,t,r);
        hold(d,t+210,2000); CHECK(d.state()==S::Ready);
        d.seat(t+2211,false); CHECK(d.state()==S::Cutting);
        Controller e;
        attach(e,t,r);
        hold(e,t+210,1500); e.alive(t+1710);
        hold(e,t+1710,2000); CHECK(e.state()==S::Ready);

        // Hello: due within startupMs of requesting power.
        Controller f;
        qualify(f,t);
        hold(f,t+210,250); f.hello(t+460,r); CHECK(f.state()==S::Ready);
        Controller g;
        qualify(g,t);
        hold(g,t+210,250); g.hello(t+461,r); CHECK(g.state()==S::Cutting);
    }
    Controller c;
    c.fault();
    qualify(c,0);
    CHECK(c.state()==S::Inhibited && c.retry(210));
    c.seat(220,false);
    c.fault();
    qualify(c,230);
    CHECK(c.state()==S::Inhibited && !c.powerRequested());
    return 0;
}
extern "C" int identities() {
    CHECK(make(300,3,9999999).valid() && make(1,1,1).valid());
    CHECK(!make(301).valid() && !make(0).valid());
    CHECK(!make(50,0).valid() && !make(50,4).valid());
    CHECK(!make(50,1,0).valid() && !make(50,1,10000000).valid());
    const Identity bad[]={make(301),make(50,4),make(50,1,0),make(50,1,10000000)};
    for(const auto &id:bad) {
        Controller c; attach(c,0,id);
        CHECK(c.state()==S::Cutting && !c.powerRequested());
    }
    const Identity swapped[]={make(51),make(50,2),make(50,1,514)};
    for(const auto &id:swapped) {
        Controller c; attach(c,0,make());
        c.hello(220,make()); CHECK(c.state()==S::Ready);
        c.hello(230,id); CHECK(c.state()==S::Cutting);
    }
    Controller c; attach(c,0,make(50,2,1234));
    Identity out;
    CHECK(c.snapshot(210,out) && out.same(make(50,2,1234)));
    return 0;
}
extern "C" int sequence() {
    constexpr unsigned origins[]={0,~99u,~205u,~250u};
    for(unsigned t:origins) {
        Controller c;
        for(unsigned i=0;i<200;i++) c.seat(t+i,false);
        CHECK(c.state()==S::Debounce && !c.powerRequested());
        c.seat(t+200,false);
        CHECK(c.powerRequested() && c.state()==S::Settling && !c.isoRequested());
        CHECK(c.acquire(t+200,L::Receive) && !c.acquire(t+200,L::Network));
        c.seat(t+209,false);
        CHECK(!c.isoRequested());
        c.seat(t+210,false);
        CHECK(c.state()==S::Identify && c.isoRequested());
        CHECK(!c.acquire(t+210,L::SubGhzTx));
        c.hello(t+230,make(300));
        CHECK(c.state()==S::Ready && c.isoRequested());
        CHECK(!c.acquire(t+230,L::Network));
        c.tick(t+311);
        CHECK(c.state()==S::Cutting && !c.powerRequested() && !c.isoRequested());
    }
    Controller c;
    c.seat(0,false); c.seat(11,false);
    for(unsigned i=21;i<=201;i+=10) c.seat(i,false);
    CHECK(!c.powerRequested());
    c.seat(202,true);
    CHECK(c.state()==S::Off);
    c.seat(203,true); CHECK(c.state()==S::Off);
    c.seat(204,true); CHECK(c.state()==S::Off);
    return 0;
}
extern "C" int failures() {
    const auto r=make();
    for(unsigned scenario=0;scenario<8;scenario++) {
        Controller c; qualify(c,0);
        if(scenario==0) c.seat(210,true);
        else if(scenario==1) c.fault();
        else if(scenario==2) c.tick(311);
        else if(scenario==3) c.alive(210);          // a ping reply before hello
        else {
            c.hello(210,r);
            switch(scenario) {
            case 4: c.removed(); break;
            case 5: c.fault(); break;
            case 6: c.hello(220,make(51)); break;
            case 7: c.seat(220,true); break;
            }
        }
        CHECK(c.state()==S::Cutting && !c.powerRequested());
        unsigned old=c.dockTicket();
        qualify(c,400);
        CHECK(c.state()==S::Cutting && !c.acquire(610,L::Network));
        CHECK(!c.retry(610) && c.stopped(610,L::Dock,old));
        qualify(c,620);
        CHECK(c.state()==S::Inhibited && !c.powerRequested() && !c.dockTicket());
        c.seat(830,true);
        CHECK(c.retry(830) && !c.retry(830));
        attach(c,840,r);
        CHECK(c.state()==S::Ready && !c.stop(1050,L::Dock,old));
    }
    Controller c;
    attach(c,0,r); c.fault(); CHECK(c.stopped(210,L::Dock,c.dockTicket()) && !c.retry(220));
    c.seat(220,true); CHECK(c.retry(220));
    attach(c,220,make(50,2)); CHECK(c.state()==S::Ready && c.isoRequested());
    return 0;
}
extern "C" int unplug() {
    const auto r=make();
    for(unsigned step=0;step<4;step++) {
        Controller c;
        for(unsigned i=0;i<200;i+=10) c.seat(i,false);
        if(step>=1) c.seat(200,false);
        if(step>=2) c.seat(210,false);
        if(step>=3) c.hello(211,r);
        unsigned ticket=c.dockTicket();
        c.removed();
        CHECK(!c.powerRequested() && !c.isoRequested());
        if(step) CHECK(c.stopped(212,L::Dock,ticket));
        qualify(c,213);
        CHECK(c.state()==S::Inhibited && !c.powerRequested());
        CHECK(c.retry(423));
        c.seat(424,false);
        CHECK(c.state()==S::Debounce && !c.powerRequested());
    }
    Controller c;
    attach(c,0,r);
    unsigned net=c.acquire(210,L::Network);
    CHECK(net);
    c.fault();
    CHECK(c.stopped(211,L::Dock,c.dockTicket()) && !c.acquire(211,L::Infrared));
    CHECK(!c.retry(211) && c.stop(211,L::Network,net));
    for(unsigned i=220;i<=430;i+=10) c.seat(i,false);
    CHECK(!c.powerRequested() && !c.retry(430) && c.stopped(430,L::Network,net));
    c.seat(440,true); CHECK(c.retry(440));
    for(unsigned i=440;i<640;i+=10) c.seat(i,false);
    CHECK(c.state()==S::Debounce && !c.powerRequested());
    c.seat(640,false); CHECK(c.state()==S::Settling);
    c.tick(741); CHECK(c.state()==S::Cutting);
    return 0;
}

static_assert(uartBaud==115200);
extern "C" int pocketMagnet() {
    Controller c;
    for(unsigned i=0;i<5000;i+=10) {
        c.seat(i,true);
        CHECK(c.state()==S::Off && !c.powerRequested() && !c.isoRequested());
    }
    // Repeated short magnetic pulses never accumulate into one attachment.
    for(unsigned i=0;i<1000;i+=10) {
        c.seat(5000+i,i%200==190);
        CHECK(!c.powerRequested() && !c.isoRequested());
    }
    qualify(c,6000);
    CHECK(c.powerRequested() && c.isoRequested());
    for(unsigned t=6220;t<=6300;t+=10) c.seat(t,false);
    c.tick(6401);
    CHECK(!c.powerRequested() && !c.isoRequested());
    return 0;
}
extern "C" int turnedBrick() {
    // Reversed brick. Hall sees a magnet, but the four contacts never meet.
    // Repeat across timer wrap, then prove an actual release can re-arm.
    for(unsigned pass=0;pass<2;++pass) {
        Controller c;
        unsigned t=pass ? 0xffffff00u : 0;
        qualify(c,t);
        unsigned ticket=c.dockTicket();
        CHECK(ticket && c.isoRequested() && c.powerRequested());
        hold(c,t+210,250);
        CHECK(c.powerRequested());
        c.seat(t+461,false);
        CHECK(c.state()==S::Cutting && !c.powerRequested() && !c.isoRequested());
        CHECK(c.stopped(t+462,L::Dock,ticket));
        for(unsigned i=470;i<=60310;i+=10) {
            c.seat(t+i,false);
            CHECK(!c.retry(t+i) && c.state()==S::Inhibited);
            CHECK(!c.powerRequested() && !c.isoRequested());
        }
        c.seat(t+60320,true);
        CHECK(c.retry(t+60320));
        for(unsigned i=0;i<200;i+=10) {
            c.seat(t+60330+i,false);
            CHECK(!c.powerRequested());
        }
        c.seat(t+60530,false);
        CHECK(c.powerRequested() && !c.isoRequested() && c.dockTicket()!=ticket);
    }
    return 0;
}
extern "C" int silentBrick() {
    const auto r=make();
    for(unsigned ready=0;ready<2;ready++) {
        Controller c;
        qualify(c,0);
        if(ready) c.hello(210,r);
        const unsigned deadline=ready?2210:460;
        hold(c,210,deadline-210);
        CHECK(c.isoRequested() && c.powerRequested());
        c.seat(deadline+1,false);
        Identity out=r;
        CHECK(!c.snapshot(deadline+1,out) && !out.valid());
        CHECK(!c.powerRequested() && !c.isoRequested());
    }
    return 0;
}
extern "C" int hallRemoval() {
    const auto r=make();
    for(unsigned step=0;step<3;step++) {
        Controller c;
        for(unsigned i=0;i<=200;i+=10) c.seat(i,false);
        CHECK(c.powerRequested() && !c.isoRequested());
        if(step) c.seat(210,false);
        if(step==2) c.hello(210,r);
        CHECK(c.isoRequested()==bool(step));
        c.seat(211,true);
        CHECK(c.state()==S::Cutting && !c.powerRequested() && !c.isoRequested());
        c.hello(212,r);
        c.alive(212);
        CHECK(c.state()==S::Cutting && !c.isoRequested() && !c.retry(212));
        CHECK(c.stopped(213,L::Dock,c.dockTicket()) && c.retry(213));
    }
    return 0;
}
extern "C" int stuckSensor() {
    Controller c;
    const auto r=make();
    attach(c,0,r);
    // Hall stays low through a physical disconnect. Only the UART goes silent.
    for(unsigned t=220;t<=1210;t+=10) {
        c.seat(t,false);
        if(t%500==0) c.alive(t);
        CHECK(c.state()==S::Ready && c.isoRequested());
    }
    for(unsigned t=1220;t<=3000;t+=10) c.seat(t,false);
    CHECK(c.state()==S::Ready);
    c.seat(3001,false);
    CHECK(c.state()==S::Cutting && !c.isoRequested());
    CHECK(c.stopped(3002,L::Dock,c.dockTicket()));
    for(unsigned t=3010;t<11320;t+=10) {
        c.seat(t,false);
        CHECK(!c.retry(t) && !c.powerRequested() && !c.isoRequested());
    }
    c.seat(11320,true);
    CHECK(c.retry(11320));
    unsigned rx=c.acquire(11320,L::Receive);
    attach(c,11330,r);
    CHECK(rx && c.state()==S::Ready && c.stop(11540,L::Receive,rx));
    return 0;
}

#include "../src/dock_link.hpp"
#include "../src/unit_code.hpp"
namespace {
// A simulated brick on the other end of the wire.
struct Brick {
    Byte out[bricklink::maxFrame]{};
    unsigned size=0, hellos=0, pings=0;
    bool mute=false;
    bricklink::Parser parser;
    static void take(void *self,const Byte *bytes,unsigned n) {
        auto &b=*static_cast<Brick*>(self);
        bricklink::Frame f;
        for(unsigned i=0;i<n;i++) {
            if(!b.parser.push(0,bytes[i],f) || b.mute) continue;
            const Byte hello[12]={2,2,1,0,120,0,0,0,0xd2,0x04,0,0};
            const Byte pong[2]={0,0};
            if(f.type==bricklink::Hello) b.hellos++;
            if(f.type==bricklink::Ping) b.pings++;
            const bool h=f.type==bricklink::Hello;
            b.size=bricklink::encode(b.out,sizeof(b.out),Byte(f.type|bricklink::replyBit),f.seq,
                h?hello:pong,h?12:2);
        }
    }
    void answer(docklink::Dock &dock,unsigned now) {
        const unsigned n=size; size=0;
        for(unsigned i=0;i<n;i++) dock.receive(now,out[i]);
    }
};
}
extern "C" int wire() {
    char code[unitcode::length+1];
    CHECK(unitcode::format(code,"RF",1234) && code[0]=='R' && code[3]=='0' && code[9]=='4' && code[11]=='4' && !code[12]);
    CHECK(unitcode::checkDigit(42)==2 && unitcode::checkDigit(1234)==4);
    CHECK(!unitcode::format(code,"JG",0) && !code[0] && !unitcode::format(code,"JG",10000000));
    Controller c; Brick brick;
    docklink::Dock dock(c,{&brick,Brick::take,nullptr});
    unsigned t=0;
    for(;t<1000;t+=10) { c.seat(t,false); dock.tick(t); brick.answer(dock,t); }
    Identity id;
    CHECK(c.snapshot(t-10,id) && id.same(Identity{2,1234,120}) && brick.hellos==1 && brick.pings);
    for(;t<6000;t+=10) { c.seat(t,false); dock.tick(t); brick.answer(dock,t); }
    CHECK(c.state()==S::Ready);
    brick.mute=true;
    for(;t<9000;t+=10) { c.seat(t,false); dock.tick(t); brick.answer(dock,t); }
    CHECK(!c.powerRequested() && !dock.link().dockPowered());
    // A brick that never answers hello is cut and not retried while seated.
    Controller d; Brick silent; silent.mute=true;
    docklink::Dock other(d,{&silent,Brick::take,nullptr});
    for(t=0;t<2000;t+=10) { d.seat(t,false); other.tick(t); }
    CHECK(d.state()==S::Cutting && !d.powerRequested() && !other.link().dockPowered());
    return 0;
}
