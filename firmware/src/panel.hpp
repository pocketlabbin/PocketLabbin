#pragma once
#include "reel.hpp"
#include "activity.hpp"
namespace colour {
struct Quick {
    bool visible=false;
    int row=0;
    unsigned editedAt=0;
    unsigned char volume=2;
    bool lights=false,bluetooth=false;
    Reel reel;
    const char *name(int i) const {
        constexpr const char *names[]={"Brightness","Volume","Key lights","Wi-Fi","Bluetooth","Power saving"};
        return names[i];
    }
    const char *value(int i,const unsigned char *choices,bool wifi) const {
        constexpr const char *vol[]={"Mute","25%","50%","75%","100%"};
        if(!i)return settings[1].values[choices[1]];
        if(i==1)return vol[volume];
        return (i==2?lights:i==3?wifi:i==4?bluetooth:bool(choices[6]))?"On":"Off";
    }
    void open(unsigned now) {visible=true;row=0;editedAt=now;reel.reset();}
    void key(Key k,unsigned now,unsigned char *choices,bool &wifi) {
        if(k==Key::Back){visible=false;return;}
        if(k==Key::Down || k==Key::Up) {
            int step=k==Key::Down?1:-1;
            row=(row+step+6)%6;
            reel.move(step,6,now,choices[3]||choices[6]);
            return;
        }
        if(k==Key::Centre) k=Key::Ok;
        int step=k==Key::Left?-1:1;
        editedAt=now;
        switch(row){
            case 0: choices[1]=(choices[1]+4+step)%4;break;
            case 1: if(volume+step>=0 && volume+step<=4)volume+=step;break;
            case 2: lights=!lights;break;
            case 3: wifi=!wifi;break;
            case 4: bluetooth=!bluetooth;break;
            case 5: choices[6]^=1;reel.reset();break;
        }
    }
    void draw(Canvas c,Palette p,unsigned now,const unsigned char *choices,bool wifi) {
        c.box(0,0,width,height,p.paper);
        c.text(8,6,"QUICK SETTINGS",p.ink);c.text(166,6,"SIMULATED",p.muted);
        c.box(8,17,224,1,p.rule);c.box(8,115,224,1,p.rule);
        reel.tick(now);
        reel.rows(c,row,6,p.muted,[&](Canvas clip,int i,int y,bool active){
            Pixel ink=active?p.ink:p.muted;
            clip.text(18,y,name(i),ink,2);
            auto v=value(i,choices,wifi);
            clip.text(230-measure(v),y+3,v,ink);
            if(i<2){
                int n=i?volume:1+(choices[1]+1)%4;
                for(int j=0;j<4;j++)clip.box(151+j*11,y+4-j,8,6+j,j<n?ink:p.rule);
            }
        });
        c.text(8,121,"OK Change    Back Close",p.ink);
        if(row==1) {
            icon(c,185,117,Icon::Tone,p.ink);
            int arcs=choices[3]||choices[6]||now-editedAt>=180?3:1+int((now-editedAt)/60);
            for(int j=0;j<arcs;j++){
                int x=204+5*j;
                c.box(x,123-j,1,4+2*j,p.ink);
                c.box(x-1,122-j,1,1,p.ink);c.box(x-1,127+j,1,1,p.ink);
            }
            if(!volume)for(int i=0;i<14;i++)c.box(199+i,131-i,2,1,crimson);
        }
    }
};
}
