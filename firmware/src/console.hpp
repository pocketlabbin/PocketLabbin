#pragma once
#include "../../shared/motion.hpp"
#include "safety.hpp"
#include "unit_code.hpp"
#include "../../05-pro/pro.hpp"

namespace pocket {
struct Metrics {
    unsigned flash, psram, heap;
    const char *slot;
    const char *serial;
    unsigned unit=0;   // printed serial number, 0 until the factory writes it
};

// Only protocol literals and internal UI strings enter replies. Never reflect
// command text. Refuse any reply beyond one 512-byte frame, including LF.
struct Frame {
    char data[512];
    unsigned n = 0;
    void put(char c) {
        if (n < sizeof(data)) data[n++] = c;
    }
    Frame &add(const char *s) {
        while (*s) put(*s++);
        return *this;
    }
    Frame &number(unsigned v) {
        char digits[10];
        unsigned count=0;
        do {
            digits[count++] = char('0' + v%10);
            v /= 10;
        } while(v);
        while(count) put(digits[--count]);
        return *this;
    }
    Frame &quoted(const char *value) {
        put('"');
        while (*value) {
            char c=*value++;
            if(c=='"' || c=='\\') put('\\');
            put(static_cast<unsigned char>(c)<32 ? '?' : c);
        }
        put('"');
        return *this;
    }
    const char *finish() {
        if(n>=sizeof(data)) return R"({"error":"frame_too_large"})";
        data[n]=0;
        return data;
    }
};

// Deliberately accept a canonical subset of JSON. Numeric vectors provide
// bounded, allocation-free command arguments. Malformed frames cancel pending input.
struct Reader {
    const char *p;
    bool literal(const char *s) {
        const char *q=p;
        while(*s) if (*q++!=*s++) return false;
        p=q;
        return true;
    }
    bool end(const char *s) { return literal(s) && !*p; }
    bool integer(int &value) {
        const bool neg = literal("-");
        if(*p<'0' || *p>'9') return false;
        if(*p=='0' && p[1]>='0' && p[1]<='9') return false;
        int v=0;
        while(*p>='0' && *p<='9') {
            v=10*v+(*p++-'0');
            if(v>1000) return false;
        }
        value=neg ? -v : v;
        return true;
    }
    bool vector(int *v, unsigned count) {
        for(unsigned i=0; i<count; ++i) {
            if(i && !literal(",")) return false;
            if(!integer(v[i])) return false;
        }
        return end("]}");
    }
};

class Console {
    pro::Ui ui;
    static constexpr const char *edition = "JAEGER";
    FocusMotion motion;
    unsigned focus() const {
        return ui.index;
    }
    unsigned ticket=0, used=0, brick=0, now=0;
    // Catalogue positions for the simulator only. Never write these as device IDs.
    const char *brickName() const {
        return brick==2 ? "Thumb joystick" : brick==4 ? "LF reader" : "None";
    }
    bool discard=false;
    char input[512];
    using Send = void (*)(const char *);
    Send send;
    safety::Controller *controller;
    void discover() {
        Frame f;
        start(f,"discover");
        f.add(R"(,"simulation":true,"brick":)");
        safety::Identity id;
        if(!controller || !controller->snapshot(now,id)) f.add("null");
        else {
            char code[unitcode::length+1];
            unitcode::format(code,unitcode::brickPrefix(id.kind),id.serial);
            f.add(R"({"kind":)").quoted(id.kind==1?"joystick":id.kind==2?"rfid125":"radio")
             .add(R"(,"serial":)").quoted(code)
             .add(R"(,"max_ma":)").number(id.maxMa)
             .add(R"(,"link":"uart","baud":)").number(safety::uartBaud).put('}');
        }
        f.put('}');
        send(f.finish());
    }
    void start(Frame &f,const char *op) {
        f.add(R"({"protocol":"proto_v1","op":)").quoted(op).add(",\"edition\":").quoted(edition);
    }
    void identify(const Metrics &m) {
        Frame f;
        start(f,"identify");
        f.add(",\"serial\":").quoted(m.serial)
         .add(R"(,"firmware":"0.2.0-dev","chip":"ESP32-S3","slot":)").quoted(m.slot).put('}');
        send(f.finish());
    }
    void diagnostics(const Metrics &m) {
        Frame f;
        start(f,"diagnostics");
        // The MAC address is the last 12 characters of the development serial.
        unsigned length=0;
        while(m.serial[length]) ++length;
        char mac[18]{};
        if(length>=12) for(unsigned i=0,o=0;i<12;i++) {
            if(i && !(i&1)) mac[o++]=':';
            mac[o++]=m.serial[length-12+i];
        }
        char code[unitcode::length+1];
        f.add(",\"serial\":").quoted(m.serial).add(",\"unit\":");
        if(unitcode::format(code,unitcode::jaeger,m.unit)) f.quoted(code);
        else f.add("null");
        f.add(",\"mac\":").quoted(mac).add(",\"flash_bytes\":").number(m.flash)
         .add(",\"psram_bytes\":").number(m.psram).add(",\"free_heap\":").number(m.heap)
         .add(R"(,"simulation":true,"hardware_tested":false})");
        send(f.finish());
    }
    void show() {
        Frame f;
        motion.select(focus(),now);
        start(f,"state");
        f.add(R"(,"target_fps":)").number(motion.fps)
         .add(R"(,"focus_millirows":)").number(motion.position)
         .add(R"(,"animation_frames":)").number(motion.frames);
        f.add(R"(,"brick":)").quoted(brickName()).add(R"(,"dock_power":false)");
        f.add(",\"simulation\":true,\"joystick\":").quoted(ui.joystick.status());
        f.add(",\"title\":").quoted(ui.body()).add(",\"page\":").number(unsigned(ui.page));
        f.put('}');
        send(f.finish());
    }
    void boot(bool dev) {
        motion.reset();
        ticket=0; brick=0;
        ui.boot(dev,false);
    }
    void detach() {
        ticket=0; brick=0;
        ui.detachStick();
    }
    bool action(const char *op,const Metrics &m) {
        Reader r{op};
        int v[5]={};
        if(r.end("state\"}")) return true;
        if(r.end("home\"}")) { boot(false); return true; }
        if(r.end("dev\"}")) { boot(true); return true; }
        if(r.end("detach\"}")) { detach(); return true; }
        if(r.literal(R"(brick","args":[)")) {
            if(!r.vector(v,2) || (v[0]!=2 && v[0]!=4) || v[1]<0 || v[1]>1) return false;
            // A replacement invalidates held inputs, even on partial seating.
            detach();
            if(!v[1]) return true;
            if(ui.page==pro::Page::dev ||
               (ui.page==pro::Page::help && ui.prior==pro::Page::dev)) return false;
            brick=unsigned(v[0]);
            return true;
        }
        if(r.literal("joystick\",\"args\":[")) {
            if(!r.vector(v,2) || v[0]<1 || v[0]>2 || v[1]<1 || v[1]>2) return false;
            ticket=ui.connectStick({stick::Side(v[0]),stick::Turn(v[1])});
            if(ticket) brick=2;
            return ticket!=0;
        }
        if(r.literal("sample\",\"args\":[")) {
            if(!ticket || !r.vector(v,3) || v[2]<0 || v[2]>2) return false;
            if(ui.joystick.qualified(ticket,v[0],v[1],unsigned(v[2]),now))
                ui.navigate(ticket,v[0],v[1],unsigned(v[2]));
            return true;
        }
        if(r.literal("profile\",\"args\":[")) {
            return r.vector(v,5) && ui.joystick.configure(
                {stick::Side(v[0]),stick::Turn(v[1])},v[2],v[3],unsigned(v[4]));
        }
        if(r.literal("stick_only\",\"args\":[")) {
            return r.vector(v,1) && (v[0]==0 || v[0]==1) && ui.joystick.enableStickOnly(v[0]);
        }
        if(r.literal("key\",\"args\":[")) {
            if(!r.vector(v,1) || v[0]<0 || v[0]>4) return false;
            ui.joystick.cancelInput();
            if(ui.key(pro::Key(v[0]))==pro::Action::dump) dump(m);
            return true;
        }
        return false;
    }
    void command(const Metrics &m) {
        Reader r{input};
        if(r.literal(R"({"protocol":"proto_v1","op":")")) {
            const char *op=r.p;
            if(r.end("identify\"}")) return identify(m);
            if(r.end("discover\"}")) return discover();
            // Simulation links only expose the two read-only queries.
            if(controller) { send(R"({"error":"invalid_command"})"); return; }
            if(r.end("diagnostics\"}")) return diagnostics(m);
            if(r.end("dump\"}")) return dump(m);
            if(action(op,m)) return show();
        }
        ui.joystick.cancelInput();
        send(R"({"error":"invalid_command"})");
    }
public:
    explicit Console(Send cb, safety::Controller *source=nullptr) : send(cb), controller(source) {}
    void tick(unsigned milliseconds) {
        now=milliseconds;
        motion.tick(now);
        ui.joystick.expire(now);
    }
    void dump(const Metrics &m) { identify(m); diagnostics(m); }
    void reset() {
        used=0; discard=false;
        boot(false);
    }
    void receive(char c, const Metrics &m) {
        if(c=='\n') {
            if(discard) {
                ui.joystick.cancelInput();
                send(R"({"error":"invalid_frame"})");
            }
            else {
                if(used && input[used-1]=='\r') --used;
                input[used]=0;
                command(m);
            }
            used=0;
            discard=false;
        } else if(!discard) {
            if(!c || used>=sizeof(input)-1) discard=true;
            else input[used++]=c;
        }
    }
};
}
