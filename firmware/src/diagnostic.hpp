#pragma once
#include <Arduino.h>
#include <esp_system.h>
#include "identity.hpp"

#if !ARDUINO_USB_MODE || !ARDUINO_USB_CDC_ON_BOOT
#error Diagnostics require native USB serial
#endif

namespace diagnostic {
template<unsigned N>
void identify(const char *board, const char *chip, unsigned expected, const char (&prefix)[N]) {
    char serial[32];
    if(!readSerial(serial,prefix)) { Serial.println("FAIL unavailable identity"); return; }
    const unsigned flash=ESP.getFlashChipSize(), ram=ESP.getPsramSize();
    const bool match=!strcmp(ESP.getChipModel(),chip) && flash==expected && ram==0;
    Serial.printf("%s %s serial=%s chip=%s flash_bytes=%u psram_bytes=%u reset_reason=%u\n",
        match?"PASS":"FAIL",board,serial,ESP.getChipModel(),flash,ram,unsigned(esp_reset_reason()));
}

// Reject the entire line after any bad byte, including embedded NUL or CR.
inline void poll(void (*run)(const char *)) {
    static char line[24];
    static unsigned used=0;
    static bool bad=false, cr=false;
    if(!Serial) { used=0; bad=cr=false; return; }
    for(unsigned i=0; i<64 && Serial.available(); ++i) {
        const int c=Serial.read();
        if(c<0) break;
        if(c=='\n') {
            line[used]=0;
            if(bad || !used) Serial.println("FAIL malformed");
            else run(line);
            used=0; bad=cr=false;
            return;
        }
        if(cr) bad=true;
        if(c=='\r') cr=true;
        else if(((c>='a' && c<='z') || c=='-') && used<sizeof(line)-1)
            line[used++]=char(c);
        else bad=true;
    }
}
}
