#pragma once
namespace pocket {
// Position in thousandths of a menu row. The display adapter maps rows to pixels.
struct FocusMotion {
    unsigned fps=30, position=0, target=0, origin=0, start=0, last=0;
    unsigned late=0, healthy=0, frames=0, next=0;
    bool moving=false;
    void reset(unsigned row=0) {
        *this=FocusMotion{};
        position=origin=target=row*1000;
    }
    void select(unsigned row, unsigned now) {
        if(target==row*1000) return;
        target=row*1000;
        origin=position;
        start=last=now;
        moving=origin!=target;
        next=1;
    }
    void tick(unsigned now) {
        if(!moving) return;
        unsigned age=now-start;
        // Absolute deadlines avoid accumulating rounded millisecond intervals.
        if(age<200 && age*fps<next*1000) return;
        unsigned gap=now-last;
        if(age<200 && gap<1000/fps) return;
        last=now;
        if(gap*fps>1250 || gap>100) {
            healthy=0;
            if(++late>=2) {
                fps=fps==30 ? 20 : 15;
                late=0;
            }
        } else {
            late=0;
            if(++healthy>=12) {
                fps=fps==15 ? 20 : 30;
                healthy=0;
            }
        }
        ++frames;
        if(age>=200) {
            position=target;
            moving=false;
            return;
        }
        next=age*fps/1000+1;
        // Smoothstep. Both endpoints have zero velocity.
        unsigned t=age*5;
        unsigned weight=t*t*(3000-2*t)/1000000;
        position=(origin*(1000-weight)+target*weight+500)/1000;
    }
};
}
