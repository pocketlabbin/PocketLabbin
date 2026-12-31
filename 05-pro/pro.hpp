#pragma once
#include "../shared/joystick.hpp"
using size_t = __SIZE_TYPE__;

namespace pro {
enum class Key { up, down, ok, back, help };
enum class Page { home, detail, help, dev };
enum class Action { none, dump };
struct Card { const char *title; const char *help; };
constexpr Card cards[] = {
    {"Sub-GHz", "Radio controls locked pending region and hardware approval."},
    {"NFC/RFID", "Reader status unavailable until the NFC board is qualified."},
    {"IR Remote", "Select a supported device after the IR hardware test."},
    {"Wi-Fi/BLE", "Network drivers are offline in this build."},
    {"Mesh Comms", "Mesh transport is offline. LoRa requires a supported brick."},
    {"AI Agent", "No account connected. No credentials are collected."},
    {"Bricks", "Dock power is disabled during mechanical validation."},
    {"Sensors", "Accelerometer and pressure data need a live sensor board."},
    {"Files/SD", "Insert a compatible card after board validation."},
    {"Settings", "Press OK again to switch the light or dark theme."},
    {"Eco Sleep", "Sleep timing needs measurement on the final board."}
};
constexpr unsigned count = sizeof(cards)/sizeof(cards[0]);

struct Ui {
    Page page = Page::home;
    Page prior = Page::home;
    unsigned index = 0;
    bool light = false;
    stick::Controller joystick{};
    void detachStick() { joystick.detach(); }
    unsigned connectStick(stick::Fit fit) {
        if (page == Page::dev || (page == Page::help && prior == Page::dev)) return 0;
        return joystick.connect(fit);
    }
    stick::Command navigate(unsigned ticket, int x, int y, unsigned buttons) {
        auto cmd = joystick.sample(ticket,x,y,buttons);
        switch(cmd) {
            case stick::Command::up: key(Key::up); break;
            case stick::Command::down: key(Key::down); break;
            case stick::Command::accept: key(Key::ok); break;
            case stick::Command::back: key(Key::back); break;
            default: break; // horizontal events reserved for two-dimensional screens
        }
        return cmd;
    }
    void boot(bool back, bool down) {
        joystick.detach();
        page = prior = Page::home;
        index = 0;
        light = false;
        if (back || down) page = Page::dev;
    }
    unsigned background() const { return light && page != Page::dev ? 0xFFFFFFu : 0u; }
    unsigned foreground() const { return background() ^ 0xFFFFFFu; }
    const char *body() const {
        if (page == Page::dev) return "PRO DEV MODE | OK: Dump USB log";
        if (page == Page::help && prior == Page::dev)
            return "OK exports one diagnostic row. Back returns home.";
        if (page == Page::home) return cards[index].title;
        return cards[index].help;
    }
    Action key(Key k) {
        if (page == Page::help) {
            if (k == Key::back || k == Key::help) page = prior;
        } else if (k == Key::help) {
            prior = page;
            page = Page::help;
        } else if (k == Key::back) {
            page = Page::home;
        } else if (page == Page::dev) {
            if (k == Key::ok) return Action::dump;
        } else if (page == Page::home) {
            if (k == Key::down) index = (index+1)%count;
            if (k == Key::up) index = (index+count-1)%count;
            if (k == Key::ok) page = Page::detail;
        } else if (k == Key::ok && index == 9) {
            light = !light;
        }
        return Action::none;
    }
};

// Desktop fixture only. A production adapter must source identity from the device.
namespace simulation {
constexpr char request[] = R"({"protocol":"proto_v1","op":"identify"})";
constexpr char reply[] = R"({"protocol":"proto_v1","op":"identify","edition":"PRO","serial":"SIM-PRO-001","firmware":"0.1.0-dev","chip":"ESP32-S3","slot":"ota_0"})";
constexpr char csv[] = "SIM-PRO-001,,PRO,,,,,,,,,,,,,,SIMULATED_UNTESTED";
inline const char *identify(const char *data, size_t length) {
    if (!data || !length || length > 512 || data[length-1] != '\n') return nullptr;
    --length;
    if (length && data[length-1] == '\r') --length;
    if (length != sizeof(request)-1) return nullptr;
    for(size_t i=0;i<length;++i) if(data[i]!=request[i]) return nullptr;
    return reply;
}
}
}
