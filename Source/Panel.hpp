// SPDX-License-Identifier: MIT
#pragma once
#include "Scene.hpp"
#include "Controls.hpp"
#include <chrono>
#include <cctype>

namespace surco {
using Canvas=pm::ui::Canvas<1040,764>;

using pm::ui::Track;
using Clock=std::chrono::steady_clock;


constexpr Rect panic{874,18,146,36}, keyboard{20,689,1000,59};
constexpr Rect kit(int i) { return {282+97*i,18,91,36}; }
constexpr Rect control(int i) {
    return i<8 ? Rect{36+(i/4)*814,171+(i%4)*55,154,46} :
                 Rect{20+125*(i-8),415,125,111};
}
constexpr Rect pad(int n) { return n<16?Rect{127+n%8*112,544+n/8*44,107,38}:Rect{20+(n-16)*100,632,96,38}; }
constexpr Rect profileBox(int d) {return {28+d*814,121,170,36};}
constexpr Rect menuItem(int i) {return {249+(i/6)*276,131+(i%6)*42,268,36};}
constexpr int keyOff=128;
constexpr bool black(int note) {
    constexpr int mask=0b010101001010;
    return (mask>>(note%12))&1;
}
constexpr int keyWidth=34;
constexpr Rect pianoKey(int note, int shift) {
    int left=keyboard.x+shift;
    for (int j=0; j<note; ++j) if (!black(j)) left+=keyWidth;
    return black(note) ? Rect{left-12,keyboard.y,24,33} : Rect{left,keyboard.y,keyWidth-1,keyboard.h};
}
struct Flash {
    unsigned data=0;
    Clock::time_point start{};
    int stroke() const { return data&31; }
    int key() const { return (data>>5)&31; }
    double intensity(Clock::time_point now, double duration=.32) const {
        return data ? std::max(0.,1-std::chrono::duration<double>(now-start).count()/duration) : 0;
    }
};
class Panel {
    bool held[128]{};
    int initialY=0, initialX=0, initialShift=0, pianoNote=-1;
    double initialValue=0;
    int padRoll=-1;
    Clock::time_point pianoStart{};
    float startYaw=0,startPitch=0;
    bool rotating=false;
    void rebuild() { scene.update(pose); dirty=true; }
public:
    Scene scene;
    Patch values=defaults;
    art::Pose pose;
    Flash flash;
    unsigned motion=0;
    int drag=-1, shift=-16*keyWidth, hover=-1,menu=-1,choice=-1;
    bool dirty=true, scrolling=false;
    bool movingCamera() const { return rotating; }
    int options() const { return menu==0?int(std::size(profiles)):int(std::size(tools)); }
    float position(int x) const {
        if(!pose.threeD) return float(100*Track{256,784}.fraction(x));
        double z=pose.form==art::Form::Spring?32:pose.form==art::Form::Cane?34:54;
        double scale=pose.zoom*(pose.form==art::Form::Steel?.91:1.);
        double span=std::cos(pose.yaw);
        if(std::abs(span)<.2) span=std::copysign(.2,span);
        double u=((x-viewport.cx())/scale-z*std::sin(pose.yaw))/(312*span);
        return float(100*std::clamp(u+.5,0.,1.));
    }
    void updatePose() { appearance(pose,values);rebuild(); }
    Panel() { updatePose(); }
    void animate() {
        float x=motion?float(motion&4095)/4095:.42f;
        float level=float(motion>>12)/255;
        if(!pose.motion || (pose.position==x && pose.contact==level)) return;
        pose.position=x; pose.contact=level; rebuild();
    }
    bool wheel(int x,int y,double steps) {
        if(menu>=0) return true;
        if (keyboard.contains(x,y)) scroll(shift+int(keyWidth*steps));
        else if (pose.threeD && viewport.contains(x,y)) {
            pose.zoom=std::clamp(pose.zoom+float(.095*steps),.6f,1.8f);
            rebuild();
        } else return false;
        return true;
    }
    void feedback(unsigned i,float v) {
        if (i>=total) return;
        v=clean(i,v);
        if (i<count) {
            if (values[i]==v) return;
            values[i]=v;
            if (i==Model || i==Tool || i==Ridges || i==Angle) updatePose();
        } else {
            if(i==Gesture) {
                if(flash.data==unsigned(v)) return;
                flash={unsigned(v),Clock::now()};
            } else {
                if(motion==unsigned(v)) return;
                motion=unsigned(v);
                if(!pose.motion && drag!=Position) return;
            }
        }
        dirty=true;
    }
    int letter(unsigned key,bool press) {
        if (key>=128) return -1;
        key=unsigned(std::tolower(int(key)));
        if(menu>=0 && (key==27 || key==' ')) {menu=-1;dirty=true;}
        if(held[key]==press) return -1;
        held[key]=press;
        if(key==' ') return press?stop:-1;
        for(int i=0;i<pads;++i) if(unsigned(keys[i])==key) {
            int n=noteFor(i);
            return press?n:(isRoll(n)?keyOff+n:-1);
        }
        return -1;
    }
    template<class Send>
    void blur(Send send) {
        for(int i=0;i<pads;++i) if(isRoll(noteFor(i)) && held[int(keys[i])]) send(keyOff+noteFor(i));
        if(padRoll>=0) send(keyOff+padRoll);
        for(bool& k:held) k=false;
        drag=pianoNote=padRoll=menu=hover=-1;
        rotating=scrolling=false;dirty=true;
    }
    int surface(int x,int y) const {
        for (int i=0; i<pads; ++i) if (pad(i).contains(x,y)) return i;
        return -1;
    }
    int noteAt(int x,int y) const {
        if (!keyboard.contains(x,y)) return -1;
        for (bool dark : {true,false}) {
            int left=keyboard.x+shift;
            for (int n=0; n<128; ++n) {
                if (black(n)==dark && (dark ? Rect{left-12,keyboard.y,24,33}
                        : Rect{left,keyboard.y,keyWidth,keyboard.h}).contains(x,y)) return n;
                if (!black(n)) left+=keyWidth;
            }
        }
        return -1;
    }
    void scroll(int s) {
        shift=std::clamp(s,keyboard.w-75*keyWidth,0);
        dirty=true;
    }
    template<class Write>
    void move(int x,int y, Write write) {
        if(menu>=0) {
            int k=-1;
            for(int i=0;i<options();++i) if(menuItem(i).contains(x,y)) k=i;
            if(k!=choice) {choice=k; dirty=true;}
        } else if (rotating) {
            if (x!=initialX || y!=initialY || pose.yaw!=startYaw || pose.pitch!=startPitch) {
                pose.yaw=std::remainder(startYaw+.009f*(x-initialX),6.2831853f);
                pose.pitch=std::clamp(startPitch+.006f*(y-initialY),-.81f,1.06f);
                rebuild();
            }
        } else if (drag>=0) {
            if(drag==Position) {write(Position,position(x)); return;}
            auto s=specs[drag];
            auto r=control(drag);
            double v=drag<8 ? Track{r.x,r.x+r.w-1}.fraction(x) :
                std::clamp(initialValue+(initialY-y)*.006,0.,1.);
            write(drag,float(s.lo+(s.hi-s.lo)*v));
        } else if (pianoNote>=0) {
            if (scrolling || std::abs(x-initialX)>4) {
                scrolling=true;
                scroll(initialShift+x-initialX);
            }
        } else {
            int n=surface(x,y);
            if (keyboard.contains(x,y)) n=action(noteAt(x,y));
            if (n!=hover) { hover=n; dirty=true; }
        }
    }
    template<class Write>
    int down(int x,int y,bool right, Write write) {
        dirty=true;
        if (panic.contains(x,y)) {menu=-1;return stop;}
        if(menu>=0) {
            for(int i=0;i<options();++i)
                if(menuItem(i).contains(x,y)) write(Model+menu,float(i));
            menu=choice=-1;return -1;
        }
        for(int d=0;d<2;++d) if(profileBox(d).contains(x,y)) {
            menu=d; hover=choice=-1;return -1;
        }
        for (int i=0;i<int(std::size(views));++i) {
            if (i && !pose.threeD) break;
            if (!views[i].contains(x,y)) continue;
            switch(i) {
            case 0: pose.threeD=!pose.threeD; break;
            case 1: pose.motion=!pose.motion; break;
            case 2: pose.zoom=std::max(.6f,pose.zoom-.1f); break;
            case 3: pose.zoom=std::min(1.8f,pose.zoom+.1f); break;
            case 4: pose.resetView(); break;
            }
            hover=-1;
            rebuild();
            return -1;
        }
        if (viewport.contains(x,y)) {
            int hit=scene.pick(x,y,pose.threeD);
            if(!right && hit==1) return first+Knock;
            if(!right && hit>=0) {
                drag=Position;
                write(Position,position(x));
                return padRoll=manual;
            }
            if(pose.threeD) {
                rotating=true;
                initialX=x; initialY=y;
                startYaw=pose.yaw; startPitch=pose.pitch;
            }
            return -1;
        }
        for (int i=0; i<int(std::size(kits)); ++i) if (kit(i).contains(x,y)) {
            write(Model,float(kits[i].model));
            return -1;
        }
        for (int i=0; i<Model; ++i) if (control(i).contains(x,y)) {
            if (right) { write(i,defaults[i]); return -1; }
            drag=i;
            initialY=y;
            initialValue=(values[i]-specs[i].lo)/(specs[i].hi-specs[i].lo);
            move(x,y,write);
            return -1;
        }
        pianoNote=noteAt(x,y);
        if (pianoNote>=0) {
            pianoStart=Clock::now();
            initialShift=shift; initialX=x; scrolling=false;
            return -1;
        }
        int n=surface(x,y);
        if (n<0) return -1;
        int key=noteFor(n);
        if(isRoll(key)) padRoll=key;
        return key;
    }
    int hold(Clock::time_point now) {
        if(!scrolling && pianoNote!=manual && isRoll(pianoNote) && padRoll<0 &&
           now-pianoStart>std::chrono::milliseconds(105)) {
            padRoll=pianoNote;
            pianoNote=-1;
            return padRoll;
        }
        return -1;
    }
    int up(int x,int y) {
        int note=(!scrolling && pianoNote==noteAt(x,y)) ? pianoNote : -1;
        drag=pianoNote=-1; rotating=scrolling=false; dirty=true;
        if(padRoll>=0) {note=keyOff+padRoll;padRoll=-1;return note;}
        // A short tap on a loop key previews a single stroke.
        if(note==first+Roll) return first+ShortTurn;
        if(note>=phrase && note<stop) return first+Down;
        return note==stop || action(note)>=0 ? note : -1;
    }
};
} // namespace surco
