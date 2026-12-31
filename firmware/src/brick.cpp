#include "diagnostic.hpp"
#include "brick_side.hpp"

// Build-only entry for the test images. No active UART.
extern "C" unsigned jaeger_brick_receive(brickside::Responder &brick,unsigned now,safety::Byte byte,
        safety::Byte *reply,unsigned capacity) {
    return brick.receive(now,byte,reply,capacity);
}

#if !defined(CONFIG_IDF_TARGET_ESP32C3) || defined(TEST_JOY) == defined(TEST_RFID)
#error Select one C3 brick
#endif

namespace {
#ifdef TEST_JOY
constexpr auto board="test-joy", probe="stick";
constexpr char prefix[]="DEV-JOY-";
#else
constexpr auto board="test-rfid", probe="card";
constexpr char prefix[]="DEV-RFID-";
#endif
void run(const char *cmd) {
    if(!strcmp(cmd,"id")) diagnostic::identify(board,"ESP32-C3",4u<<20,prefix);
    else if(!strcmp(cmd,"safe")) Serial.println("GPIO untouched, dock levels unverified");
    else if(!strcmp(cmd,probe) || !strcmp(cmd,"id-write") || !strcmp(cmd,"id-read"))
        Serial.println("FAIL blocked: brick schematic and ID review pending");
    else Serial.println("FAIL unknown");
}
}
void setup() {
    delay(3000);
    Serial.begin(115200);
}
void loop() {
    delay(2);
    diagnostic::poll(run);
}
