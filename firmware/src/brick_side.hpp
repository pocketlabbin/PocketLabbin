#pragma once
#include "brick_link.hpp"

// Brick side of the dock link: answers Jaeger's hello, ping and read
// requests, and builds joystick and tag messages. No UART or pin
// is used here. The brick firmware feeds received bytes and sends the reply.
// Never write to the dock before the first valid hello: the brick may be on a
// bench supply with nothing listening.
namespace brickside {
using safety::Byte;
constexpr unsigned replySize=bricklink::maxFrame;
constexpr unsigned silentMs=1500;                             // Jaeger pings every 500 ms
constexpr Byte firmwareMajor=0, firmwareMinor=1;

class Responder {
    safety::Identity id;
    bricklink::Parser parser;
    bool greeted=false;
    Byte mode=bricklink::ReadOff;
    unsigned heard=0;
    static Byte low(int v) { return Byte(unsigned(v)); }
    static Byte high(int v) { return Byte(unsigned(v)>>8); }
    static unsigned answer(Byte *out,unsigned capacity,const bricklink::Frame &q,const Byte *data,unsigned n) {
        return bricklink::encode(out,capacity,Byte(q.type|bricklink::replyBit),q.seq,data,n);
    }
public:
    // The serial number comes from the brick's own storage, the current limit
    // from its reviewed board profile. With either missing it stays silent, so
    // Jaeger cuts its power.
    explicit Responder(safety::Identity i) : id(i) {}
    bool linked() const { return greeted; }
    // Which reader fields may be on now. Check before every field-on and often
    // while one is on: it drops to ReadOff when Jaeger goes quiet.
    Byte reading(unsigned now) const { return greeted && now-heard<=silentMs ? mode : Byte(bricklink::ReadOff); }
    // Returns the number of reply bytes in out, or 0.
    unsigned receive(unsigned now,Byte b,Byte *out,unsigned capacity) {
        bricklink::Frame q;
        if(!id.valid() || !parser.push(now,b,q) || !q.seq || (q.type&bricklink::replyBit)) return 0;
        heard=now;
        if(q.type==bricklink::Hello && !q.size) {
            mode=bricklink::ReadOff;
            const Byte body[bricklink::helloSize]={bricklink::protocolVersion,Byte(id.kind),
                firmwareMajor,firmwareMinor,Byte(id.maxMa),Byte(id.maxMa>>8),0,0,
                Byte(id.serial),Byte(id.serial>>8),Byte(id.serial>>16),Byte(id.serial>>24)};
            greeted=true;
            return answer(out,capacity,q,body,sizeof(body));
        }
        if(!greeted) return 0;
        if(q.type==bricklink::Ping && !q.size) {
            const Byte body[2]={0,0};       // radio off, state idle
            return answer(out,capacity,q,body,sizeof(body));
        }
        if(q.type==bricklink::Read && id.kind==unsigned(safety::Kind::Reader)) {
            const bool good=q.size==1 && q.data[0]<=bricklink::ReadBoth;
            mode=good ? q.data[0] : Byte(bricklink::ReadOff);
            const Byte body[1]={good ? bricklink::Ok : bricklink::BadArgument};
            return answer(out,capacity,q,body,1);
        }
        const Byte body[2]={q.type,bricklink::Unknown};
        return bricklink::encode(out,capacity,bricklink::Failure,q.seq,body,sizeof(body));
    }
    // Send every stickMs. x and y from -1000 to 1000, positive y towards the
    // top. Buttons: bit 0 A, bit 1 B, bit 2 stick press.
    unsigned stick(int x,int y,unsigned buttons,Byte *out,unsigned capacity) const {
        const int m=bricklink::stickMax;
        if(!greeted || id.kind!=unsigned(safety::Kind::Joystick) || x<-m || x>m || y<-m || y>m || buttons>7) return 0;
        const Byte body[bricklink::stickSize]={low(x),high(x),low(y),high(y),Byte(buttons)};
        return bricklink::encode(out,capacity,bricklink::Stick,0,body,sizeof(body));
    }
    // One tag ID, only from a band that Jaeger has switched on.
    unsigned tag(unsigned now,Byte band,Byte type,const Byte *bytes,unsigned n,Byte *out,unsigned capacity) const {
        if(!bytes || !bricklink::tagShape(band,type,n) || !(reading(now)&band)) return 0;
        Byte body[3+bricklink::maxTagId]={band,type,Byte(n)};
        for(unsigned i=0;i<n;i++) body[3+i]=bytes[i];
        return bricklink::encode(out,capacity,bricklink::Tag,0,body,3+n);
    }
};
}
