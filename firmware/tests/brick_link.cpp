// Native host test for src/brick_link.hpp and src/brick_side.hpp.
// Build and run with: zig c++ -std=c++17 -Isrc -o build/brick_link.exe tests/brick_link.cpp
#include "brick_side.hpp"
#include <cstdio>
#include <vector>

using namespace bricklink;
using Bytes=std::vector<Byte>;

static int failures=0, checks=0;
#define CHECK(x) do { ++checks; if(!(x)) { ++failures; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while(0)

struct Rig {
    struct Got {
        Event kind=Event::PowerOn;
        Cut cut=Cut::Removed;
        Byte request=0, status=0, state=0, first=0, passes=0;
        bool radio=false;
        unsigned maxMa=0, major=0, minor=0, serial=0, brick=0, buttons=0, band=0, type=0;
        int x=0, y=0;
        Bytes data;
    };
    std::vector<Bytes> writes;
    std::vector<bool> powers;
    std::vector<Got> notes;
    static void dock(void *c, bool on) { static_cast<Rig*>(c)->powers.push_back(on); }
    static void write(void *c, const Byte *b, unsigned n) { static_cast<Rig*>(c)->writes.emplace_back(b, b+n); }
    static void notice(void *c, const Notice &n) {
        Rig *r=static_cast<Rig*>(c);
        Got g;
        g.kind=n.kind; g.cut=n.cut; g.request=n.request; g.status=n.status; g.state=n.state;
        g.first=n.first; g.passes=n.passes; g.serial=n.serial; g.brick=n.brick; g.radio=n.radio; g.maxMa=n.maxMa;
        g.major=n.major; g.minor=n.minor; g.buttons=n.buttons; g.band=n.band; g.type=n.type; g.x=n.x; g.y=n.y;
        if(n.data) g.data.assign(n.data, n.data+n.size);
        r->notes.push_back(g);
    }
    Hooks hooks() { return Hooks{this, dock, write, notice}; }
    Byte lastSeq() const { return writes.back()[3]; }
    const Got &last() const { return notes.back(); }
};

static Bytes frame(Byte type, Byte seq, const Bytes &data) {
    Byte buf[maxFrame];
    unsigned n=encode(buf, maxFrame, type, seq, data.empty() ? nullptr : data.data(), unsigned(data.size()));
    return Bytes(buf, buf+n);
}
static void feed(Session &s, unsigned now, const Bytes &bytes) {
    for(Byte b : bytes) s.receive(now, b);
}
// Brings a session to Ready: power at t=0, identity reply at t=60.
static void bringUp(Session &s, Rig &r) {
    s.setSeated(0, true);
    s.tick(20);
    feed(s, 60, frame(Byte(Hello|replyBit), r.lastSeq(), {2, 3, 1, 2, 120, 0, 1, 0, 0x56, 0x34, 0x12, 0}));
}

static void testCodec() {
    const char *check="123456789";
    CHECK(crc8(reinterpret_cast<const Byte*>(check), 9) == 0xF4);
    for(unsigned n=0; n<=maxData; n++) {
        Bytes d(n);
        for(unsigned i=0; i<n; i++) d[i]=Byte(i*7+n);
        const Byte seq=Byte(n%255+1);
        const Bytes f=frame(Configure, seq, d);
        CHECK(f.size()==n+5);
        Parser p; Frame out; bool got=false;
        for(Byte b : f) got=p.push(0, b, out);
        CHECK(got);
        CHECK(out.size==n && out.type==Configure && out.seq==seq);
        for(unsigned i=0; i<n && got; i++) CHECK(out.data[i]==d[i]);
    }
    // Length above 96 is discarded, then a valid frame parses.
    Parser p; Frame out; bool got=false;
    for(Byte b : Bytes{sync, 97, 0x02, 0x01}) got=p.push(0, b, out);
    CHECK(!got);
    for(Byte b : frame(Ping, 9, {})) got=p.push(0, b, out);
    CHECK(got && out.type==Ping && out.seq==9);
    // Bad CRC is discarded, then a valid frame parses.
    Bytes bad=frame(Ping, 4, {});
    bad.back()^=1;
    got=false;
    for(Byte b : bad) got=p.push(0, b, out);
    CHECK(!got);
    for(Byte b : frame(Ping, 5, {})) got=p.push(0, b, out);
    CHECK(got && out.seq==5);
}

static void testGap() {
    const Bytes f=frame(Ping, 5, {});
    Parser p; Frame out; bool got=false;
    for(unsigned i=0; i<3; i++) got=p.push(100, f[i], out);
    for(unsigned i=3; i<f.size(); i++) got=p.push(120, f[i], out);   // exactly 20 ms: kept
    CHECK(got && out.seq==5);
    for(unsigned i=0; i<3; i++) got=p.push(200, f[i], out);
    got=false;
    for(unsigned i=3; i<f.size(); i++) got=p.push(221, f[i], out);   // 21 ms: dropped
    CHECK(!got);
    for(Byte b : f) got=p.push(300, b, out);
    CHECK(got);
}

static void testPowerAndSilence() {
    Rig r; Session s(r.hooks());
    s.setSeated(1000, true);
    CHECK(r.powers.size()==1 && r.powers[0]);
    s.tick(1019);
    CHECK(r.writes.empty());
    s.tick(1020);
    CHECK(r.writes.size()==1 && r.writes.back()==frame(Hello, r.lastSeq(), {}));
    for(unsigned t=1070; t<=1220; t+=50) s.tick(t);
    CHECK(r.writes.size()==5);
    for(const Bytes &w : r.writes) CHECK(w[3]==r.lastSeq());
    s.tick(1249);
    CHECK(s.state()==Phase::Hello && r.writes.size()==5);
    s.tick(1250);
    CHECK(s.state()==Phase::Locked);
    CHECK(r.powers.size()==2 && !r.powers[1]);
    CHECK(r.last().kind==Event::PowerOff && r.last().cut==Cut::Silent);
    s.tick(2000);
    CHECK(r.writes.size()==5);
    // Still seated: stays locked, no power.
    s.setSeated(2000, true);
    CHECK(s.state()==Phase::Locked && r.powers.size()==2);
    // Sensor clears, then a new seat starts power again.
    s.setSeated(2100, false);
    CHECK(s.state()==Phase::Off);
    s.setSeated(2200, true);
    CHECK(s.state()==Phase::Hello && r.powers.size()==3 && r.powers[2]);
}

static void testReadyAndPing() {
    Rig r; Session s(r.hooks());
    bringUp(s, r);
    CHECK(s.state()==Phase::Ready);
    CHECK(r.last().kind==Event::Identity && r.last().maxMa==120 && r.last().major==1 &&
          r.last().minor==2 && r.last().radio && r.last().brick==3 && r.last().serial==0x123456);
    const size_t before=r.writes.size();
    s.tick(559);
    CHECK(r.writes.size()==before);
    s.tick(560);
    CHECK(r.writes.size()==before+1 && r.writes.back()==frame(Ping, r.lastSeq(), {}));
    const Byte ps=r.lastSeq();
    feed(s, 570, frame(Byte(Ping|replyBit), Byte(ps+1), {1, 1}));     // wrong sequence: ignored
    CHECK(r.last().kind!=Event::Pong);
    feed(s, 570, frame(Byte(Ping|replyBit), ps, {1, 1}));
    CHECK(r.last().kind==Event::Pong && r.last().state==1 && r.last().radio);
}

static void testPingLoss() {
    Rig r; Session s(r.hooks());
    bringUp(s, r);
    const size_t base=r.writes.size();
    s.tick(560); s.tick(1060); s.tick(1560);     // three pings sent, none answered
    CHECK(r.writes.size()==base+3);
    s.tick(2059);
    CHECK(s.state()==Phase::Ready);
    s.tick(2060);                                  // third miss counted at this window
    CHECK(s.state()==Phase::Locked);
    CHECK(r.last().kind==Event::PowerOff && r.last().cut==Cut::Silent);
    CHECK(r.powers.back()==false);
}

static void testMismatch() {
    Rig r; Session s(r.hooks());
    s.setSeated(0, true);
    s.tick(20);
    feed(s, 60, frame(Byte(Hello|replyBit), r.lastSeq(), {2, 4, 1, 2, 120, 0, 1, 0, 0x56, 0x34, 0x12, 0}));  // unknown brick type
    CHECK(s.state()==Phase::Locked);
    CHECK(r.last().kind==Event::PowerOff && r.last().cut==Cut::Mismatch);
    CHECK(!r.powers.back());
}

static void testRemoval() {
    Rig r; Session s(r.hooks());
    bringUp(s, r);
    s.setSeated(700, false);
    CHECK(s.state()==Phase::Off);
    CHECK(r.last().kind==Event::PowerOff && r.last().cut==Cut::Removed && !r.powers.back());
    const size_t n=r.writes.size();
    s.tick(5000);
    s.receive(5000, 0xA5);
    CHECK(r.writes.size()==n);
}

static void testRequests() {
    Rig r; Session s(r.hooks());
    const Byte addr[5]={'1','N','o','d','e'};
    CHECK(s.configure(10, 76, 0, 5, addr, 8)==0);      // not ready: refused, nothing sent
    CHECK(r.writes.size()==0 || r.writes.back()[2]!=Configure);
    bringUp(s, r);
    CHECK(s.configure(100, 1, 0, 5, addr, 8)==0);      // channel out of range
    CHECK(s.configure(100, 76, 3, 5, addr, 8)==0);     // rate
    CHECK(s.configure(100, 76, 0, 2, addr, 8)==0);     // address length
    CHECK(s.configure(100, 76, 0, 5, addr, 33)==0);    // payload
    const size_t before=r.writes.size();
    const Byte cs=s.configure(100, 76, 1, 5, addr, 8);
    CHECK(cs!=0 && r.writes.size()==before+1);
    CHECK(r.writes.back()==frame(Configure, cs, {76, 1, 5, '1', 'N', 'o', 'd', 'e', 8}));
    feed(s, 110, frame(Byte(Configure|replyBit), cs, {0}));
    CHECK(r.last().kind==Event::Status && r.last().request==Configure && r.last().status==Ok);
    Byte big[9]={0};
    CHECK(s.send(120, big, 9)==0);                     // above configured payload 8
    CHECK(s.send(120, big, 0)==0);
    const Byte ss=s.send(120, big, 8);
    CHECK(ss!=0);
    feed(s, 130, frame(Byte(Send|replyBit), ss, {Busy}));
    CHECK(r.last().kind==Event::Status && r.last().request==Send && r.last().status==Busy);
    // Timeout of an unanswered request.
    const Byte ls=s.listen(200, true);
    CHECK(ls!=0 && r.writes.back()==frame(Listen, ls, {1}));
    s.tick(699);
    CHECK(r.last().kind!=Event::Timeout);
    s.tick(700);
    CHECK(r.last().kind==Event::Timeout && r.last().request==Listen);
}

static void testReceivedAndFailure() {
    Rig r; Session s(r.hooks());
    bringUp(s, r);
    feed(s, 130, frame(Received, 0, {3, 'a', 'b', 'c'}));
    CHECK(r.last().kind==Event::Received && r.last().data==Bytes({'a', 'b', 'c'}));
    const size_t n=r.notes.size();
    feed(s, 130, frame(Received, 5, {1, 'x'}));        // nonzero sequence: ignored
    feed(s, 130, frame(Received, 0, {2, 'x'}));        // length mismatch: ignored
    CHECK(r.notes.size()==n);
    feed(s, 140, frame(Failure, 0, {Byte(Send), NoAck}));
    CHECK(r.last().kind==Event::Failure && r.last().request==Send && r.last().status==NoAck);
}

static void testScan() {
    Rig r; Session s(r.hooks());
    bringUp(s, r);
    CHECK(s.scan(200, 0)==0);
    const Byte sc=s.scan(200, 2);
    CHECK(sc!=0 && r.writes.back()==frame(Scan, sc, {2}));
    feed(s, 900, frame(Byte(Scan|replyBit), sc, {2, 3, 2, 0, 4, 1}));
    CHECK(r.last().kind==Event::Scan && r.last().first==2 && r.last().passes==2);
    CHECK(r.last().data==Bytes({0, 4, 1}));
    // Mismatched passes or a bad channel range is rejected and the slot kept.
    const Byte sc2=s.scan(900, 1);
    const size_t notes=r.notes.size();
    feed(s, 950, frame(Byte(Scan|replyBit), sc2, {2, 3, 2, 0, 4, 1}));   // passes 2 != 1
    CHECK(r.notes.size()==notes);
    feed(s, 950, frame(Byte(Scan|replyBit), sc2, {Busy}));
    CHECK(r.last().kind==Event::Status && r.last().request==Scan && r.last().status==Busy);
}

static void testNoTxWhileOff() {
    Rig r; Session s(r.hooks());
    const Byte addr[5]={'1','N','o','d','e'};
    CHECK(s.listen(0, true)==0 && s.scan(0, 1)==0 && s.configure(0, 76, 0, 5, addr, 0)==0);
    CHECK(r.writes.empty());
    s.receive(10, sync);
    CHECK(r.writes.empty() && r.powers.empty());
}

// Joins the real brick side to the real Jaeger side.
struct Wire {
    Session *host=nullptr;
    brickside::Responder brick;
    Bytes reply;
    explicit Wire(safety::Identity id) : brick(id) {}
    void take(unsigned now, const Bytes &bytes) {
        Byte out[brickside::replySize];
        for(Byte b : bytes) if(unsigned n=brick.receive(now, b, out, sizeof(out))) reply.assign(out, out+n);
    }
};
static void testBothSides() {
    for(unsigned kind=1; kind<=3; kind++) for(unsigned serial : {1u, 513u, 9999999u}) {
        Rig r; Session s(r.hooks()); Wire w({kind, serial, 300});
        s.setSeated(0, true);
        for(unsigned t=0; t<5000; t+=10) {
            const size_t before=r.writes.size();
            s.tick(t);
            if(r.writes.size()==before) continue;
            w.reply.clear();
            w.take(t, r.writes.back());
            CHECK(!w.reply.empty());
            feed(s, t+1, w.reply);
        }
        CHECK(s.state()==Phase::Ready && r.powers.size()==1);
        CHECK(r.notes[1].kind==Event::Identity && r.notes[1].brick==kind && r.notes[1].serial==serial && r.notes[1].maxMa==300);
    }
    // No stored serial, or one out of range: silent, so Jaeger cuts power.
    for(unsigned serial : {0u, 10000000u}) {
        Wire w({1, serial, 50});
        w.take(0, frame(Hello, 1, {}));
        CHECK(w.reply.empty() && !w.brick.linked());
    }
    Wire w({2, 7, 50});
    w.take(0, frame(Ping, 1, {}));                 // nothing before hello
    CHECK(w.reply.empty());
    w.take(0, frame(Hello, 2, {}));
    CHECK(w.brick.linked() && w.reply.size()==helloSize+5);
    w.reply.clear();
    w.take(0, frame(Hello, 0, {}));                // sequence 0 is never a request
    w.take(0, frame(Byte(Hello|replyBit), 3, {})); // a reply is not a request
    CHECK(w.reply.empty());
    w.take(0, frame(Send, 9, {1}));
    CHECK(w.reply==frame(Failure, 9, {Byte(Send), Unknown}));
}

// Brings a real brick and Jaeger to Ready at t=20.
static void join(Session &s, Rig &r, Wire &w) {
    s.setSeated(0, true); s.tick(20);
    w.take(20, r.writes.back()); feed(s, 20, w.reply);
    CHECK(s.state()==Phase::Ready);
}
static void testStick() {
    Rig r; Session s(r.hooks()); Wire w({1, 513, 50});
    Byte out[brickside::replySize];
    CHECK(!w.brick.stick(0, 0, 0, out, sizeof(out)));          // silent before hello
    join(s, r, w);
    for(int x : {-1000, -256, -1, 0, 1, 255, 1000}) for(int y : {-1000, 0, 1000}) for(unsigned b=0; b<8; b++) {
        const unsigned n=w.brick.stick(x, y, b, out, sizeof(out));
        CHECK(n==stickSize+5);
        feed(s, 40, Bytes(out, out+n));
        CHECK(r.last().kind==Event::Stick && r.last().x==x && r.last().y==y && r.last().buttons==b);
    }
    CHECK(!w.brick.stick(1001, 0, 0, out, sizeof(out)) && !w.brick.stick(0, -1001, 0, out, sizeof(out)) &&
          !w.brick.stick(0, 0, 8, out, sizeof(out)));
    const size_t n=r.notes.size();
    feed(s, 50, frame(Stick, 0, {0xe9, 0x03, 0, 0, 0}));       // x 1001
    feed(s, 50, frame(Stick, 0, {0, 0, 0, 0, 8}));             // unknown button
    feed(s, 50, frame(Stick, 1, {0, 0, 0, 0, 0}));             // sequence must be 0
    feed(s, 50, frame(Stick, 0, {0, 0, 0, 0}));                // short
    feed(s, 50, frame(Tag, 0, {1, 0, 5, 1, 2, 3, 4, 5}));      // not a reader
    CHECK(r.notes.size()==n && !s.read(50, Lf125));
    // Stick traffic alone does not keep power on: pings must be answered.
    for(unsigned t=60; t<4000; t+=20) {
        s.tick(t);
        const unsigned k=w.brick.stick(5, 5, 0, out, sizeof(out));
        feed(s, t, Bytes(out, out+k));
    }
    CHECK(!s.dockPowered());
}
static void testTags() {
    Rig r; Session s(r.hooks()); Wire w({2, 7, 90});
    Byte out[brickside::replySize]; const Byte id[10]={1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    join(s, r, w);
    auto ask=[&](unsigned t, Byte mode) {
        CHECK(s.read(t, mode)); w.reply.clear(); w.take(t, r.writes.back()); feed(s, t, w.reply);
        CHECK(r.last().kind==Event::Status && r.last().request==Read && r.last().status==Ok);
    };
    auto send=[&](unsigned t, Byte band, Byte type, unsigned n) {
        const unsigned k=w.brick.tag(t, band, type, id, n, out, sizeof(out));
        if(!k) return false;
        const size_t before=r.notes.size();
        feed(s, t, Bytes(out, out+k));
        return r.notes.size()==before+1 && r.last().kind==Event::Tag && r.last().band==band &&
            r.last().type==type && r.last().data==Bytes(id, id+n);
    };
    CHECK(w.brick.reading(30)==ReadOff && !send(30, Lf125, 0, 5));
    ask(100, Lf125);
    CHECK(send(110, Lf125, 0, 5) && !send(110, Nfc, 8, 4));
    ask(200, Nfc);
    CHECK(send(210, Nfc, 0x08, 4) && send(210, Nfc, 0, 7) && send(210, Nfc, 0x20, 10) && !send(210, Lf125, 0, 5));
    ask(300, ReadBoth);
    CHECK(send(310, Lf125, 0, 5) && send(310, Nfc, 8, 4));
    CHECK(!send(310, Lf125, 1, 5) && !send(310, Lf125, 0, 4) && !send(310, Nfc, 8, 5) && !send(310, ReadBoth, 0, 5));
    CHECK(!s.read(310, 4));
    CHECK(w.brick.reading(1800)==ReadBoth && w.brick.reading(1801)==ReadOff);   // Jaeger quiet
    // Back: results stop at once, even before the brick has answered.
    CHECK(s.read(320, ReadOff));
    const size_t n=r.notes.size();
    feed(s, 321, frame(Tag, 0, {1, 0, 5, 1, 2, 3, 4, 5}));
    CHECK(r.notes.size()==n);
    // A late answer to an older request cannot switch results back on.
    const Byte old=s.read(330, ReadBoth); CHECK(s.read(331, ReadOff));
    feed(s, 332, frame(Byte(Read|replyBit), old, {Ok}));
    feed(s, 333, frame(Tag, 0, {1, 0, 5, 1, 2, 3, 4, 5}));
    CHECK(r.notes.size()==n);
    ask(340, ReadBoth);
    w.take(350, frame(Hello, 9, {}));                          // new power-up: fields off
    CHECK(w.brick.reading(350)==ReadOff);
    w.reply.clear(); w.take(360, frame(Read, 10, {4}));
    CHECK(w.reply==frame(Byte(Read|replyBit), 10, {BadArgument}) && w.brick.reading(360)==ReadOff);
    s.setSeated(400, false); s.setSeated(500, true);           // results stay off after a re-dock
    CHECK(!s.read(510, Lf125));
}

int main() {
    testCodec();
    testGap();
    testPowerAndSilence();
    testReadyAndPing();
    testPingLoss();
    testMismatch();
    testRemoval();
    testRequests();
    testReceivedAndFailure();
    testScan();
    testNoTxWhileOff();
    testBothSides();
    testStick();
    testTags();
    std::printf("brick_link: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
