#pragma once
namespace colour {
// English catalog. Product name is kept in a single UTF-8 string.
constexpr char brand[]="J\xc3\xa4ger";
struct Item {
    const char *title,*first,*second;
    const char *values[4]{};
};
constexpr Item landing[]={
    {"Play","Pick a game","OK to start"},
    {"Explore","Look inside","six pocket tools"},
    {"Bricks","Snap on a brick","to try it out"},
    {"Clock","Time a game","or roll a die"},
    {"Settings","Pick a look","or change the speed"},
    {"Help","Up or down to pick","OK opens. Back exits."}
};
// Fixed offsets. Cities without seasonal clock changes plus explicit UTC choices.
constexpr Item zones[]={
    {"India","UTC+5:30","Fixed offset"},{"UTC","UTC+0","Fixed offset"},
    {"Honolulu","UTC-10","Fixed offset"},{"Phoenix","UTC-7","Fixed offset"},
    {"Mexico City","UTC-6","Fixed offset"},{"Lima","UTC-5","Fixed offset"},
    {"Caracas","UTC-4","Fixed offset"},{"Buenos Aires","UTC-3","Fixed offset"},
    {"Lagos","UTC+1","Fixed offset"},{"Johannesburg","UTC+2","Fixed offset"},
    {"Nairobi","UTC+3","Fixed offset"},{"Dubai","UTC+4","Fixed offset"},
    {"Kathmandu","UTC+5:45","Fixed offset"},{"Singapore","UTC+8","Fixed offset"},
    {"Tokyo","UTC+9","Fixed offset"},{"Brisbane","UTC+10","Fixed offset"}
};
constexpr int zoneMinutes[]={330,0,-600,-420,-360,-300,-240,-180,60,120,180,240,345,480,540,600};
constexpr Item timers[]={
    {"Timer","Pick a time","OK starts or pauses"},
    {"Stopwatch","OK starts or pauses","Up marks a lap"},
    {"Roll a die","Take turns","OK rolls again"}
};
constexpr Item musicItem{"SD music","Silent draft","Sample tracks only"};
constexpr Item emptyDock{"Add a brick","Snap it on top","Wait for its name"};
// Plain names first. Help on each row gives the technical name.
constexpr Item apps[]={
    {"Radio","Sub-GHz, 433 MHz","Receive only"},
    {"Remote","Infrared","Not live yet"},
    {"Wireless","Wi-Fi + Bluetooth","Not live yet"},
    {"Keyboard","USB keyboard (HID)","Not live yet"},
    {"Group","Mesh network","Not live yet"},
    {"AI helper","Network AI","Not live yet"}
};
constexpr const char *guidance[]={
    "433 MHz. Receive only.","No signals are sent","Both radios are off",
    "Authorised testing only","Nobody is connected","Nothing is sent"
};
static_assert(sizeof(guidance)/sizeof(*guidance)==sizeof(apps)/sizeof(*apps));
constexpr Item bricks[]={
    {"Joystick","Tilt it to move","A picks. B goes back."},
    {"Card reader","Reads card IDs only","No card yet"}
};
// Saved choices use this order. The menus below pick their own order.
constexpr Item settings[]={
    {"Colours","Pick your look","Dark or light",{"Dark","Light"}},
    {"Brightness","Saved for later","Not live yet",{"50%","75%","100%","25%"}},
    {"Screen sleep","Saved for later","Not live yet",{"30 s","60 s","Off","15 s"}},
    {"Less motion","Stops the sliding","Wraps long text",{"Off","On"}},
    {"Scroll speed","For long words only","Long text slides and returns",{"Normal","Slow","Fast"}},
    {"Start sound","Saved for later","No sound yet",{"Off","On"}},
    {"Power saving","Saved for later","Less motion for now",{"Off","On"}},
    {"Region","India, 433 MHz","Receive only",{"India"}},
    {"Language","English for now","More later",{"English"}},
    {"Time zone","Changes the clock","From UTC",{"UTC+5:30","UTC"}},
    {"API keys","Not ready yet","No keys saved"},
    {"Update","Not ready yet","Nothing installed"},
    {"Factory reset","Not ready yet","Nothing erased"}
};
constexpr Item moreSettings{"More","For grown-ups","Clock, region, updates"};
constexpr int easy[]={0,1,5,3,-1}, extra[]={9,2,4,6,7,8,10,11,12};
static_assert(sizeof(easy)/sizeof(int)+sizeof(extra)/sizeof(int)==sizeof(settings)/sizeof(*settings)+1);
constexpr Item diagnostics[]={
    {"Serial","Simulated identity","DEV-JAEGER-02123400ABCD"},
    {"Firmware","0.2.0-dev","OTA slot 0"},
    {"MAC / chip ID","02:12:34:00:AB:CD","ESP32-S3 / 00ABCD"},
    {"Memory","8 MB flash","No PSRAM"},
    {"I2C scan","Bus disabled","Scan pending"},
    {"Brick scan","Host fixture","Dock power locked"},
    {"Battery","3820 mV simulated","No cell connected"},
    {"Self-tests","Host checks only","Bench tests pending"},
    {"CSV log","USB export locked","No live samples"}
};
template<class T, unsigned N> constexpr int count(const T (&)[N]) { return N; }
}
