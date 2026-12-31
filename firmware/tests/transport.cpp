#include "../src/transport.hpp"
extern "C" void usbOut(const char*,unsigned);
extern "C" void bleOut(const char*,unsigned);
using namespace pocket;
static safety::Controller controller;
static Endpoint<Link::Usb,usbOut> usb(controller);
static Endpoint<Link::Ble,bleOut> ble(controller);
static Metrics metrics{8388608,0,180000,"ota_0","DEV-JAEGER-123456789ABC"};
static char data[65];
extern "C" {
char *buffer() { return data; }
void activeSlot(int second) { metrics.slot=second?"ota_1":"ota_0"; }
void missing(int link,unsigned now,unsigned n) {
    if(link) ble.push(now,nullptr,n,metrics);
    else usb.push(now,nullptr,n,metrics);
}
void push(int link,unsigned now,unsigned n) {
    if(link) ble.push(now,data,n,metrics);
    else usb.push(now,data,n,metrics);
}
void tick(unsigned now) { ble.tick(now); usb.tick(now); }
void disconnect(int link) { if(link) ble.disconnect(); else usb.disconnect(); }
// Only this test harness may inject events into the simulated interlock.
void seat(unsigned now,unsigned high) { controller.seat(now,high!=0); }
void hello(unsigned now,unsigned kind,unsigned serial,unsigned maxMa) {
    controller.hello(now,{kind,serial,maxMa});
}
void alive(unsigned now) { controller.alive(now); }
void removeBrick() { controller.removed(); }
void retry(unsigned now) {
    controller.stopped(now,safety::Load::Dock,controller.dockTicket());
    controller.retry(now);
}
}
