#pragma once
#include "catalog.hpp"
#include "pixels.hpp"
#include "reel.hpp"

namespace colour {
enum class Key { Up, Down, Ok, Back, Centre, Left, Right, Help };
constexpr Item titles[]={
    {"Pocket Orchard","Move left or right","Catch fruit, skip rocks"},
    {"Beacon Trail","Light all 3 dots","Find the way out"},
    {"Echo Steps","Watch the arrows","Repeat in order"}
};
constexpr const char *maze[]={
    "........#.....A",
    ".###.##.#.###..",
    ".#...#..#...#..",
    ".#.###.B..#.#.#",
    "...#...##.#...#",
    ".###.#....###..",
    "C....#.##.....E"
};
constexpr const char *pauseItems[]={"Resume","Restart","Exit"};
constexpr Key arrows[]={Key::Up,Key::Right,Key::Down,Key::Left};
enum class Phase { Setup, Play, Pause, Result };
struct Game {
    Reel menu;
    bool instant=false;
    Phase phase=Phase::Setup;
    bool slow=false, help=false, won=false;
    unsigned id=0,last=0,age=0,option=0,seed=0;
    int x=0,y=0,score=0;
    unsigned drops=0,lit=0,moves=0,round=1,step=0;
    void start(unsigned which,unsigned now,bool easy,unsigned initial) {
        id=which; last=now; slow=easy; seed=initial;
        age=option=drops=lit=moves=step=0;
        x=id==0?3:0; y=score=0; round=1;
        won=help=false; phase=Phase::Play;
    }
    unsigned pattern(unsigned i) const {
        unsigned z=seed+0x9e3779b9u*(i+1);
        z=(z^(z>>16))*0x7feb352du;
        return z^(z>>15);
    }
    int lane() const { return pattern(drops)%7; }
    bool stone() const { return (pattern(drops)>>8)%4==0; }
    unsigned fall() const { return slow?2100:1300; }
    unsigned beat() const { return slow?1250:760; }
    bool watching() const { return age<round*beat(); }
    unsigned arrow(unsigned i) const { return pattern(i)%4; }
    void pause() {
        if(phase==Phase::Play) { menu.reset(); phase=Phase::Pause; option=0; help=false; }
    }
    void tick(unsigned now) {
        menu.tick(now);
        unsigned dt=now-last; last=now;
        if(help || phase!=Phase::Play) return;
        // Clamp a long suspension to one whole round. Slow Orchard lasts
        // 63 seconds, so a one-minute cap would miss the end of the game.
        const unsigned maxRound=id==0?30*fall():60000;
        if(dt>maxRound) dt=maxRound;
        if(id==0) {
            age+=dt;
            while(age>=fall()) {
                age-=fall();
                if(x==lane()) score+=stone()?-1:1;
                if(++drops==30) { phase=Phase::Result; break; }
            }
        } else if(id==1) {
            if(!slow && (age+=dt)>=60000) phase=Phase::Result;
        } else if(watching()) age+=dt;
    }
    // False requests return to the game list.
    bool input(Key key,unsigned now) {
        tick(now);
        if(key==Key::Help) { help=!help; return true; }
        if(help) { help=false; return true; }
        if(phase==Phase::Setup) {
            if(key==Key::Back) return false;
            if(key==Key::Left || key==Key::Right) slow=!slow;
            if(key==Key::Ok) start(id,now,slow,now);
            return true;
        }
        if(phase==Phase::Result) {
            if(key==Key::Back) return false;
            if(key==Key::Ok) start(id,now,slow,now);
            return true;
        }
        if(phase==Phase::Pause) {
            if(key==Key::Down || key==Key::Up) {
                int delta=key==Key::Down?1:-1;
                option=(int(option)+3+delta)%3;
                menu.move(delta,3,now,instant);
            }
            if(key==Key::Ok || key==Key::Back) {
                if(key==Key::Ok && option==2) return false;
                if(key==Key::Ok && option==1) start(id,now,slow,seed);
                phase=Phase::Play;
            }
            return true;
        }
        if(key==Key::Back) { pause(); return true; }
        if(key==Key::Ok) return true;
        int nx=x+(key==Key::Right)-(key==Key::Left);
        int ny=y+(key==Key::Down)-(key==Key::Up);
        if(id==0) {
            if(nx>=0 && nx<7) x=nx;
        } else if(id==1) {
            if(nx<0 || ny<0 || nx>=15 || ny>=7 || maze[ny][nx]=='#') return true;
            char cell=maze[ny][nx];
            if(cell=='E' && lit!=7) return true;
            x=nx; y=ny; ++moves;
            if(cell>='A' && cell<='C') lit|=1u<<(cell-'A');
            if(cell=='E') { won=true; phase=Phase::Result; }
        } else if(!watching()) {
            if(key!=arrows[arrow(step)]) phase=Phase::Result;
            else if(++step==round) {
                ++score;
                if(round==12) { won=true; phase=Phase::Result; }
                else { ++round; step=age=0; }
            }
        }
        return true;
    }
    const char *caption() const {
        if(help) return "Instructions";
        if(phase==Phase::Setup) return slow?(id==1?"Untimed":"Slow"):(id==1?"60 seconds":"Standard");
        if(phase==Phase::Pause) return pauseItems[option];
        if(phase==Phase::Result) return won?"Complete":id==1?"Time up":"Round over";
        return id==0?"Catch fruit":id==1?"Find beacons":watching()?"Watch":"Repeat";
    }
    static void number(Canvas &c,int x,int y,int n,Pixel ink,int scale=1) {
        char s[13]{}; int i=12;
        unsigned v=n<0?unsigned(-n):unsigned(n);
        do { s[--i]=char('0'+v%10); v/=10; } while(v);
        if(n<0) s[--i]='-';
        c.text(x,y,s+i,ink,scale);
    }
    void draw(Canvas &c,Palette p) const {
        const auto &title=titles[id];
        c.text(8,6,title.title,p.ink);
        c.box(8,18,224,1,p.rule);
        c.box(8,115,224,1,p.rule);
        auto centre=[&](int y,const char *s,Pixel ink,int scale=2){
            c.text((width-measure(s,scale))/2,y,s,ink,scale);
        };
        if(help || phase==Phase::Setup) {
            centre(30,title.first,p.ink);
            centre(53,title.second,p.ink);
            capsule(c,46,80,148,28,10,lemon);
            centre(84,caption(),navy);
            if(!help) {chevron(c,56,94,-1,navy);chevron(c,182,94,1,navy);}
            centre(122,help?"OK / Back   Close":"Left / Right   Speed      OK   Start",p.muted,1);
        } else if(phase==Phase::Pause) {
            c.text(183,6,"PAUSED",p.muted);
            menu.rows(c,option,3,p.muted,[&](Canvas clip,int i,int y,bool active){
                clip.text(24,y,pauseItems[i],active?p.ink:p.muted,2);
            });
            centre(122,"Up / Down   Select      OK   Confirm",p.muted,1);
        } else if(phase==Phase::Result) {
            capsule(c,20,26,200,33,12,mint);
            centre(32,caption(),navy);
            c.text(54,72,id==1?"Moves":"Score",p.muted,2);
            number(c,121,72,id==1?int(moves):score,p.ink,2);
            centre(122,"OK   Play again      Back   Games",p.muted,1);
        } else {
            c.text(8,122,"Back to pause",p.muted);
            c.text(154,122,"Arrows to play",p.muted);
            if(id==0) {
                c.text(117,6,"Score",p.muted); number(c,122+measure("Score"),6,score,p.ink);
                number(c,drops<9?202:195,6,drops+1,p.ink); c.text(213,6,"/30",p.muted);
                for(int i=0;i<7;i++) {
                    int a=24+i*32;
                    for(int j=26;j<96;j+=10)c.box(a,j,1,2,p.rule);
                    c.box(a-10,109,21,1,p.muted);
                }
                int a=24+lane()*32,b=30+age*60/fall();
                if(stone()) {
                    for(int j=-6;j<=6;j++) {
                        int r=7-(j<0?-j:j)/2;
                        c.box(a-r,b+j,2*r,1,p.muted);
                        c.box(a+j/2-2,b+j,2,1,p.paper);
                    }
                } else {
                    c.box(a-6,b-4,13,10,crimson); c.box(a-4,b-6,9,14,crimson);
                    c.box(a-1,b-9,2,5,p.ink); c.box(a+1,b-9,4,2,p.ink);
                    c.box(a-4,b-3,2,4,65535);
                }
                int bx=24+x*32;
                c.box(bx-14,97,29,3,p.ink); c.box(bx-11,100,23,7,p.ink);
                for(int j=-8;j<=8;j+=4)c.box(bx+j,101,1,5,p.paper);
            } else if(id==1) {
                c.text(97,6,"Moves",p.muted); number(c,102+measure("Moves"),6,moves,p.ink);
                if(slow)c.text(186,6,"Untimed",p.muted);
                else { number(c,202,6,60-age/1000,p.ink); c.text(219,6,"s",p.muted); }
                for(int j=0;j<7;j++) for(int i=0;i<15;i++) {
                    int a=24+13*i,b=22+13*j;
                    char tile=maze[j][i];
                    if(tile=='#') c.box(a,b,12,12,p.muted);
                    else if(tile=='E') c.text(a+3,b+2,lit==7?">":"E",p.ink);
                    else if(tile!='.') {
                        c.box(a+1,b+1,10,10,crimson);
                        if(!(lit&(1u<<(tile-'A')))) c.box(a+3,b+3,6,6,p.paper);
                    }
                }
                int a=29+13*x,b=27+13*y;
                for(int i=-5;i<=5;i++) {
                    int w=5-(i<0?-i:i); c.box(a-w,b+i,2*w+1,1,p.ink);
                }
            } else {
                c.text(170,6,"Round",p.muted); number(c,211,6,round,p.ink);
                centre(27,caption(),p.ink);
                unsigned pos=watching()?age/beat():step;
                for(unsigned i=0;i<round;i++)c.box(120-round*7+i*14,102,11,3,i<pos?p.ink:i==pos?crimson:p.rule);
                for(unsigned d=0;d<4;d++) {
                    bool active=watching() && d==arrow(pos) && age%beat()<beat()*3/4;
                    int x0=48+48*d;
                    if(active)capsule(c,x0-19,50,38,38,10,crimson);
                    for(int j=-11;j<=11;j++) {
                        int w=j<-1?j+11:2;
                        for(int i=-w;i<=w;i++)
                            c.box(x0+(d%2?-j:i)*(d>=2?-1:1),69+(d%2?i:j)*(d>=2?-1:1),1,1,active?65535:p.ink);
                    }
                }
            }
        }
    }
};
}
