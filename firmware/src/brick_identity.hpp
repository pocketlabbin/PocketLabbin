#pragma once
#include "safety_limits.hpp"
#include "unit_code.hpp"

namespace safety {
using Byte=unsigned char;
static_assert(sizeof(unsigned)==4 && __CHAR_BIT__==8);
enum class Kind { Joystick=1, Reader=2, Radio=3 };
// What a brick's hello reply says about itself. It is not proof of origin.
struct Identity {
    unsigned kind=0, serial=0, maxMa=0;
    bool valid() const {
        return kind>=unsigned(Kind::Joystick) && kind<=unsigned(Kind::Radio) &&
            serial && serial<=unitcode::highest && maxMa && maxMa<=peakMa;
    }
    bool same(const Identity &o) const { return kind==o.kind && serial==o.serial && maxMa==o.maxMa; }
};
}
