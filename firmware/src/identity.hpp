#pragma once
#include <esp_efuse.h>
#include <esp_mac.h>
#include "unit_code.hpp"

// Preserve the development serial across the default and diagnostic images.
// Read only the factory address. No Wi-Fi/BLE initialization or eFuse writes.
template<unsigned N>
bool readSerial(char (&serial)[32], const char (&prefix)[N]) {
    static_assert(N+12<=sizeof(serial), "serial prefix too long");
    unsigned char mac[6]{};
    if(esp_efuse_mac_get_default(mac)!=ESP_OK) return false;
    unsigned pos=0;
    while(pos<N-1) { serial[pos]=prefix[pos]; ++pos; }
    constexpr auto hex="0123456789ABCDEF";
    for(auto byte:mac) {
        serial[pos++]=hex[byte>>4];
        serial[pos++]=hex[byte&15];
    }
    serial[pos]=0;
    return true;
}

// The Jaeger serial number lives in the first eight bytes of eFuse BLOCK3: the
// number, then its complement, four bytes each, low byte first. eFuses survive factory
// reset, updates and a full flash erase. The factory writes them once, before
// shipping; this firmware only reads. Returns 0 when not yet written.
inline unsigned readUnit() {
    unsigned char b[8]{};
    if(esp_efuse_read_block(EFUSE_BLK3,b,0,64)!=ESP_OK) return 0;
    unsigned n=0, check=0;
    for(unsigned i=0;i<4;i++) { n|=unsigned(b[i])<<(8*i); check|=unsigned(b[4+i])<<(8*i); }
    return (n^check)==0xffffffffu ? n : 0;
}
