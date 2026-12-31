#include "lite.hpp"

using namespace lite;
static const char request[]=R"({"protocol":"proto_v1","op":"identify"})";
static const char reply[]=R"({"protocol":"proto_v1","op":"identify","edition":"LITE","serial":"SIM-LITE-001","firmware":"0.1.0-dev","chip":"ESP32-S3","slot":"ota_1"})";
static UI ui;
static char line[513];
extern "C" {
char *buffer(){return line;}
const char *identify(unsigned n){
    if(!n || n>512 || line[n-1]!='\n') return nullptr;
    --n;
    if(n && line[n-1]=='\r') --n;
    if(n!=sizeof(request)-1) return nullptr;
    for(unsigned i=0;i<n;++i) if(line[i]!=request[i])return nullptr;
    return reply;
}
void boot(bool back){ui.boot(back);}
void move(bool forward){ui.move(forward);}
void help(bool enable){ui.help=enable;}
void dock(int kind,unsigned version,unsigned flags,bool powered,bool radio,bool mounted){
   ui.dock({Device(kind),version,flags,powered,radio,mounted});
}
unsigned ticket(){return ui.session;}
unsigned caps(){return ui.caps;}
unsigned count(){return ui.count();}
bool read(unsigned t,unsigned n){return ui.acceptRead(t,n);}
const char* row(unsigned i){return ui.row(i);}
}
#include "../shared/adapter.hpp"
