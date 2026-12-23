// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/dsp/studio.hpp"
#include "vendor/pulso/common/include/pm/dsp/radiation.hpp"
#include <atomic>
#include "Scrape.hpp"
#include "Execution.hpp"
#include <pm/audio/event_queue.hpp>
#include <pm/audio/outputs.hpp>
#include <pm/midi/order.hpp>

namespace surco {
using Buses=pm::audio::Outputs<maxSlots>;
class Engine {
    int shape=0,guiro=0;
    std::array<float,total> executionData{};
    pm::play::Controls displacement;
    execution::Book book()const{return execution::book(executionData.data(),canonical.data(),patch.data());}
    std::array<float,execution::size> canonical{};
    execution::Recipe liveRecipe,repeatRecipe;
    void migrate(){
        if(canonical[execution::initialized])return;
        for(int i=depthStart;i<Depths::end;i++)executionData[i]=depths.patch[i];
        executionData[pointShape]=float(shape);
        auto b=book();
        for(int p=0;p<execution::profiles;p++){auto q=b.recipe(p);for(int f=0;f<execution::Fields;f++)canonical[execution::id(p,f)-execution::first]=float(q[f]-execution::specs[f].lo+1);}
        canonical[execution::initialized]=1;
    }
    pm::dsp::LiveDepths<Depths> depths;
    pm::dsp::Offsets<Depths,Lean+1> offset[1];
    double live(int d,int field)const{return offset[d].read(field,current[field],specs);}

    Scrape voice;
    std::array<double,Lean+1> current{};
    Patch target{};
    double rate=0, smooth=0, interval=0, beat=0, next=0, velocity=0;
    unsigned clock=0, serial=0;
    pm::play::Route played{};
    int trigger=-1;
    int key=-1,channel=-1,cursor=0,heldStroke=-1;
    unsigned gatedChannels=0;
    float gesture=0,movement=0,contactInfo=0;
    Routes routes{},overrides{};
    double hostBpm=120, tuning=0, contactAngle=45;
    void configure() {voice.configure(target,tuning,contactAngle);}
    void updateContact() {
        tuning=live(0,Pitch);
        contactAngle=live(0,Angle);
        configure();
    }
    void resetSound() {
        studio.clear();studio.prepareAll(rate);
        for(int d=0;d<1;++d)offset[d].reset(d);
        key=heldStroke=-1;
        voice.reset(rate);
        gesture=movement=contactInfo=0;
        clock=0;
        updateContact();
    }
    void report(int n,int src) {
        gesture=float(((++serial&255)<<10)|(src<<5)|n);
    }
    void beginMotion(execution::Recipe q) {
        auto& variation=offset[0];
        for(int i:{Pitch,Body,Rasp,Pan}){auto s=specs[i];variation.delta[i]=variation.rng.apply(target[i],s.lo,s.hi,depths.active[depthId(i)])-target[i];}
        displacement.select(book().mode());
        if(channel>=0){q.set(execution::X,q[execution::X]+displacement.delta(channel,0));q.set(execution::Y,q[execution::Y]+displacement.delta(channel,1));}
        q.samplePosition(variation.rng);
        for(auto pair:{std::pair{execution::Duration,execution::DurationVar},std::pair{execution::Pressure,execution::PressureVar},std::pair{execution::Damp,execution::DampVar}}){auto spec=execution::specs[pair.first];q.set(pair.first,variation.rng.apply(q[pair.first],spec.lo,spec.hi,q[pair.second]));}
        liveRecipe=q;
        variation.delta[Center]=q[execution::X]/1.27-target[Center];
        variation.delta[Lateral]=(q[execution::Y]-64)*100/63.-target[Lateral];
        variation.delta[Pressure]=q[execution::Pressure]-target[Pressure];
        variation.delta[Angle]=q[execution::Angle]-target[Angle];
        variation.delta[Lean]=q[execution::Lean]-target[Lean];
        variation.delta[Grip]=q[execution::Damp]-target[Grip];
        variation.delta[Speed]=variation.delta[Travel]=0;
    }
    void execute(execution::Recipe q,int pad,double v,double seconds=4) {
        beginMotion(q);q=liveRecipe;
        v=q.auditionVelocity(int(std::lround(v*127)),offset[0].rng);
        if(studio.options.kind!=pm::model::legacy){
            auto g=studio.perform(0,true);
            voice.responseModel=studio.emitters[0].response;
            studio.emitters[1].response=voice.responseModel;
            studio.emitters[1].timing=studio.emitters[0].timing;
            v=std::clamp(v*g.power*voice.responseModel.drive,.001,1.);
            q.set(execution::X,q[execution::X]+g.dx*1.27);
            q.set(execution::Pressure,q[execution::Pressure]+g.dy);
            offset[0].delta[Angle]+=g.tilt*32-30*voice.responseModel.soft;
        }
        voice.start(q,v,seconds);if(pad>=0)report(pad<strokes?pad:Down,pad<pads?pad:Down);
    }
    void excite(int n,int pad,double v,double seconds=4) {
        auto q=played.assigned()?repeatRecipe:book().recipe(n);
        if(played.assigned()&&q[execution::Repeat]&&cursor)q.set(execution::Travel,-q[execution::Travel]);
        execute(q,pad,v,seconds);
    }
    void pattern() {
        if(key==first+Roll) {
            excite(cursor?ShortU:ShortD,Roll,velocity,interval*.94/rate);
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
        for(int i:assignable)target[i]=overrides[i]?clean(i,ccValue(i,overrides[i]-1)):patch[i];
        for(int i:{Grip,Center,Pressure,Speed,Travel,Angle,Variation,Division,Lateral,Lean})target[i]=defaults[i];
        target[Master]=float(std::pow(10.,target[Master]*.05));
        beat=rate*60/(target[Tempo]>=40?target[Tempo]:hostBpm);
        if(key>=0 && key!=manual) {
            double step=key==first+Roll?repeatRecipe[execution::Period]*.001*rate:beat/4;
            if(step!=interval) {next*=step/interval;interval=step;}
        }
    }
    void message(const uint8_t* data) {
        int status=data[0]&240,ch=data[0]&15,k=data[1],value=data[2];
        if(k>127 || value>127) return;
        if(status==0xb0) {
            displacement.receive(book().mode(),ch,k,value);
            int depth=Depths::find(depths.active,k);
            if((depth<0||!retired(depth))&&depths.control(k,value))return;
            if(k==120 || k==123) {resetSound();return;}
            if(k==121) {
                overrides.fill(0);gatedChannels=0;
                if(key==-2) {key=-1;voice.lift();}
            } else if(k<120) {
                int last=lastAssignable(target);
                for(int i:assignable) if(controller(routes,i,last)==k) {
                    overrides[i]=value+1;updateOverrides();
                    if(i==Ridges) configure();
                    return;
                }
            }
            // Explicit CC bindings above have priority. Latch the mode
            // on note-on so a foot switch cannot steal an ongoing stroke.
            if(k==24) {
                if(value>=64) gatedChannels|=1u<<ch;
                else gatedChannels&=~(1u<<ch);
            }
            if(k==1) {
                double pos=value/127.;
                if(key!=-2 || ch!=channel) {
                    played={};trigger=-1;heldStroke=-1; key=-2; channel=ch; beginMotion(book().recipe(0));voice.touch(pos,.85); report(Down,manualPad);
                } else voice.slide(pos);
            }
            if(k==121) {updateOverrides();configure();}
            return;
        }
        if(status!=0x90 && status!=0x80) return;
        if(!value || status==0x80) {
            if((heldStroke==k || (key>=0&&trigger==k)) && ch==channel) endRolls();
            return;
        }
        auto route=book().route(k);
        if(route.silent())return;
        if(k==stop&&!route.assigned()){resetSound();return;}
        int n=route.assigned()?route.index:action(k);
        if(n<0 && k!=manual)return;
        played=route;trigger=k;
        if(route.assigned())repeatRecipe=book().recipe(route.index);
        velocity=value/127.;
        channel=ch;
        key=heldStroke=-1;
        if(!route.assigned()&&k==manual) {
            beginMotion(book().recipe(0));voice.touch(patch[Position]*.01,velocity);key=k;report(Down,manualPad);
        } else if(route.assigned()?repeatRecipe[execution::Repeat]!=0:isRoll(k)) {
            key=route.assigned()?first+Roll:k;cursor=0;next=0;heldStroke=k;
            interval=key==first+Roll?repeatRecipe[execution::Period]*.001*rate:beat/4;
        } else {
            if((gatedChannels&(1u<<ch))||(route.assigned()&&repeatRecipe[execution::Gate]))heldStroke=k;
            excite(n,n,velocity);
        }
    }
    static float limit(double x) {
        double a=std::abs(x);
        return float(a<=.75?x:std::copysign(1-.25/(1+4*(a-.75)),x));
    }
public:
    void prepareProfiles(){migrate();}
    pm::audio::EventQueue<execution::Audition,16> drafts;
    pm::dsp::studio::Rack<2> studio{.79,.59,1.83};
    Engine(){studio.options.setup(pm::model::ridge,execution::modelStart);studio.options.instrumentOwned=true;}
    Patch patch=defaults;
    float get(unsigned i) const {
        if(i==execution::guiroVoice)return float(guiro);
        if(i>=execution::first)return i<execution::end?canonical[i-execution::first]:0;
        if(i>=Executions::first)return i<total?executionData[i]:0;
        if(i==pointShape)return float(shape);
        if(i>=depthStart)return i<Depths::end?depths.patch[i]:0;
        if(i>=total) return 0;
        if(isMap(i)) return routes[mappedControl(i)];
        if(i==ContactInfo) return contactInfo;
        return isInput(i)?patch[i]:i==Gesture?gesture:movement;
    }
    void set(unsigned i,float value) {
        if(i==execution::guiroVoice){guiro=int(execution::clean(i,value));return;}
        if(i>=execution::first){if(i<execution::end)canonical[i-execution::first]=execution::clean(i,value);return;}
        if(i>=Executions::first){if(i<total)executionData[i]=Executions::clean(i,value);return;}
        if(i==pointShape){shape=int(clean(i,value));return;}
        if(i>=depthStart){depths.set(i,value);return;}
        if(isMap(i)) {
            int code=int(clean(i,value));
            if(routes[mappedControl(i)]!=code) {
                auto old=routes;
                routes[mappedControl(i)]=code;
                int last=lastAssignable(patch);
                for(int j:assignable)
                    if(controller(old,j,last)!=controller(routes,j,last)) overrides[j]=0;
                if(mappedControl(i)<=last) {
                    if(code==2 && key==-2) endRolls();
                    if(code==25) gatedChannels=0;
                }
            }
            return;
        }
        if(!isInput(i)) return;
        int last=lastAssignable(patch);
        patch[i]=clean(i,value);
        overrides[i]=0;
        int nextLast=lastAssignable(patch);
        if(last!=nextLast) {
            for(int j:assignable) {
                if(controller(routes,j,last)!=controller(routes,j,nextLast)) overrides[j]=0;
                if(j>last && j<=nextLast) {
                    if(routes[j]==2 && key==-2) endRolls();
                    if(routes[j]==25) gatedChannels=0;
                }
            }
        }
    }
    std::atomic<unsigned> uiCommand{0};
    std::atomic<float> uiLateral{0};
    void activate() {displacement.reset();depths.reset();rate=0;}
    void endRolls() {
        if(heldStroke>=0) voice.releaseTool();
        key=heldStroke=-1;
        voice.lift();
    }
    template<class Midi>
    void render(float** outputs,unsigned frames,const Midi* events,unsigned size,
                double sr,bool multi=false,double bpm=120) {
        Buses::Block buses{{outputs,multi?Buses::channels:2}};
        if(!outputs || !outputs[0] || !outputs[1] || (multi && !buses.valid())) return;
        if(!std::isfinite(sr)||sr<8000||sr>768000) {for(auto* p:buses.buffers) std::fill_n(p,frames,0.f);return;}
        migrate();target=patch;
        target[Model]=float(instrumentId(int(patch[Model]),guiro));
        hostBpm=std::isfinite(bpm)&&bpm>0?std::clamp(bpm,25.,320.):120;
        if(rate!=sr) {
            rate=sr; smooth=1-std::exp(-250/rate);
            key=-1;serial=0;gatedChannels=0;overrides.fill(0);
            updateOverrides();
            std::copy(target.begin(),target.end(),current.begin());
            resetSound();
        } else updateOverrides();
        if(key==manual) voice.slide(patch[Position]*.01);
        if(!surfaceEnabled(target)) {
            current[Lateral]=target[Lateral];
            current[Lean]=target[Lean];
        }
        configure();
        // A drag on the rendered instrument is independent of MIDI 60.
        switch(uiCommand.exchange(0)){
        case uiStop:resetSound();break;
        case uiTouch:
            played={};trigger=-1;heldStroke=-1;key=manual;channel=0;velocity=108./127.;
            beginMotion(book().recipe(0));voice.touch(patch[Position]*.01,velocity);report(Down,manualPad);
            break;
        case uiLift:if(key==manual&&trigger<0)endRolls();break;
        }
        if(key==manual&&trigger<0)offset[0].delta[Lateral]=uiLateral.load()-target[Lateral];
        studio.bpm=bpm;studio.prepareAll(rate);
        if(frames)drafts.drain([&](const execution::Audition& draft){channel=-1;execute(draft.recipe,-1,draft.velocity/127.);});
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
            {
                for(int j:{Lateral,Lean}) {
                    double delta=target[j]-current[j];
                    current[j]=std::abs(delta)<.0001?target[j]:current[j]+smooth*delta;
                }
                voice.orient(live(0,Lateral)*.01,live(0,Lean)*.01);
            }
            if((clock++&31)==0) updateContact();
            if((clock&31)==1||!studio.field.input[0].scene.half.x)
                for(int d=0;d<2;d++)studio.emit(d,pm::acoustic::scraper(voice.position(),live(0,Lateral)*.01,d==0));
            double dry[2];
            voice.tick(live(0,Pressure)*.01,(live(0,Angle)-5)/80,live(0,Grip)*.01,dry[0],dry[1]);
            double pan=live(0,Pan)*.01;
            double l=0,r=0,send=0;
            for(int d=0;d<2;++d) {
                double x=dry[d]*live(0,Body+d)*.019;
                x=studio.process(d,x,{d?x:0,0,d?0:x,0});
                double a=x*std::sqrt(.5-.5*pan),b=x*std::sqrt(.5+.5*pan);
                send+=x;
                if(multi&&studio.options.split()){
                    auto write=[&](int lane,double sample){
                        double u=sample*current[Master]*std::sqrt(.5-.5*pan);
                        double vout=sample*current[Master]*std::sqrt(.5+.5*pan);
                        studio.limit(u,vout,lane);outputs[2*lane][i]=limit(u);outputs[2*lane+1][i]=limit(vout);
                    };
                    write(d,studio.capsuleA[d]);write(3+d,studio.capsuleB[d]);
                }else if(multi) {
                    auto pair=buses.voice(d);
                    a*=current[Master];b*=current[Master];studio.limit(a,b,d);
                    pair.left[i]=limit(a); pair.right[i]=limit(b);
                } else {l+=a;r+=b;}
            }
            double wl=0,wr=0;
            studio.returns(send,wl,wr);
            studio.monitor((send+.5*(wl+wr))*current[Master]);
            auto pair=multi?buses.wet():buses.voice(0);
            l=(l+wl)*current[Master];r=(r+wr)*current[Master];studio.limit(l,r);
            pair.left[i]=limit(l);pair.right[i]=limit(r);
        }
        contactInfo=surfaceEnabled(target)?float(packSurface(live(0,Lateral)*.01,
            prongs(target)>1?live(0,Lean)*.01:0)):0;
        movement=float(unsigned(voice.position()*4095+.5)|(unsigned(voice.contact()*255+.5)<<12));
    }
};
} // namespace surco

