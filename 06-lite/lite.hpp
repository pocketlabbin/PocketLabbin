#pragma once
#include "../shared/joystick.hpp"



namespace lite {
// Internal flags only. A future bus driver must map approved descriptors to these flags.
enum Capability : unsigned {
    SubGHz=1, Nfc=2, Gnss=4, Cellular=8, LoRa=16, Sensors=32, Files=64, Stick=128
};
enum class Device { None, Extension, GPS, Modem, LongRange, Sensor, Joystick, LFReader };
struct Descriptor {
    Device kind;
    unsigned version, flags;
    bool powerGood, radioEnabled, mounted;
};
struct Entry { unsigned required; const char *name, *help; };
static constexpr Entry menu[] = {
    {0,"IR Remote","Choose device"},
    {0,"Wi-Fi/BLE","Network settings"},
    {0,"USB HID","Consent required"},
    {0,"Mesh Comms","Wi-Fi/BLE mesh"},
    {0,"AI Agent","Needs Wi-Fi"},
    {0,"Bricks","Check dock"},
    {0,"Settings","Theme and sleep"},
    {SubGHz,"Sub-GHz","Region check"},
    {Nfc,"NFC/RFID","Check reader"},
    {Gnss,"GNSS","Location consent"},
    {Cellular,"Cellular","Check carrier"},
    {LoRa,"LoRa","Mesh extension"},
    {Sensors,"Sensors","Calibration"},
    {Stick,"Joystick","Center stick"},
    {Files,"Extension SD","Eject before off"}
};
struct UI {
    bool inverted=false, ecoSleep=false, dev=false, help=false;
    unsigned caps=0, cursor=0, session=0;
    static constexpr unsigned chunkLimit=128;
    stick::Controller joystick{};
    void detachStick() { if (caps & Stick) dock({}); }
    unsigned connectStick(stick::Fit fit) {
        if (dev || !(caps & Stick)) return 0;
        return joystick.connect(fit);
    }
    stick::Command navigate(unsigned ticket, int x, int y, unsigned buttons) {
        auto cmd = joystick.sample(ticket,x,y,buttons);
        switch(cmd) {
            case stick::Command::up: move(false); break;
            case stick::Command::down: move(true); break;
            case stick::Command::accept: help=true; break;
            case stick::Command::back: help=false; break;
            default: break;
        }
        return cmd;
    }
    void boot(bool back) {
        dock({});
        dev=back;
    }
    void dock(Descriptor d) {
        joystick.detach();
        ++session;
        caps=0; cursor=0; help=false;
        if (d.version!=1 || !d.powerGood) return;
        unsigned allowed=0;
        switch(d.kind){
            case Device::Extension: allowed=SubGHz|Nfc|Sensors|(d.mounted?unsigned(Files):0u); break;
            case Device::GPS: allowed=Gnss; break;
            case Device::Modem: allowed=Cellular; break;
            case Device::LongRange: allowed=LoRa; break;
            case Device::Sensor: allowed=Sensors; break;
            case Device::Joystick: allowed=Stick; break;
            case Device::LFReader: allowed=Nfc; break;
            default: return;
        }
        if (!d.radioEnabled) allowed &= ~(SubGHz|Nfc|Cellular|LoRa);
        caps=d.flags & allowed;
    }
    bool acceptRead(unsigned ticket, unsigned bytes) const {
        return ticket==session && (caps&Files) && bytes && bytes<=chunkLimit;
    }
    bool visible(const Entry &item) const {
        return (caps & item.required)==item.required;
    }
    unsigned count() const {
        unsigned n=0;
        for(const auto &item:menu) n+=visible(item);
        return n;
    }
    const Entry &selected() const {
        unsigned i=0;
        for(const auto &item:menu) if(visible(item) && i++==cursor) return item;
        return menu[0];
    }
    void move(bool forward) {
        const auto n=count();
        cursor=(cursor+(forward?1:n-1))%n;
        help=false;
    }
    const char *row(unsigned n) const {
        if(dev){
            const char *lines[]={"DEV MODE LITE","SIM-LITE-001","MAC/BAT unknown","Flash unmeasured","Tests pending"};
            return n<5?lines[n]:"";
        }
        switch(n){
            case 0: return inverted?"LITE INV":"LITE STD";
            case 1: return ecoSleep?"ECO":"ON";
            case 2: return selected().name;
            case 3: return help?selected().help:"";
            case 4: return help?"BACK Close":"OK Help";
            default: return "";
        }
    }
};
}
