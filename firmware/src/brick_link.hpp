#pragma once
#include "brick_identity.hpp"

// Jaeger side of the Jaeger-to-brick UART link, version 2 (see protocol/README.md).
// Pure codec and power model. Nothing here touches a UART, a pin or the dock
// power output. The firmware layer must:
//   - feed every byte from the brick to receive(), with a monotonic
//     millisecond clock, and call tick() on the same clock while idle;
//   - drive dock power only from the dock hook. Keep TX low or floating while
//     dock power is off. This model never calls write() unless powered;
//   - send each write() slice to the UART (115200 8N1) before returning.
// Values marked "assumed" were chosen here. brick_side.hpp uses the same ones.
namespace bricklink {
using safety::Byte;

constexpr Byte sync=0xA5, replyBit=0x80;
constexpr unsigned maxData=96, maxFrame=maxData+5;
constexpr unsigned gapMs=20;                                  // pause that drops a partial frame
constexpr unsigned helloFirstMs=20, helloRetryMs=50, helloDeadlineMs=250;
constexpr unsigned pingMs=500, missedLimit=3;
constexpr unsigned replyMs=500, scanMs=60000;                 // assumed: not in the proposal
constexpr unsigned slots=4, defaultPayload=32, maxPayload=32;
constexpr unsigned protocolVersion=2, helloSize=12, firstChannel=2, lastChannel=80;

enum Type : Byte {
    Hello=0x01, Ping=0x02, Configure=0x10, Listen=0x11, Send=0x12, Scan=0x13, Read=0x14,
    Received=0x20, Stick=0x21, Tag=0x22, Failure=0x7F
};
// Read request modes, also the band of a tag result (Both is for requests only).
enum Mode : Byte { ReadOff=0, Lf125=1, Nfc=2, ReadBoth=3 };
constexpr int stickMax=1000;                                  // range of the shared joystick controller
constexpr unsigned stickSize=5, stickMs=20, maxTagId=10;
// 125 kHz: 5 ID bytes, type 0. NFC: 4, 7 or 10 ID bytes, type is the tag's SAK byte.
inline bool tagShape(Byte band, Byte type, unsigned n) {
    return band==Lf125 ? !type && n==5 : band==Nfc && (n==4 || n==7 || n==10);
}
enum Status : Byte { Ok=0, BadArgument=1, NoRadio=2, Busy=3, NoAck=4, Unknown=5 };

// CRC-8, polynomial 0x07, initial value 0, no reflection (CRC-8/SMBUS).
// Assumed: the proposal names the polynomial only.
inline Byte crcStep(Byte crc, Byte b) {
    crc^=b;
    for(unsigned i=0;i<8;i++) crc=Byte((crc&0x80)?((crc<<1)^0x07):(crc<<1));
    return crc;
}
inline Byte crc8(const Byte *p, unsigned n) {
    Byte crc=0;
    while(n--) crc=crcStep(crc,*p++);
    return crc;
}

// Writes sync, length (data bytes only), type, sequence, data and CRC.
// Assumed: CRC covers length, type, sequence and data.
inline unsigned encode(Byte *out, unsigned capacity, Byte type, Byte seq, const Byte *data, unsigned n) {
    if(!out || n>maxData || capacity<n+5 || (n && !data)) return 0;
    out[0]=sync; out[1]=Byte(n); out[2]=type; out[3]=seq;
    for(unsigned i=0;i<n;i++) out[4+i]=data[i];
    out[4+n]=crc8(out+1,n+3);
    return n+5;
}

// Hello reply, version 2, 12 bytes: version, brick type, firmware major, minor,
// max mA (low byte first), radio on, 0, serial (4 bytes, low byte first).
// Brick types: 1 joystick, 2 RFID/NFC reader, 3 radio.
struct Frame {
    unsigned size=0;
    Byte type=0, seq=0;
    Byte data[maxData]{};
};

// Streaming parser. A pause over gapMs inside a frame drops it. A bad length
// or CRC discards it and resumes the search for sync.
class Parser {
    enum class Stage : Byte { Sync, Length, Type, Seq, Data, Crc };
    Stage stage=Stage::Sync;
    unsigned last=0, got=0;
    Byte crc=0;
    Frame cur;
public:
    void tick(unsigned now) {
        if(stage!=Stage::Sync && unsigned(now-last)>gapMs) stage=Stage::Sync;
    }
    void reset() { stage=Stage::Sync; }
    // Returns true with a complete, checksum-valid frame in out.
    bool push(unsigned now, Byte b, Frame &out) {
        tick(now);
        last=now;
        switch(stage) {
        case Stage::Sync:
            if(b==sync) { stage=Stage::Length; crc=0; }
            return false;
        case Stage::Length:
            if(b>maxData) { stage=Stage::Sync; return false; }
            cur.size=b; crc=crcStep(crc,b); stage=Stage::Type;
            return false;
        case Stage::Type:
            cur.type=b; crc=crcStep(crc,b); stage=Stage::Seq;
            return false;
        case Stage::Seq:
            cur.seq=b; crc=crcStep(crc,b); got=0;
            stage=cur.size ? Stage::Data : Stage::Crc;
            return false;
        case Stage::Data:
            cur.data[got++]=b; crc=crcStep(crc,b);
            if(got==cur.size) stage=Stage::Crc;
            return false;
        case Stage::Crc:
            stage=Stage::Sync;
            if(b!=crc) return false;
            out=cur;
            return true;
        }
        return false;
    }
};

enum class Phase : Byte { Off, Hello, Ready, Locked };
enum class Cut : Byte { Silent, Mismatch, Removed };
enum class Event : Byte { PowerOn, PowerOff, Identity, Pong, Status, Received, Scan, Failure, Timeout, Stick, Tag };

// Valid only during the callback: data points into the parser's frame.
struct Notice {
    Event kind=Event::PowerOn;
    Cut cut=Cut::Removed;
    Byte request=0, status=0, state=0, major=0, minor=0, first=0, passes=0;
    bool radio=false;
    unsigned maxMa=0, serial=0;
    Byte brick=0, buttons=0, band=0, type=0;
    int x=0, y=0;
    const Byte *data=nullptr;
    unsigned size=0;
};

struct Hooks {
    void *context=nullptr;
    void (*dock)(void *, bool power)=nullptr;
    void (*write)(void *, const Byte *, unsigned)=nullptr;
    void (*notice)(void *, const Notice &)=nullptr;
};

inline bool reached(unsigned now, unsigned at) { return unsigned(now-at)<0x80000000u; }

class Session {
    struct Pending {
        Byte type=0, seq=0, arg=0;   // arg: payload for configure, passes for scan, mode for read
        unsigned deadline=0;
    };
    Hooks hooks;
    Parser parser;
    Phase phase=Phase::Off;
    bool seated=false;
    unsigned powerAt=0, nextHello=0, nextPing=0, missed=0;
    Byte helloSeq=0, pingSeq=0, seq=0, limit=defaultPayload, brick=0, reading=ReadOff;
    Pending pend[slots]{};

    void notify(const Notice &n) { if(hooks.notice) hooks.notice(hooks.context,n); }
    void transmit(Byte type, Byte s, const Byte *data, unsigned n) {
        Byte frame[maxFrame];
        const unsigned size=encode(frame,maxFrame,type,s,data,n);
        if(size && hooks.write) hooks.write(hooks.context,frame,size);
    }
    bool inUse(Byte s) const {
        if(s==helloSeq || s==pingSeq) return true;
        for(const auto &p:pend) if(p.seq==s) return true;
        return false;
    }
    Byte nextSeq() {
        for(unsigned i=0;i<255;i++) {
            seq=Byte(seq==255?1:seq+1);
            if(!inUse(seq)) return seq;
        }
        return 0;
    }
    void clearLink() {
        helloSeq=pingSeq=0;
        missed=0;
        brick=0; reading=ReadOff;
        for(auto &p:pend) p=Pending{};
        parser.reset();
    }
    void cut(Cut why) {
        const bool powered=dockPowered();
        clearLink();
        phase = why==Cut::Removed ? Phase::Off : Phase::Locked;
        if(powered) {
            if(hooks.dock) hooks.dock(hooks.context,false);
            Notice n; n.kind=Event::PowerOff; n.cut=why; notify(n);
        }
    }
    void start(unsigned now) {
        phase=Phase::Hello;
        powerAt=now;
        nextHello=now+helloFirstMs;
        helloSeq=nextSeq();
        if(hooks.dock) hooks.dock(hooks.context,true);
        Notice n; n.kind=Event::PowerOn; notify(n);
    }
    void expire(unsigned now) {
        for(auto &p:pend) {
            if(!p.seq || !reached(now,p.deadline)) continue;
            Notice n; n.kind=Event::Timeout; n.request=p.type;
            p=Pending{};
            notify(n);
        }
    }
    int find(Byte request, Byte s) const {
        for(unsigned i=0;i<slots;i++) if(pend[i].seq && pend[i].type==request && pend[i].seq==s) return int(i);
        return -1;
    }
    Byte submit(unsigned now, Byte type, const Byte *data, unsigned n, unsigned timeout, Byte arg) {
        if(phase!=Phase::Ready) return 0;
        Pending *slot=nullptr;
        for(auto &p:pend) if(!p.seq) { slot=&p; break; }
        if(!slot) return 0;
        const Byte s=nextSeq();
        if(!s) return 0;
        *slot=Pending{type,s,arg,now+timeout};
        transmit(type,s,data,n);
        return s;
    }
    void handleHello(unsigned now, const Frame &f) {
        if(phase!=Phase::Hello || !helloSeq || f.seq!=helloSeq) return;
        if(f.size!=helloSize) { if(f.size>=1 && f.data[0]!=protocolVersion) cut(Cut::Mismatch); return; }
        const Byte *d=f.data;
        const unsigned maxMa=d[4]|(unsigned(d[5])<<8);
        const safety::Identity id{d[1], d[8]|(unsigned(d[9])<<8)|(unsigned(d[10])<<16)|(unsigned(d[11])<<24), maxMa};
        if(d[0]!=protocolVersion || !id.valid() || d[6]>1 || d[7]!=0) {
            cut(Cut::Mismatch);
            return;
        }
        helloSeq=0;
        phase=Phase::Ready;
        brick=d[1];
        pingSeq=0; missed=0; nextPing=now+pingMs;
        Notice n; n.kind=Event::Identity; n.maxMa=maxMa; n.major=d[2]; n.minor=d[3]; n.radio=d[6]==1;
        n.brick=d[1]; n.serial=id.serial;
        notify(n);
    }
    void handlePing(const Frame &f) {
        if(phase!=Phase::Ready || !pingSeq || f.seq!=pingSeq || f.size!=2 || f.data[0]>1 || f.data[1]>2) return;
        pingSeq=0; missed=0;
        Notice n; n.kind=Event::Pong; n.radio=f.data[0]==1; n.state=f.data[1];
        notify(n);
    }
    // Sent by the brick without a request, sequence 0. Taken only from the
    // brick type that owns the message, and tags only while reading is on.
    void handleStick(const Frame &f) {
        if(phase!=Phase::Ready || brick!=unsigned(safety::Kind::Joystick) || f.seq || f.size!=stickSize) return;
        auto axis=[&](unsigned i) { const int v=f.data[i]|(int(f.data[i+1])<<8); return v>32767?v-65536:v; };
        Notice n; n.kind=Event::Stick; n.x=axis(0); n.y=axis(2); n.buttons=f.data[4];
        if(n.x<-stickMax || n.x>stickMax || n.y<-stickMax || n.y>stickMax || n.buttons>7) return;
        notify(n);
    }
    void handleTag(const Frame &f) {
        if(phase!=Phase::Ready || f.seq || f.size<3 || f.size!=3u+f.data[2] ||
           !tagShape(f.data[0],f.data[1],f.data[2]) || !(reading&f.data[0])) return;
        Notice n; n.kind=Event::Tag; n.band=f.data[0]; n.type=f.data[1]; n.data=f.data+3; n.size=f.data[2];
        notify(n);
    }
    void handle(unsigned now, const Frame &f) {
        if(f.type==Stick) { handleStick(f); return; }
        if(f.type==Tag) { handleTag(f); return; }
        if(f.type==Received) {
            if(phase==Phase::Ready && !f.seq && f.size>=1 && f.data[0]==f.size-1 && f.data[0]<=maxPayload) {
                Notice n; n.kind=Event::Received; n.data=f.data+1; n.size=f.size-1;
                notify(n);
            }
            return;
        }
        if(f.type==Failure) {
            if(phase!=Phase::Ready || f.size!=2) return;
            for(auto &p:pend) {
                if(p.seq && p.type==f.data[0] && (!f.seq || p.seq==f.seq)) { p=Pending{}; break; }
            }
            Notice n; n.kind=Event::Failure; n.request=f.data[0]; n.status=f.data[1];
            notify(n);
            return;
        }
        if(!(f.type&replyBit)) return;
        const Byte request=Byte(f.type&~replyBit);
        if(request==Hello) { handleHello(now,f); return; }
        if(request==Ping) { handlePing(f); return; }
        const int slot=find(request,f.seq);
        if(slot<0 || phase!=Phase::Ready) return;
        const Pending p=pend[slot];
        if(request==Scan && f.size>=3 && f.size==3u+f.data[1]) {
            // Scan result: first channel, channel count, passes, hits per channel.
            if(f.data[1]==0 || f.data[2]!=p.arg || f.data[0]<firstChannel ||
               unsigned(f.data[0])+f.data[1]-1>lastChannel) return;
            pend[slot]=Pending{};
            Notice n; n.kind=Event::Scan; n.first=f.data[0]; n.passes=f.data[2];
            n.data=f.data+3; n.size=f.data[1];
            notify(n);
            return;
        }
        if(f.size!=1 || f.data[0]>Unknown) return;
        pend[slot]=Pending{};
        if(request==Configure && f.data[0]==Ok) limit=Byte(p.arg ? p.arg : defaultPayload);
        if(request==Read && f.data[0]==Ok) reading=p.arg;
        Notice n; n.kind=Event::Status; n.request=request; n.status=f.data[0];
        notify(n);
    }

public:
    explicit Session(Hooks h) : hooks(h) {}

    Phase state() const { return phase; }
    bool dockPowered() const { return phase==Phase::Hello || phase==Phase::Ready; }

    // Hall sensor: true while a brick is seated. Starting power is the only
    // way out of Off. Locked clears only when the sensor clears.
    void setSeated(unsigned now, bool present) {
        tick(now);
        seated=present;
        if(!present) {
            if(dockPowered()) cut(Cut::Removed);
            else if(phase==Phase::Locked) phase=Phase::Off;
        } else if(phase==Phase::Off) {
            start(now);
        }
    }

    // Services timers. Call while idle as well as on traffic.
    void tick(unsigned now) {
        parser.tick(now);
        expire(now);
        if(phase==Phase::Hello) {
            if(reached(now,powerAt+helloDeadlineMs)) { cut(Cut::Silent); return; }
            if(reached(now,nextHello)) {
                transmit(Hello,helloSeq,nullptr,0);
                nextHello=now+helloRetryMs;
            }
        } else if(phase==Phase::Ready && reached(now,nextPing)) {
            if(pingSeq && ++missed>=missedLimit) { cut(Cut::Silent); return; }
            pingSeq=nextSeq();
            transmit(Ping,pingSeq,nullptr,0);
            nextPing=now+pingMs;
        }
    }

    void receive(unsigned now, Byte b) {
        tick(now);
        if(!dockPowered()) { parser.reset(); return; }
        Frame f;
        if(parser.push(now,b,f)) handle(now,f);
    }

    // Requests return the sequence number, or 0 when refused (not ready,
    // invalid argument, or no free slot). Replies arrive through notices.
    Byte configure(unsigned now, Byte channel, Byte rate, Byte addrLen, const Byte *address, Byte payload) {
        if(channel<firstChannel || channel>lastChannel || rate>2 || addrLen<3 || addrLen>5 ||
           !address || payload>maxPayload) return 0;
        const Byte body[9]={channel,rate,addrLen,address[0],address[1],address[2],address[3],address[4],payload};
        return submit(now,Configure,body,9,replyMs,payload);
    }
    Byte listen(unsigned now, bool on) {
        const Byte body[1]={Byte(on?1:0)};
        return submit(now,Listen,body,1,replyMs,0);
    }
    Byte send(unsigned now, const Byte *bytes, unsigned n) {
        if(!bytes || n<1 || n>maxPayload || n>limit) return 0;
        return submit(now,Send,bytes,n,replyMs,0);
    }
    // Reader brick only. Results stop at once; new ones are taken only after the
    // brick confirms. On Timeout or a refusal, show an error and send ReadOff.
    Byte read(unsigned now, Byte mode) {
        if(phase!=Phase::Ready || brick!=unsigned(safety::Kind::Reader) || mode>ReadBoth) return 0;
        reading=ReadOff;
        for(auto &p:pend) if(p.type==Read) p=Pending{};
        const Byte body[1]={mode};
        return submit(now,Read,body,1,replyMs,mode);
    }
    Byte scan(unsigned now, Byte passes) {
        if(!passes) return 0;
        const Byte body[1]={passes};
        return submit(now,Scan,body,1,scanMs,passes);
    }
};
}
