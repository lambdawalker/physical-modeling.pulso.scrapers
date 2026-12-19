// SPDX-License-Identifier: MIT
#pragma once
#include "Scrape.hpp"
#include <pm/audio/outputs.hpp>
#include <pm/dsp/room.hpp>
#include <pm/midi/order.hpp>

namespace surco {
using Buses=pm::audio::Outputs<maxSlots>;
class Engine {
    Scrape voice;
    pm::dsp::Room room;
    std::array<double,count> current{};
    Patch target{};
    double rate=0, smooth=0, interval=0, beat=0, next=0, velocity=0;
    unsigned clock=0, serial=0;
    int key=-1,channel=-1,cursor=0;
    float gesture=0,movement=0;
    int overrides[4]={-1,-1,-1,-1};
    static constexpr int controllers[]={Pressure,Speed,Grip,Travel};
    void configure() {voice.configure(patch,current[Pitch]);}
    void resetSound() {
        key=-1;
        voice.reset(rate);
        gesture=movement=0;
        room={}; room.setup(rate,1);
        clock=0;
        configure();
    }
    void report(int n,int src) {
        gesture=float(((++serial&255)<<10)|(src<<5)|n);
    }
    void excite(int n,int pad,double v,double seconds=4) {
        voice.start(n,v,target,seconds);
        report(n,pad);
    }
    void pattern() {
        if(key==first+Roll) {
            excite(cursor?ShortU:ShortD,Roll,velocity*(cursor?.83:1),interval*.94/rate);
            cursor^=1;
        } else {
            // One bar on a sixteenth grid. Rests leave room for the scrape to travel.
            static constexpr int X=-1;
            static constexpr int bars[][16]={
                {Down,X,X,X, ShortU,X,ShortD,X, Down,X,X,X, ShortU,X,ShortD,X},
                {MidD,X,X,X, MidU,X,X,X, ShortD,X,ShortU,X, MidD,X,TipU,X},
                {Down,X,X,X, X,TipU,X,TipD, Swell,X,X,X, X,ShortU,X,X},
                {ShortD,ChipU,ChipD,ChipU, ShortD,X,ShortU,ChipD, ShortU,ChipD,ChipU,ChipD, ShortU,X,ShortD,ChipU},
                {MidD,X,ChipU,X, ShortD,X,X,TipU, MidD,X,ChipU,X, Turn,X,X,X}
            };
            int i=key-phrase,s=bars[i][cursor];
            if(s!=X) {
                int width=1;
                while(width<16 && bars[i][(cursor+width)%16]==X) ++width;
                double v=velocity*(cursor%4==0?1:cursor%2?.62:.81);
                excite(s,strokes+i,v,interval*width*.94/rate);
            }
            cursor=(cursor+1)%16;
        }
        next+=interval;
    }
    void updateOverrides() {
        for(int i=0;i<4;++i) {
            auto j=controllers[i];
            target[j]=overrides[i]<0?patch[j]:specs[j].lo+(specs[j].hi-specs[j].lo)*(overrides[i]/127.f);
        }
    }
    void message(const uint8_t* data) {
        int status=data[0]&240,ch=data[0]&15,k=data[1],value=data[2];
        if(k>127 || value>127) return;
        if(status==0xb0) {
            if(k==1) {
                double pos=value/127.;
                if(key!=-2 || ch!=channel) {
                    key=-2; channel=ch; voice.touch(pos,.85); report(Down,manualPad);
                } else voice.slide(pos);
            }
            if(k>=20 && k<=23) overrides[k-20]=value;
            if(k==121) {
                for(auto& x:overrides) x=-1;
                if(key==-2) {key=-1;voice.lift();}
            }
            if(k==120 || k==123) resetSound();
            updateOverrides();
            return;
        }
        if(status!=0x90 && status!=0x80) return;
        if(!value || status==0x80) {
            if(key==k && ch==channel) endRolls();
            return;
        }
        if(k==stop) {resetSound();return;}
        int n=action(k);
        if(n<0 && k!=manual) return;
        velocity=value/127.;
        channel=ch;
        key=-1;
        if(k==manual) {
            voice.touch(patch[Position]*.01,velocity);key=k;report(Down,manualPad);
        } else if(isRoll(k)) {
            key=k;cursor=0;next=0;
            interval=beat/(n==Roll?stepsPerBeat[int(patch[Division])]:4);
        } else excite(n,n,velocity);
    }
    static float limit(double x) {
        double a=std::abs(x);
        return float(a<=.75?x:std::copysign(1-.25/(1+4*(a-.75)),x));
    }
public:
    Patch patch=defaults;
    float get(unsigned i) const {return i<count?patch[i]:i==Gesture?gesture:i==Motion?movement:0;}
    void set(unsigned i,float value) {
        if(i>=count) return;
        patch[i]=clean(i,value);
        for(int j=0;j<4;++j) if(int(i)==controllers[j]) overrides[j]=-1;
    }
    void activate() {rate=0;}
    void endRolls() {key=-1;voice.lift();}
    template<class Midi>
    void render(float** outputs,unsigned frames,const Midi* events,unsigned size,
                double sr,bool multi=false,double bpm=120) {
        Buses::Block buses{{outputs,multi?Buses::channels:2}};
        if(!outputs || !outputs[0] || !outputs[1] || (multi && !buses.valid())) return;
        if(!std::isfinite(sr)||sr<8000||sr>768000) {for(auto* p:buses.buffers) std::fill_n(p,frames,0.f);return;}
        target=patch;
        target[Master]=float(std::pow(10.,patch[Master]*.05));
        if(patch[Tempo]>=40) bpm=patch[Tempo];
        if(!std::isfinite(bpm)||bpm<=0) bpm=120;
        beat=sr*60/std::clamp(bpm,25.,320.);
        if(rate!=sr) {
            rate=sr; smooth=1-std::exp(-250/rate);
            std::copy(target.begin(),target.end(),current.begin());
            serial=0; for(auto& x:overrides) x=-1;
            resetSound();
        } else if(key>=0 && key!=manual) {
            double step=beat/(key==first+Roll?stepsPerBeat[int(patch[Division])]:4);
            next*=step/interval;interval=step;
        }
        if(key==manual) voice.slide(patch[Position]*.01);
        updateOverrides();
        configure();
        unsigned e=0;
        for(unsigned i=0;i<frames;++i) {
            while(e<size && events[e].frame<=i) {
                auto& event=events[e++];
                if(event.size==3) message(event.data);
            }
            if(key>=0 && key!=manual) {
                if(next<=.00001) pattern();
                --next;
            }
            for(int j:{Pitch,Pressure,Angle,Grip,Body,Rasp,Pan,Room,Master}) {
                double delta=target[j]-current[j];
                current[j]=std::abs(delta)<.0001?target[j]:current[j]+smooth*delta;
            }
            if((clock++&31)==0) configure();
            double dry[2];
            voice.tick(current[Pressure]*.01,(current[Angle]-5)/80,current[Grip]*.01,dry[0],dry[1]);
            double pan=current[Pan]*.01;
            double l=0,r=0,send=0;
            for(int d=0;d<2;++d) {
                double x=dry[d]*current[Body+d]*.019;
                double a=x*std::sqrt(.5-.5*pan),b=x*std::sqrt(.5+.5*pan);
                send+=x;
                if(multi) {
                    auto pair=buses.voice(d);
                    pair.left[i]=limit(a*current[Master]); pair.right[i]=limit(b*current[Master]);
                } else {l+=a;r+=b;}
            }
            double wl,wr;
            room.tick(float(send*current[Room]*.006),wl,wr,rate);
            auto pair=multi?buses.wet():buses.voice(0);
            pair.left[i]=limit((l+wl)*current[Master]);
            pair.right[i]=limit((r+wr)*current[Master]);
        }
        movement=float(unsigned(voice.position()*4095+.5)|(unsigned(voice.contact()*255+.5)<<12));
    }
};
} // namespace surco
