#include "diagnostic.hpp"
#include "inactive.hpp"
#include "safety_limits.hpp"

namespace {
bool safe=false;
constexpr unsigned keys[]={pins::UP,pins::DOWN,pins::LEFT,pins::RIGHT,
                           pins::CENTER,pins::OK,pins::BACK};
unsigned pressed() {
    unsigned mask=0;
    for(unsigned i=0;i<7;++i) if(!digitalRead(keys[i])) mask|=1u<<i;
    return mask;
}
void testKeys() {
    unsigned seen=0, previous=0, samples=0;
    unsigned stable=~0u;
    bool released=false;
    const unsigned start=millis();
    while(Serial && unsigned(millis()-start)<30000) {
        delay(5);
        unsigned mask=pressed();
        if(mask!=previous) { samples=0; previous=mask; }
        if(++samples!=5 || mask==stable) continue;
        stable=mask;
        if(mask && (!released || (mask & (mask-1)) || (mask & seen))) {
            Serial.println("FAIL keys held, simultaneous or repeated");
            return;
        }
        seen|=mask;
        released=!mask;
        if(released && seen==127) { Serial.println("PASS keys"); return; }
    }
    Serial.printf("FAIL keys timeout or disconnect seen_mask=%u\n",seen);
}
// Active-low TSOP input. Wait cooperatively for the leading mark, then
// poll at most one frame. Bound every edge wait, including a stuck input.
unsigned irPulse(bool high, unsigned limit) {
    const unsigned start=micros();
    while(bool(digitalRead(pins::IR_RX))==high) {
        if(unsigned(micros()-start)>limit) return 0;
    }
    return unsigned(micros()-start);
}
bool nearUs(unsigned measured, unsigned nominal) {
    return measured>=nominal-200 && measured<=nominal+200;
}
bool readNec(unsigned &code) {
    const unsigned start=millis();
    while(digitalRead(pins::IR_RX)) {
        if(!Serial || unsigned(millis()-start)>=3000) return false;
        delay(1);
    }
    // Allow an extra millisecond for the initial polling interval.
    const unsigned lead=irPulse(false,9200);
    if(lead<7800 || lead>9200 || !nearUs(irPulse(true,4700),4500)) return false;
    unsigned bits=0;
    for(unsigned i=0;i<32;++i) {
        if(!nearUs(irPulse(false,760),560)) return false;
        const unsigned space=irPulse(true,1890);
        if(nearUs(space,1690)) bits|=1u<<i;
        else if(!nearUs(space,560)) return false;
    }
    if(!nearUs(irPulse(false,760),560)) return false;
    // Standard NEC only. Require inverse bytes for both address and command.
    if(((bits^(bits>>8))&0x00ff00ffu)!=0x00ff00ffu) return false;
    code=bits;
    return true;
}
void run(const char *cmd) {
    if(!safe) { Serial.println("FAIL inactive GPIO setup"); return; }
    if(!strcmp(cmd,"id")) return diagnostic::identify("test-jaeger","ESP32-S3",8u<<20,"DEV-JAEGER-");
    if(!strcmp(cmd,"safe")) Serial.println("Inactive levels requested, dock voltage and outputs unverified");
    else if(!strcmp(cmd,"keys")) testKeys();
    else if(!strcmp(cmd,"batt")) {
        // PIN_CHECK §ADC limits: 200k/100k switched divider at ATTEN2.
        analogSetPinAttenuation(pins::VBAT_ADC,ADC_6db);
        const unsigned mv=analogReadMilliVolts(pins::VBAT_ADC);
        if(!mv || mv>1600) { Serial.printf("FAIL battery ADC range adc_mV=%u\n",mv); return; }
        Serial.printf("adc_mV=%u estimated_cell_mV=%u\n",mv,3*mv);
    } else if(!strcmp(cmd,"seat")) {
        // Active-low Hall is only a proximity hint. Never power on this diagnostic.
        pinMode(pins::DOCK_SEAT,INPUT);
        if(digitalRead(pins::DOCK_SEAT)) { Serial.println("empty (high)"); return; }
        Serial.println("magnet near (low), unverified, dock off");
    } else if(!strcmp(cmd,"ir-rx")) {
        unsigned code=0;
        if(readNec(code)) Serial.printf("NEC address=0x%02X command=0x%02X\n",code&255,(code>>16)&255);
        else Serial.println("FAIL ir-rx timeout or invalid NEC frame");
    } else if(!strcmp(cmd,"screen") || !strcmp(cmd,"light"))
        Serial.println("FAIL blocked: J2 and screen voltage pending");
    else if(!strcmp(cmd,"beep") || !strcmp(cmd,"radio-id") || !strcmp(cmd,"radio-rx") ||
            !strcmp(cmd,"ir-loop") || !strcmp(cmd,"dock") ||
            !strcmp(cmd,"id-write") || !strcmp(cmd,"id-read"))
        Serial.println("FAIL blocked: board review pending");
    else Serial.println("FAIL unknown");
}
}
void setup() {
    safe=holdInactive();
    delay(3000);
    Serial.begin(115200);
    if(!safe) return;
    for(auto pin:keys) pinMode(pin,INPUT_PULLUP);
    pinMode(pins::IR_RX,INPUT);
}
void loop() {
    delay(2);
    diagnostic::poll(run);
}
