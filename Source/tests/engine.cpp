// SPDX-License-Identifier: MIT
#include "Engine.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <limits>
#include <memory>
#include <vector>
using namespace surco;
namespace {
struct Take {
    std::array<std::vector<float>,6> data;
    Take(int size) {
        for(auto& x:data) x.resize(size);
    }
    double energy(int ch,int from=0,int end=0) const {
        double sum=0;
        for(int i=from;i<(end?end:int(data[ch].size()));++i) sum+=double(data[ch][i])*data[ch][i];
        return sum;
    }
};
Event hit(unsigned t,int n,int v=104) {return {t,3,{0x90,uint8_t(n),uint8_t(v)}};}
Take render(Patch p,std::vector<Event> score,int length=17280,int block=113,
            bool multi=false,double bpm=120,double rate=48000) {
    Engine e; e.patch=p;
    Take out(length);
    unsigned next=0;
    for(int pos=0;pos<length;pos+=block) {
        float* channels[6];
        for(int c=0;c<6;++c) channels[c]=out.data[c].data()+pos;
        unsigned frames=std::min(block,length-pos);
        std::vector<Event> part;
        while(next<score.size() && score[next].frame<pos+frames) {
            auto event=score[next++]; event.frame-=pos;
            part.push_back(event);
        }
        e.render(channels,frames,part.data(),part.size(),rate,multi,bpm);
    }
    for(auto& channel:out.data) for(float x:channel) assert(std::isfinite(x) && std::abs(x)<=1);
    return out;
}
double diff(const Take& a,const Take& b) {
    double sum=0;
    for(int c:{0,1}) for(unsigned i=0;i<a.data[c].size();++i)
        sum+=std::abs(a.data[c][i]-b.data[c][i]);
    return sum;
}
Event cc(unsigned t,int n,int v){ return {t,3,{0xb0,uint8_t(n),uint8_t(v)}}; }
void checkControls() {
    Patch dry=defaults;dry[Room]=0;
    auto plain=render(dry,{hit(23,36)});
    assert(!plain.energy(0,0,23) && plain.energy(0)>0 && plain.energy(0)==plain.energy(1));
    assert(plain.energy(0)>4*render(dry,{hit(23,36,40)}).energy(0));
    for(int i=0;i<count;++i) {
        Patch p=dry;
        p[i]=i==Model?2:i==Tool?3:i==Master?-20:i==Tempo?83:specs[i].hi;
        if(i==Travel) p[i]=25;
        if(i==Position) continue; // gated, tested below
        std::vector<Event> events={hit(0,i==Tempo||i==Division?51:36)};
        auto a=render(dry,events),b=render(p,events);
        assert(diff(a,b)>.2);
    }
    auto fast=dry;
    fast[Speed]=250;
    assert(render(fast,{hit(0,36)}).energy(0,14000)==0);
    for(int k=20;k<=23;++k) {
        auto controlled=render(dry,{cc(0,k,k==22?127:0),hit(23,36)});
        assert(diff(plain,controlled)>1);
        auto restored=render(dry,{cc(0,k,k==22?127:0),cc(0,121,0),hit(23,36)});
        assert(diff(plain,restored)==0);
    }
    auto mute=render(dry,{hit(23,36),cc(3000,22,127)});
    assert(mute.energy(0,4000)<.52*plain.energy(0,4000));
    for(auto stopEvent:{hit(6300,35),cc(6300,120,0),cc(6300,123,0)}) {
        auto take=render(defaults,{hit(0,30),stopEvent});
        assert(take.energy(0)>0 && !take.energy(0,6300));
    }
    assert(diff(plain,render(dry,{hit(23,74)}))==0);
    assert(diff(render(dry,{hit(23,38)}),render(dry,{hit(23,73)}))==0);
    auto synth=std::make_unique<Engine>();
    for(int i=0;i<count;++i) {
        synth->set(i,std::numeric_limits<float>::quiet_NaN());
        assert(synth->get(i)==defaults[i]);
        synth->set(i,1e7f);
        assert(synth->get(i)==specs[i].hi);
    }
    auto route=std::make_unique<Engine>();
    route->patch=dry;
    route->set(mapStart+Pan,21);
    assert(route->get(mapStart+Pan)==21);
    Take t(20000);
    float* out[]={t.data[0].data(),t.data[1].data()};
    Event pan[]={cc(0,20,0),hit(3000,36)};
    route->render(out,20000,pan,2,48000);
    assert(t.energy(0)>1 && !t.energy(1,5000));
    route->set(mapStart+Pan,0);
    route->render(out,20000,pan,2,48000);
    assert(t.energy(0)>0 && t.energy(0,6000)==t.energy(1,6000));
    route->set(mapStart+Tempo,2);
    Event ctrl[]={cc(0,1,10),cc(3000,1,90)};
    route->activate();route->render(out,20000,ctrl,2,48000);
    assert(!t.energy(0));
    route->set(mapStart+Tempo,0);
    route->render(out,20000,ctrl,2,48000);
    assert(t.energy(0)>1);
    std::puts("Control response, GM, velocity, CC reset and sample-accurate panic passed");
}
void manualScrape() {
    auto dry=defaults; dry[Room]=0;
    auto pass=render(dry,{cc(10,1,15),cc(2400,1,119),cc(16000,1,5)},38000);
    assert(pass.energy(0,0,2400)==0 && pass.energy(0,2401,12500)>1 && pass.energy(0,16001)>1);
    assert(!pass.energy(0,33500));
    auto engine=std::make_unique<Engine>();
    engine->patch=dry;
    Take t(24000);
    float* out[]={t.data[0].data(),t.data[1].data()};
    Event e=hit(0,manual);
    engine->set(Position,0);
    engine->render(out,2400,&e,1,48000);
    assert(!t.energy(0));
    engine->set(Position,95);
    engine->render(out,13000,&e,0,48000);
    assert(t.energy(0)>1 && engine->get(Motion)>3400);
    e=hit(0,manual,0);
    engine->render(out,11000,&e,1,48000);
    engine->set(Position,0);
    engine->render(out,24000,&e,0,48000);
    assert(!t.energy(0));
    std::puts("Manual drag, mod wheel, reversal and idle decay passed");
}
void groovesTest() {
    Patch p=defaults;p[Room]=0;
    for(int note:{30,31,32,33,34,51}) {
        std::vector<Event> e={hit(317,note),hit(42015,note,0)};
        auto a=render(p,e,74000);
        assert(!a.energy(0,0,317) && a.energy(0,20000,41000)>.05 && !a.energy(0,70000));
        assert(!diff(a,render(p,e,74000,2048)));
        assert(diff(a,render(p,e,74000,128,false,166))>10);
    }
    auto engine=std::make_unique<Engine>();
    engine->patch=p;
    Take t(18000);
    float* out[]={t.data[0].data(),t.data[1].data()};
    Event e=hit(0,51);
    auto advance=[&](int frames,int count,double bpm) {
        engine->render(out,frames,&e,count,48000,false,bpm);
        return int(engine->get(Gesture))&31;
    };
    assert(advance(3000,1,120)==ShortD);
    assert(advance(6000,0,60)==ShortD);
    assert(advance(1,0,60)==ShortU);
    engine->endRolls();
    advance(18000,0,60);
    assert(!t.energy(0,14000));
    std::puts("Five grooves, roll phase across tempo changes, transport stop and block sizes passed");
}
void articulationTest() {
    auto dry=defaults;
    dry[Room]=dry[Variation]=0;
    auto back=render(dry,{hit(0,48)},21000);
    assert(back.energy(0,0,3000)>5*back.energy(0,5300,8300));
    assert(back.energy(0,10500,14000)>5*back.energy(0,5300,8300));

    dry[Model]=2;
    auto oneShot=render(dry,{hit(0,36),hit(4900,36,0)},54000);
    auto quiet=render(dry,{hit(0,36,24)},54000);
    auto loud=render(dry,{hit(0,36,127)},54000);
    assert(oneShot.energy(0,24000,32000)>1 && !oneShot.energy(0,48000));
    assert(quiet.energy(0)>.04*loud.energy(0) && quiet.energy(0)<.3*loud.energy(0));
    auto gate=cc(0,24,64);
    auto off=hit(4900,36,0);
    auto shortNote=render(dry,{gate,hit(0,36),off},54000);
    assert(shortNote.energy(0,0,4900)==oneShot.energy(0,0,4900));
    assert(shortNote.energy(0,4900,5200)>0 && !shortNote.energy(0,11500));
    assert(!diff(oneShot,render(dry,{gate,hit(0,36),hit(0,36,0)},54000)));
    assert(!diff(oneShot,render(dry,{gate,cc(0,121,0),hit(0,36),off},54000)));
    assert(!diff(oneShot,render(dry,{gate,cc(0,24,63),hit(0,36),off},54000)));
    auto other=off; other.data[0]=0x81;
    assert(!diff(oneShot,render(dry,{gate,hit(0,36),other},54000)));
    auto takeover=render(dry,{gate,hit(0,36),hit(4200,37),off},54000);
    assert(takeover.energy(0,18000,24000)>1);
    auto damped=dry;damped[Grip]=90;
    assert(render(damped,{hit(0,36)},54000).energy(0)<oneShot.energy(0)*.8);
    auto shallow=dry; shallow[Angle]=24;
    assert(diff(oneShot,render(shallow,{hit(0,36)},54000))>1);
    for(auto tool:{0,1,2,3,4}) {
        auto patch=shallow; patch[Tool]=tool;
        auto turn=render(patch,{hit(0,48)},42000);
        assert(turn.energy(0,0,11500)>0 && turn.energy(0,16200,25000)>0);
        assert(!turn.energy(0,36000));
    }
    // A user route on CC24 wins over the optional lift switch.
    auto synth=std::make_unique<Engine>();
    synth->patch=dry;
    synth->set(mapStart+Pan,25);
    Take t(24000);
    float* outputs[]={t.data[0].data(),t.data[1].data()};
    Event bound[]={cc(0,24,127),hit(0,36),off};
    synth->render(outputs,24000,bound,3,48000);
    assert(!t.energy(0,18000) && t.energy(1,18000)>1);
    std::puts("Return pressure, steel touch, tool changes, gated lifts and CC24 precedence passed");
}
void checkSurface() {
    auto p=defaults;
    p[Room]=p[Variation]=0;
    const std::vector<Event> slide={cc(5,1,12),cc(800,1,83),cc(1200,1,114),cc(5300,1,29)};
    auto classic=render(p,slide,20000,128,true);
    p[Surface]=1;
    assert(render(p,slide,20000,128,true).data==classic.data);
    // A lateral move changes the body drive only. Keep each crossing and
    // the entire microscopic friction stream identical.
    p[Lateral]=50;
    auto side=render(p,slide,20000,128,true);
    assert(diff(classic,side)>1 && side.data[2]==classic.data[2]);
    assert(!side.energy(0,0,800));
    p[Lean]=100;
    assert(side.data==render(p,slide,20000,128,true).data);
    assert(!render(p,{cc(0,1,64),cc(1,25,0),cc(2000,25,127),cc(3010,26,64)}).energy(0));
    auto knock=render(p,{hit(5,44)});
    p[Lateral]=0;
    assert(knock.data==render(p,{hit(5,44)}).data);

    Contact c;
    for(int n:{1,5,7,10}) for(int v=0;v<=127;++v) {
        c.update(n,.01*ccValue(Lean,v));
        double sum=0;
        int active=0;
        for(int k=0;k<n;++k) {
            assert(c.loads[k]>=0 && c.loads[k]<=3);
            active+=c.loads[k]>0;
            sum+=c.loads[k];
        }
        assert(std::abs(sum-n)<1.e-6 && c.coverage>0 && c.coverage<1.000001);
        if(v==64) assert(active==n);
        if(n==5 && (v==0 || v==127)) assert(active==3);
    }
    p[Model]=1; p[Lean]=0;
    auto level=render(p,slide,20000,128,true);
    p[Lean]=100;
    auto tilted=render(p,slide,20000,128,true);
    assert(diff(level,tilted)>1 && tilted.data[2]!=level.data[2]);
    p[Lean]=-100;
    assert(diff(tilted,render(p,slide,20000,128,true))>1);
    p[Lean]=0;
    std::vector<Event> live={cc(0,25,64),cc(1,26,64),cc(2,1,16),cc(100,1,110),
        cc(2020,25,0),cc(2050,26,127),cc(4180,26,0),cc(7201,1,10),cc(8000,25,127),
        cc(12666,121,0),hit(13000,36),cc(14000,26,127),hit(19000,35)};
    for(double sr:{44100.,48000.,96000.}) {
        auto ref=render(p,live,21000,32,true,120,sr);
        for(int b:{1,128,512,4096}) assert(ref.data==render(p,live,21000,b,true,120,sr).data);
        assert(!ref.energy(0,19000) && !ref.energy(2,19000));
        auto stereo=render(p,live,21000,128,false,120,sr);
        for(int j=0;j<21000;++j) {
            double sum=ref.data[0][j]+ref.data[2][j]+ref.data[4][j];
            if(std::abs(sum)<.74) assert(std::abs(sum-stereo.data[0][j])<1.e-6);
        }
    }
    for(int id=2;id<=lastProfile;++id) {
        p[Model]=id;p[Surface]=1;
        auto other=render(p,live);
        p[Surface]=0;
        assert(other.data==render(p,live).data);
    }
    p[Model]=1;p[Surface]=1;
    auto synth=std::make_unique<Engine>();
    synth->patch=p;
    float l[4800],r[4800],*out[]={l,r};
    auto send=[&](int num,int val) {
        auto event=cc(0,num,val);
        synth->render(out,4800,&event,1,48000);
        return unsigned(synth->get(ContactInfo));
    };
    assert(displacement(send(25,127))==1);
    assert(displacement(send(26,0)>>11)==-1);
    assert(send(121,0)==packSurface(0,0));
    synth->set(mapStart+Pan,26);
    assert(displacement(send(25,127))==0);
    synth->set(lateralMap,75);
    assert(displacement(send(74,0))==-1);
    synth->set(Lateral,25);
    assert(std::abs(displacement(send(23,64))-.25)<.001);
    synth->set(leanMap,2);
    assert(displacement(send(1,127)>>11)==1 && !synth->get(Gesture));
    synth->set(Tool,1);
    send(1,28); // Single tip frees a CC1 previously assigned to lean.
    assert(synth->get(Gesture));
    synth->set(Surface,0);
    synth->set(lateralMap,21); // a hidden Y assignment must not mute the Classic pressure CC
    send(1,28);
    assert(synth->get(Gesture));
    Routes routes{};
    routes[Lateral]=21;
    assert(controller(routes,Pressure,Master)==20 && controller(routes,Pressure,Lateral)<0);
    std::puts("Surface loads, silent Y, separation, neutral match, CC mapping and block replay passed");
}
void profilesTest() {
    auto t0=std::chrono::steady_clock::now();
    double seconds=0;
    for(int id=0;id<=lastProfile;++id) {
        auto p=defaults;p[Model]=id;
        for(int n=first;n<first+strokes;++n) {
            auto a=render(p,{hit(3,n)},8192,512,true);
            assert(a.energy(0)>1.e-5 && a.energy(2)>1.e-5 && a.energy(4)>1.e-9);
            seconds+=8192./48000;
        }
    }
    double wall=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
    std::printf("All profiles x strokes and three stereo stems, %.1f s rendered in %.3f s\n",seconds,wall);
    for(double r:{8000.,22050.,44100.,48000.,96000.,192000.,384000.,768000.}) {
        for(int high:{0,1}) {
            Patch p{};
            for(int i=0;i<count;++i) p[i]=high?specs[i].hi:specs[i].lo;
            p[Tool]=3; p[Model]=9;
            render(p,{hit(0,48,127),hit(100,51),cc(499,1,5),cc(510,1,127),hit(4500,44)},18000,127,true,300,r);
        }
    }
    auto muted=render(defaults,{hit(0,36)},4000,512,true,120,std::numeric_limits<double>::quiet_NaN());
    assert(!muted.energy(0));
}
} // namespace
static void executionKeys(){
    Engine e;
    pm::play::Route destination{0,0};
    int mapped=Executions::first+pm::play::Book::keys+126;
    e.set(mapped,destination.code());
    assert(e.get(mapped)==destination.code());
    std::vector<float> l(16000),r(16000);float* pair[]={l.data(),r.data()};
    auto event=hit(0,126);e.render(pair,16000,&event,1,48000);
    double energy=0;
    for(int i=0;i<16000;i++)energy+=l[i]*l[i]+r[i]*r[i];
    assert(std::isfinite(energy)&&energy>0);
    e.set(mapped,pm::play::Route{destination.part,6}.code());
    {
        auto on=hit(0,126);e.render(pair,16000,&on,1,48000);
        auto off=hit(0,126,0);e.render(pair,16000,&off,1,48000);
        auto stamp=e.get(Gesture);
        for(int j=0;j<3;j++)e.render(pair,16000,&off,0,48000);
        assert(e.get(Gesture)==stamp);
    }
    e.set(Executions::first+pm::play::Book::keys+stop,destination.code());
    e.uiCommand.store(uiStop);
    e.render(pair,16000,&event,0,48000);
    for(int i=0;i<16000;i++)assert(!l[i]&&!r[i]);
    e.set(mapped,1);e.activate();
    e.render(pair,16000,&event,1,48000);
    for(int i=0;i<16000;i++)assert(!l[i]&&!r[i]);
}
int main() {
    executionKeys();
    checkControls();manualScrape();groovesTest();articulationTest();checkSurface();profilesTest();
}
