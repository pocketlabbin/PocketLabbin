#pragma once
#include "brick_identity.hpp"

// Pure model. A single owner serializes events using current monotonic ms.
// No pin, bus, interrupt handler or transmitter is connected to this code.
namespace safety {
enum class Load { Network, SubGhzTx, Infrared, Receive, Dock };
enum class Stage { Off, Debounce, Settling, Identify, Ready, Cutting, Inhibited };

class Controller {
    struct Lease {
        unsigned id=0;
        bool stopping=false;
    };
    Lease heavy, rx, dock;
    Load owner=Load::Network;
    Stage stage=Stage::Off;
    Identity brick{};
    bool awaitRelease=false;
    unsigned sequence=0, began=0, lastSeat=0, lastId=0;
    unsigned issue() { return sequence==~0u ? 0 : ++sequence; }
    bool identifying() const {
        return stage==Stage::Settling || stage==Stage::Identify;
    }
    void cut() {
        stage=dock.id ? Stage::Cutting : Stage::Inhibited;
        dock.stopping=bool(dock.id);
    }
    Lease *lease(Load load) {
        if(load==Load::Dock) return &dock;
        if(load==Load::Receive) return &rx;
        return load==owner ? &heavy : nullptr;
    }
public:
    // Copy only fully qualified data, servicing deadlines before disclosure.
    bool snapshot(unsigned now, Identity &out) {
        tick(now);
        out={};
        if(stage!=Stage::Ready) return false;
        out=brick;
        return true;
    }
    Stage state() const { return stage; }
    bool powerRequested() const { return identifying() || stage==Stage::Ready; }
    unsigned dockTicket() const { return dock.id; }
    // Keep the UART isolated until rail settling completes. Cutting the
    // request disables isolation control before waiting for the stop ack.
    bool isoRequested() const {
        return stage==Stage::Identify || stage==Stage::Ready;
    }

    // A watchdog must call tick independently of replies. At the exact
    // deadline the expected event is still admissible. Late events cannot heal.
    void tick(unsigned now) {
        if(stage==Stage::Debounce && now-lastSeat>sampleGapMs) stage=Stage::Off;
        if(identifying() && now-began>startupMs) cut();
        if(powerRequested() && now-lastSeat>pollMs) cut();
        if(stage==Stage::Ready && now-lastId>aliveMs) cut();
    }
    unsigned acquire(unsigned now, Load load) {
        tick(now);
        if(heavy.stopping || rx.stopping) return 0;
        if(load==Load::Receive) {
            if(rx.id || (heavy.id && owner!=Load::Infrared)) return 0;
            return rx.id=issue();
        }
        if(identifying() || stage==Stage::Cutting) return 0;
        if(load!=Load::Network && load!=Load::SubGhzTx && load!=Load::Infrared) return 0;
        if(heavy.id || (rx.id && load!=Load::Infrared)) return 0;
        if(dock.id && brick.maxMa>(load==Load::Network?networkMa:continuousMa)) return 0;
        owner=load;
        return heavy.id=issue();
    }
    bool stop(unsigned now, Load load, unsigned ticket) {
        tick(now);
        auto p=lease(load);
        if(!p || !ticket || ticket!=p->id) return false;
        if(load==Load::Dock) cut();
        else p->stopping=true;
        return true;
    }
    bool stopped(unsigned now, Load load, unsigned ticket) {
        auto p=lease(load);
        // A late, unsolicited ack cannot confirm a cutoff first requested
        // while processing that very event. Still service every deadline.
        const bool expected=p && p->stopping && ticket && ticket==p->id;
        tick(now);
        if(!expected) return false;
        *p={};
        if(load==Load::Dock) stage=Stage::Inhibited;
        return true;
    }
    // Unplug, latch fault, transfer error or explicit abort. No auto-retry.
    void fault() { cut(); }
    void removed() { cut(); awaitRelease=false; }
    // This event must be an explicit decision after clearing the fault.
    // No seat history carries over from before the cutoff or its ack.
    bool retry(unsigned now) {
        tick(now);
        if(stage!=Stage::Inhibited || heavy.id || awaitRelease) return false;
        stage=Stage::Off;
        return true;
    }

    // Active-low Hall. A continuously asserted sensor cannot restart a
    // failed power cycle even when a caller repeatedly requests retry.
    void seat(unsigned now, bool high) {
        tick(now);
        if(high) {
            awaitRelease=false;
            if(powerRequested()) cut();
            else if(stage==Stage::Debounce) stage=Stage::Off;
            return;
        }
        if(stage==Stage::Cutting || stage==Stage::Inhibited) return;
        lastSeat=now;
        if(stage==Stage::Off) { stage=Stage::Debounce; began=now; }
        if(stage==Stage::Debounce && now-began>=stableMs && !heavy.id) {
            dock.id=issue();
            if(!dock.id) { cut(); return; }
            awaitRelease=true;
            stage=Stage::Settling;
            began=now;
        } else if(stage==Stage::Settling && now-began>=settleMs) {
            stage=Stage::Identify;
        }
    }
    // The brick's hello reply. An unexpected or different one may indicate a
    // swap, so fail closed.
    void hello(unsigned now, const Identity &id) {
        tick(now);
        if((stage!=Stage::Identify && stage!=Stage::Ready) || !id.valid() ||
           (stage==Stage::Ready && !brick.same(id))) { cut(); return; }
        brick=id;
        lastId=now;
        stage=Stage::Ready;
    }
    // A matched ping reply. The wire session has already checked it.
    void alive(unsigned now) {
        tick(now);
        if(stage!=Stage::Ready) { cut(); return; }
        lastId=now;
    }
};
}
