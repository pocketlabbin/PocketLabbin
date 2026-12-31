#include "shell.hpp"
#include "dock_link.hpp"

// The firmware adapter renders into caller-owned RGB565 memory. No display
// init, key scanning, persistence or external outputs in the preview build.
namespace colour {
void draw(Shell &ui,Pixel *frame,unsigned now) { ui.render(frame,now); }
}

#if defined(ARDUINO_ARCH_ESP32)
// Stable link roots for the UI. The diagnostic console does not call these.
extern "C" void jaeger_dock_tick(docklink::Dock &dock,unsigned now) {
    dock.tick(now);
}
extern "C" void jaeger_dock_receive(docklink::Dock &dock,unsigned now,safety::Byte byte) {
    dock.receive(now,byte);
}
extern "C" void jaeger_ui_device(colour::Shell &ui,const char *code,const char *mac) {
    ui.device(code,mac);
}
extern "C" void jaeger_ui_frame(colour::Shell &ui, colour::Pixel *pixels, unsigned now) {
    colour::draw(ui, pixels, now);
}
extern "C" void jaeger_ui_key(colour::Shell &ui, unsigned key, unsigned now) {
    if (key <= 7) ui.key(colour::Key(key), now);
}
extern "C" void jaeger_ui_sync(colour::Shell &ui, safety::Controller &source,
                              unsigned now, stick::Fit fit) {
    ui.ready(source, now, fit);
}
// First prototypes omit the charge path. A USB event cannot mean charging.
extern "C" void jaeger_ui_power(colour::Shell &ui,unsigned level,bool cable,unsigned now) {
    ui.powerEvent(level,cable?colour::Notice::NoCharger:colour::Notice::None,now);
}
extern "C" void jaeger_ui_quick(colour::Shell &ui,unsigned now) {
    ui.shortcuts(now);
}
extern "C" void jaeger_ui_system(colour::Shell &ui,unsigned view,unsigned now,unsigned progress) {
    if(view<unsigned(colour::View::Count)) ui.showSystem(colour::View(view),now,progress);
}
extern "C" bool jaeger_ui_app(colour::Shell &ui,unsigned index,unsigned now) {
    return ui.launch(index,now);
}
extern "C" void jaeger_ui_boot(colour::Shell &ui, unsigned now, bool dev, bool warning) {
    ui.reset(now, dev, warning);
}
#endif
