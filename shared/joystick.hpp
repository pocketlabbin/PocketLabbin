#pragma once

namespace stick {
enum class Command { none, up, down, left, right, accept, back };
enum class Side { unknown, left, right };
enum class Turn { unknown, upright, half };
struct Fit {
    Side side = Side::unknown;
    Turn turn = Turn::unknown;
    bool known() const {
        return (side == Side::left || side == Side::right)
            && (turn == Turn::upright || turn == Turn::half);
    }
};

// Normalized axis range: -1000 to 1000. Positive Y points toward the top
// of the upright pod. A control event requires a return to neutral to repeat.
class Controller {
    unsigned session = 0;
    bool attached = false, armed = false, stickOnly = false;
    Fit detected{}, manual{}, pending{};
    int dead = 150, threshold = 500;
    bool invertX = false, invertY = false, swap = false;
    static int magnitude(int n) { return n < 0 ? -n : n; }
    // Keep raw scan timing independent of the event-level navigation API.
    enum class Scan { none, center, up, down, left, right, a, b };
    Scan candidate = Scan::none;
    unsigned since=0, last=0, scans=0;
    bool receiving=false;
    Scan classify(int x, int y, unsigned buttons) const {
        const int ax=magnitude(x), ay=magnitude(y);
        if(ax<=dead && ay<=dead) {
            return !buttons ? Scan::center : (buttons==1 ? Scan::a : Scan::b);
        }
        if(buttons || (ax<threshold && ay<threshold)) return Scan::none;
        // Avoid guessing at the axis on broad diagonals. Horizontal actions
        // in stick-only mode have the stricter off-axis limit below.
        if(ax>ay && 4*ay<=3*ax && (!stickOnly || ay<=dead))
            return x>0 ? Scan::right : Scan::left;
        if(ay>ax && 4*ax<=3*ay) return y>0 ? Scan::up : Scan::down;
        return Scan::none;
    }
public:
    void cancelInput() {
        armed=false;
        receiving=false;
        scans=0;
        candidate=Scan::none;
    }
    void expire(unsigned now) {
        // Unsigned subtraction tolerates the millisecond counter rolling over.
        if(receiving && now-last>140) cancelInput();
    }
    bool qualified(unsigned ticket, int x, int y, unsigned buttons, unsigned now) {
        if(!attached || ticket!=session || pending.known() || !fit().known()) return false;
        expire(now);
        if(x < -1000 || x > 1000 || y < -1000 || y > 1000 || buttons>2) {
            cancelInput();
            return false;
        }
        receiving=true;
        const Scan current=classify(x,y,buttons);
        const unsigned elapsed=now-last;
        last=now;
        if(current==Scan::none) {
            if(buttons || magnitude(x)>=threshold || magnitude(y)>=threshold) cancelInput();
            candidate=Scan::none;
            scans=0;
            return false;
        }
        if((current==Scan::center)==armed) {
            candidate=Scan::none;
            scans=0;
            return false;
        }
        if(current!=candidate) {
            candidate=current;
            since=now;
            scans=1;
            return false;
        }
        if(elapsed && scans<3) ++scans;
        if(scans<3 || now-since<40) return false;
        candidate=Scan::none;
        scans=0;
        return true;
    }
    bool enableStickOnly(bool enabled) {
        if (!attached || pending.known()) return false;
        stickOnly = enabled;
        cancelInput();
        return true;
    }
    Fit fit() const { return manual.known() ? manual : detected; }
    unsigned connect(Fit orientation) {
        attached = true;
        stickOnly = false;
        cancelInput();
        pending = {};
        detected = orientation;
        if (++session == 0) ++session;
        return session;
    }
    void detach() {
        attached = stickOnly = false;
        cancelInput();
        pending = detected = {};
    }
    bool configure(Fit overrideFit, int center, int trigger, unsigned flags) {
        const bool automatic = overrideFit.side == Side::unknown && overrideFit.turn == Turn::unknown;
        if ((!automatic && !overrideFit.known()) || center < 0 || trigger > 1000
                || trigger < 50 || trigger - 50 < center || flags > 7) return false;
        pending = {};
        manual = overrideFit;
        dead = center;
        threshold = trigger;
        invertX = flags & 1;
        invertY = flags & 2;
        swap = flags & 4;
        cancelInput();
        return true;
    }
    // Expose a versioned 32-bit profile for storage by the host settings service.
    unsigned profile() const {
        return (1u<<27) | unsigned(dead) | (unsigned(threshold)<<10)
            | (unsigned(manual.side)<<20) | (unsigned(manual.turn)<<22)
            | (unsigned(invertX)<<24) | (unsigned(invertY)<<25) | (unsigned(swap)<<26);
    }
    bool restore(unsigned value) {
        if ((value>>27)!=1) return false;
        return configure({Side((value>>20)&3), Turn((value>>22)&3)},
                         int(value&1023), int((value>>10)&1023), (value>>24)&7);
    }
    bool preview(Fit candidate) {
        if (!attached || !candidate.known()) return false;
        pending = candidate;
        cancelInput();
        return true;
    }
    bool confirm(bool save) {
        if (!pending.known()) return false;
        if (save) manual = pending;
        pending = {};
        return true;
    }
    const char *status() const {
        if (pending.known()) {
            if (pending.side == Side::left) return pending.turn == Turn::half ? "Use left 180?" : "Use left 0?";
            return pending.turn == Turn::half ? "Use right 180?" : "Use right 0?";
        }
        if (!attached) return "Host keys";
        const Fit f = fit();
        if (!f.known()) return "Set orientation";
        if (!armed) return "Center + release";
        if (f.side == Side::left) return f.turn == Turn::half ? "Left 180 ready" : "Left 0 ready";
        return f.turn == Turn::half ? "Right 180 ready" : "Right 0 ready";
    }
    Command sample(unsigned ticket, int x, int y, unsigned buttons) {
        if (pending.known() || !attached || ticket != session || !fit().known()) return Command::none;
        if (x < -1000 || x > 1000 || y < -1000 || y > 1000 || buttons > 2) {
            cancelInput();
            return Command::none;
        }
        const int ax = magnitude(x), ay = magnitude(y);
        if (ax <= dead && ay <= dead && !buttons) {
            armed = true;
            return Command::none;
        }
        if (!armed) return Command::none;
        if (buttons) {
            cancelInput();
            if (ax > dead || ay > dead) return Command::none;
            return (buttons == 1) != swap ? Command::accept : Command::back;
        }
        if (ax < threshold && ay < threshold) return Command::none;
        cancelInput();
        if (ax == ay) return Command::none;
        const bool rotated = fit().turn == Turn::half;
        if (ax > ay) {
            const bool right = (x > 0) != (rotated != invertX);
            if (stickOnly) {
                // Reject slanted gestures to limit unintended menu activation.
                if (ay > dead) return Command::none;
                return right ? Command::accept : Command::back;
            }
            return right ? Command::right : Command::left;
        }
        return ((y > 0) != (rotated != invertY)) ? Command::up : Command::down;
    }
};
}
