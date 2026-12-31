#pragma once
#include "catalog.hpp"

namespace colour {
// No handlers, user-supplied text or transport bindings. Values are fixtures.
struct ToolMenu {
    const char *title;
    Item rows[4];
};
constexpr ToolMenu tools[]={
    {"Radio",{
        {"Band","433 MHz","Receive only"},
        {"Listen","Not live yet","No real signals"},
        {"Signal demo","Made-up -82 dBm","Just an example"},
        {"Sending","Sending is off","It can only receive"}
    }},
    {"Remote",{
        {"Watch","Not live yet","No real signals"},
        {"Hidden light","Infrared light","Eyes cannot see it"},
        {"Point it","Walls and toys","can block it"},
        {"Sending","Sending is off","No signal sent"}
    }},
    {"Wireless",{
        {"Wi-Fi","Not connected","Wi-Fi is off"},
        {"Bluetooth","Not connected","Bluetooth is off"},
        {"Signal demo","Made-up -58 dBm","Just an example"},
        {"Privacy","No scans or logs","No data collected"}
    }},
    {"Keyboard",{
        {"Typing","Typing is off","No keys sent"},
        {"Shortcuts","None saved","Saving is off"},
        {"Ask first","Authorised testing","only. Ask the owner."},
        {"Sending","Sending is off","No device control"}
    }},
    {"Group",{
        {"Network","Not connected","Radio is off"},
        {"Devices","3 pretend devices","0 real ones"},
        {"Path","2 pretend hops","Through 1 device"},
        {"Messages","0 sent","Radio is off"}
    }},
    {"AI helper",{
        {"Connection","Not connected","No AI service"},
        {"AI key","No key saved","Cannot add one yet"},
        {"Privacy","No prompts saved","No data sent"},
        {"Questions","0 asked","No account used"}
    }}
};
static_assert(count(tools)==6);
}
