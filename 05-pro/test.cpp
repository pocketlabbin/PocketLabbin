#include "pro.hpp"
using namespace pro;
static Ui ui;
static char line[513];
extern "C" {
    void boot(int b,int d){ ui.boot(b,d); }
    int page(){ return int(ui.page); }
    int key(int k){ return int(ui.key(Key(k))); }
    unsigned background(){ return ui.background(); }
    const char *body(){ return ui.body(); }
    const char *csv(){ return simulation::csv; }
    char *buffer(){ return line; }
    const char *identify(unsigned n){ return simulation::identify(line,n); }
}
#include "../shared/adapter.hpp"
