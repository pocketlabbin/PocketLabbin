#pragma once
#include "brick_link.hpp"
#include "safety.hpp"
#include "pins.hpp"

// Binds the wire session to the safety controller. The controller decides dock
// power; the session only talks while the controller has the link enabled.
// There is no UART driver or power control in this file.
namespace docklink {
using safety::Byte;
constexpr unsigned tx=pins::DOCK_SDA, rx=pins::DOCK_SCL, hall=pins::DOCK_SEAT;
static_assert(tx==8 && rx==9 && hall==3 && safety::uartBaud==115200);

struct Port {
    void *context=nullptr;
    void (*write)(void *, const Byte *, unsigned)=nullptr;
    void (*notice)(void *, const bricklink::Notice &)=nullptr;
};

class Dock {
    safety::Controller &controller;
    Port port;
    bricklink::Session session;
    unsigned at=0;
    static void write(void *self,const Byte *bytes,unsigned n) {
        auto &d=*static_cast<Dock*>(self);
        if(d.port.write) d.port.write(d.port.context,bytes,n);
    }
    static void notice(void *self,const bricklink::Notice &n) {
        auto &d=*static_cast<Dock*>(self);
        if(n.kind==bricklink::Event::Identity)
            d.controller.hello(d.at,{n.brick,n.serial,n.maxMa});
        else if(n.kind==bricklink::Event::Pong) d.controller.alive(d.at);
        else if(n.kind==bricklink::Event::PowerOff && n.cut!=bricklink::Cut::Removed)
            d.controller.fault();
        if(d.port.notice) d.port.notice(d.port.context,n);
    }
    void sync(unsigned now) {
        at=now;
        controller.tick(now);
        session.setSeated(now,controller.isoRequested());
    }
public:
    Dock(safety::Controller &c,Port p) : controller(c), port(p),
        session({this,nullptr,write,notice}) {}
    Dock(const Dock &)=delete;
    Dock &operator=(const Dock &)=delete;
    bricklink::Session &link() { return session; }
    // Call after every Hall sample and while idle.
    void tick(unsigned now) { sync(now); session.tick(now); sync(now); }
    void receive(unsigned now,Byte b) { sync(now); session.receive(now,b); sync(now); }
};
}
