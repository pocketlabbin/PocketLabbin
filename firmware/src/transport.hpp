#pragma once
#include "console.hpp"

namespace pocket {
// Two independent, ordered byte streams. Each complete request emits at most
// one line. The sink must synchronously consume each slice before returning.
enum class Link { Usb, Ble };
using Sink=void (*)(const char *,unsigned);
constexpr unsigned frameMs=1000;

template<Link link, Sink sink>
class Endpoint {
    static constexpr unsigned chunk=link==Link::Usb?64:20;
    static void emit(const char *line) {
        unsigned n=0;
        while(line[n]) {
            if(++n==chunk) { sink(line,n); line+=n; n=0; }
        }
        if(n) sink(line,n);
        sink("\n",1);
    }
    safety::Controller &controller;
    Console parser;
    bool partial=false, drain=false;
    unsigned began=0;
    void reject(const char *reason) {
        parser.reset();
        partial=false;
        drain=true;
        emit(reason);
    }
public:
    explicit Endpoint(safety::Controller &source) : controller(source), parser(emit,&source) {}
    void disconnect() {
        parser.reset();
        partial=drain=false;
    }
    void tick(unsigned now) {
        controller.tick(now);
        parser.tick(now);
        if(partial && now-began>=frameMs) reject(R"({"error":"timeout"})");
    }
    void push(unsigned now,const char *data,unsigned size,const Metrics &metrics) {
        tick(now);
        if(!size) return;
        if(!data || size>chunk) {
            if(!drain) reject(R"({"error":"invalid_frame"})");
            return;
        }
        for(unsigned i=0;i<size;i++) {
            char c=data[i];
            if(drain) {
                if(c=='\n') drain=false;
                continue;
            }
            if(!partial) began=now;
            partial=c!='\n';
            parser.receive(c,metrics);
        }
    }
};
}
