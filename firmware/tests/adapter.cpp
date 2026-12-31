#include "../src/console.hpp"

extern "C" void emit(const char *);
static pocket::Console testConsole(emit);
static pocket::Metrics stats{8388608,0,180000,"ota_0","DEV-JAEGER-123456789ABC"};
extern "C" {
void receive(int c) { testConsole.receive(char(c),stats); }
void reset() { testConsole.reset(); }
void tick(unsigned now) { testConsole.tick(now); }
void greet() { testConsole.dump(stats); }
}
