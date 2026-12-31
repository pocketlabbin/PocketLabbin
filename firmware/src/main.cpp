#include "console.hpp"
#include <Arduino.h>
#include "inactive.hpp"
#include "identity.hpp"
#include <esp_ota_ops.h>

#if !defined(CONFIG_IDF_TARGET_ESP32S3) || !ARDUINO_USB_MODE || !ARDUINO_USB_CDC_ON_BOOT
#error Development build requires an ESP32-S3 hardware USB serial console.
#endif

namespace {
void emit(const char *line) {
    Serial.print(line);
    Serial.write('\n');
}
pocket::Console console(emit);
pocket::Metrics device{};
char serial[32];
bool ready=false, connected=false, greeted=false;
unsigned long connectedAt=0;
}

void setup() {
    const bool safe=holdInactive();
    delay(3000);
    Serial.begin(115200);
    if(!safe) return;
    if(!readSerial(serial,"DEV-JAEGER-")) return;
    const esp_partition_t *active=esp_ota_get_running_partition();
    if(!active || (active->subtype!=ESP_PARTITION_SUBTYPE_APP_OTA_0 &&
                   active->subtype!=ESP_PARTITION_SUBTYPE_APP_OTA_1)) return;
    device={ESP.getFlashChipSize(),ESP.getPsramSize(),0,
            active->subtype==ESP_PARTITION_SUBTYPE_APP_OTA_0 ? "ota_0" : "ota_1",serial,readUnit()};
    ready=true;
}

void loop() {
    delay(2);
    console.tick(millis());
    if(!Serial) {
        if(connected) console.reset();
        connected=greeted=false;
        return;
    }
    if(!connected) { connected=true; connectedAt=millis(); }
    if(!greeted) {
        if(millis()-connectedAt<350) return;
        greeted=true;
        if(!ready) { emit(R"({"error":"unavailable_identity"})"); return; }
        device.heap=ESP.getFreeHeap();
        console.dump(device);
    }
    if(!ready) return;
    for(unsigned count=0; count<128 && Serial.available(); ++count) {
        int c=Serial.read();
        if(c<0) break;
        if(c=='\n') device.heap=ESP.getFreeHeap();
        console.receive(char(c),device);
    }
}
