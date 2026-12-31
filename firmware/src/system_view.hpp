#pragma once
#include "panel.hpp"
namespace colour {
enum class View { Closed, Welcome, Clock, Dim, Sleep, Locked, About, Help, History,
    Connected, Disconnected, Saved, Copied, Failed, Full, Heat, Ready, Update, Done,
    Rollback, Recovery, Shutdown, Restart, Off, Find, Missing, Count };
struct SystemView {
    View view=View::Closed;
    unsigned since=0,progress=0;
    int row=0,entries=0;
    const char *attached=nullptr;
    int toolCount() const { return attached?7:6; }
    const char *toolName(int i) const {return i==6?attached:apps[i].title;}
    const char *history[6]{};
    Reel scroll;
    static const char *title(View v) {
        constexpr const char *names[]={"","Welcome","Clock","Dimmed","Asleep","Keys locked",
            "About","Controls","Notifications","Connected","Disconnected","Saved","Copied",
            "Action failed","Storage full","Too hot","Update ready","Updating","Update done",
            "Rolled back","Restarted safely","Shutting down","Restarting","Power off","Find a tool","Brick missing"};
        static_assert(count(names)==int(View::Count));
        return names[int(v)];
    }
    bool visible() const {return view!=View::Closed;}
    void remember(const char *s) {
        if(entries && history[0]==s)return;
        if(entries<6)++entries;
        for(int i=entries-1;i>0;i--)history[i]=history[i-1];
        history[0]=s;
    }
    void open(View v,unsigned now,unsigned value=0) {
        if(v>=View::Count)return;
        if(v>=View::Connected && v<=View::Recovery && v!=View::Update)remember(title(v));
        view=v;since=now;progress=value>100?100:value;row=0;scroll.reset();
    }
    const char *line() const {
        switch(view){
        case View::Welcome:return "OK opens a tool";
        case View::Locked:return "Centre unlocks";
        case View::Help:return "Arrows move";
        case View::About:return brand;
        case View::History:return entries?history[row]:"No notices yet";
        case View::Ready:return "Review before install";
        case View::Update:return "Do not unplug";
        case View::Done:return "Version verified";
        case View::Rollback:return "Previous version";
        case View::Recovery:return "Check your setup";
        case View::Heat:return "Stop using device";
        case View::Full:return "Free some space";
        case View::Failed:return "Nothing changed";
        case View::Shutdown:case View::Restart:return "Closing tools";
        case View::Find:return toolName(row);
        case View::Missing:return "Check the dock";
        case View::Sleep:case View::Dim:case View::Clock:return "Any key to wake";
        case View::Off:return "Use Restart";
        default:return "Preview only";
        }
    }
    const char *hint() const {
        if(view==View::Locked)return "Centre unlocks";
        if(view==View::Find)return "OK Open    Back Close";
        if(view==View::Welcome || view==View::Help)return "Back returns    OK opens";
        if(view==View::Off || view==View::Shutdown || view==View::Restart)return "";
        if(view==View::History && entries>1)return "Up / Down    Back Close";
        return "OK / Back Close";
    }
    int input(Key k,unsigned now,bool still) {
        if(view==View::Off || view==View::Restart || view==View::Shutdown)return -1;
        if(view==View::Locked && k!=Key::Centre)return -1;
        bool find=view==View::Find;
        if((find || (view==View::History && entries)) && (k==Key::Up || k==Key::Down)) {
            int step=k==Key::Up?-1:1,n=find?toolCount():entries;
            row=(row+step+n)%n;scroll.move(step,n,now,still);return -1;
        }
        view=View::Closed;
        return find && k==Key::Ok?row:-1;
    }
    void draw(Canvas c,Palette p,unsigned now,bool still,unsigned minutes) {
        c.box(0,0,width,height,view==View::Sleep||view==View::Dim?dark.paper:p.paper);
        if(view==View::Sleep)return;
        if(view==View::Dim)p=dark;
        auto center=[&](int y,const char *s,int size,Pixel col){c.text((240-measure(s,size))/2,y,s,col,size);};
        center(6,"SYSTEM PREVIEW",1,p.muted);
        c.box(8,17,224,1,p.rule);c.box(8,115,224,1,p.rule);
        if(view==View::Find || (view==View::History && entries)) {
            bool find=view==View::Find;
            c.box(0,0,240,16,p.paper);center(6,title(view),1,p.muted);
            scroll.tick(now);
            scroll.rows(c,row,find?toolCount():entries,p.muted,[&](Canvas clip,int i,int y,bool active){
                auto s=find?toolName(i):history[i];
                clip.text(18,y,s,active?p.ink:p.muted,2);
            });
        } else {
            unsigned age=now-since;
            int lift=still||age>=180?0:int((180-age)*(180-age)/4050);
            if(view==View::Clock||view==View::Dim) {
                char time[]="00:00";time[0]+=minutes/600;time[1]+=minutes/60%10;
                time[3]+=minutes%60/10;time[4]+=minutes%10;
                center(31,time,4,view==View::Dim?p.muted:p.ink);
            } else {
                center(28+lift,title(view),2,p.ink);
                if(view==View::Update){
                    char value[]="000%";value[0]+=progress/100;value[1]+=progress/10%10;value[2]+=progress%10;
                    center(55,value+(progress<100)+(progress<10),1,p.ink);
                    // Ring ticks use the supplied percentage, never the clock.
                    constexpr int xy[][2]={{0,-13},{4,-12},{8,-10},{10,-8},{12,-4},{13,0},
                        {12,4},{10,8},{8,10},{4,12},{0,13},{-4,12},{-8,10},{-10,8},{-12,4},
                        {-13,0},{-12,-4},{-10,-8},{-8,-10},{-4,-12}};
                    for(unsigned i=0;i<20;i++)
                        c.box(83+xy[i][0],58+xy[i][1],3,3,progress>=(i+1)*5?crimson:p.rule);
                    c.box(146,57,50,4,p.rule);c.box(146,57,progress/2,4,p.ink);
                } else {
                    constexpr Icon symbols[]={Icon::Info,Icon::Talk,Icon::Clock,Icon::Moon,Icon::Moon,Icon::Lock,
                        Icon::Chip,Icon::Key,Icon::Log,Icon::Usb,Icon::Usb,Icon::Check,Icon::Log,Icon::Info,
                        Icon::Chip,Icon::Sun,Icon::Update,Icon::Update,Icon::Check,Icon::Reset,Icon::Check,
                        Icon::Moon,Icon::Reset,Icon::Moon,Icon::Search,Icon::Brick};
                    static_assert(count(symbols)==int(View::Count));
                    if(view==View::Connected || view==View::Disconnected)
                        activity(c,p,Activity::Cable,view==View::Connected?age:age<180?180-age:0,still,0,0,-43);
                    else badge(c,108,50+lift,symbols[int(view)],0);
                }
            }
            center(83,line(),measure(line(),2)>224?1:2,p.muted);
        }
        center(122,hint(),1,p.ink);
    }
};
}
