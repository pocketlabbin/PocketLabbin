#pragma once
#define ARDUINO_USB_MODE 1
#define ARDUINO_USB_CDC_ON_BOOT 1
extern "C" {
int available(), read(), serialConnected(), digitalRead(unsigned);
unsigned millis(), micros(), analogReadMilliVolts(unsigned);
void delay(unsigned), pinMode(unsigned,unsigned), analogSetPinAttenuation(unsigned,unsigned);
void numeric(unsigned); void emitText(const char*), begin(unsigned);
unsigned flash(), psram();
}
constexpr unsigned INPUT=1,INPUT_PULLUP=5,ADC_0db=0,ADC_6db=2;
int strcmp(const char *a,const char *b) {
    while(*a && *a==*b) { ++a; ++b; }
    return *a-*b;
}
struct {
    void begin(unsigned n) { ::begin(n); }
    operator bool() const { return serialConnected(); }
    int available() { return ::available(); }
    int read() { return ::read(); }
    void println(const char *s) { emitText(s); }
    void print(const char *s) { emitText(s); }
    void write(char c) { numeric(c); }
    template<class... Args> void printf(const char*,Args... args) { (log(args),...); }
    void log(const char *s) { emitText(s); }
    void log(unsigned n) { numeric(n); }
} Serial;
struct {
    unsigned getFlashChipSize() { return flash(); }
    unsigned getPsramSize() { return ::psram(); }
    unsigned getFreeHeap() { return 180000; }
    const char *getChipModel() {
#ifdef CONFIG_IDF_TARGET_ESP32S3
        return "ESP32-S3";
#else
        return "ESP32-C3";
#endif
    }
} ESP;
