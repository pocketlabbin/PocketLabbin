#ifdef TEST_DEFAULT
#include "../src/main.cpp"
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
#include "../src/jaeger.cpp"
#else
#include "../src/brick.cpp"
#endif
extern "C" void start() { setup(); }
extern "C" void step() { loop(); }
