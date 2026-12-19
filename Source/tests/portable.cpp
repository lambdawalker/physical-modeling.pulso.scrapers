// SPDX-License-Identifier: MIT
#define SURCO_PORTABLE_UI
#include "Draw.hpp"
#include <cassert>
#include <fstream>
#include <string>
using namespace surco;
int main(int argc,char** argv) {
    Portable output;
    Panel p;
    auto write=[&](int i,float v){ p.feedback(i,v); };
    auto down=[&](Rect r){return p.down(r.cx(),r.cy(),false,write);};
    auto click=[&](Rect r){down(r);return p.up(r.cx(),r.cy());};
    auto save=[&](const char* name) {
        if(argc!=2) return;
        auto& img=output.screen;
        std::ofstream file(std::string(argv[1])+"/"+name+".ppm",std::ios::binary);
        file<<"P6\n"<<img.w<<" "<<img.h<<"\n255\n";
        for(auto rgb:img.data) for(int shift:{16,8,0}) file.put(char(rgb>>shift));
        assert(file.good());
    };
    for(Canvas v:{Canvas{780,573},Canvas{1451,861},Canvas{2080,1528},Canvas{1040,764}}) {
        Draw(output,p,v);
        auto& im=output.screen;
        assert(im.w==output.pixel(Canvas::width) && im.h==output.pixel(Canvas::height));
        assert(im.w<=v.w && im.h<=v.h);
        assert(p.scene.pick(425,213,true)==0 && p.scene.pick(604,213,true)==0);
        assert(im[output.pixel(195)][output.pixel(435)]!=im[output.pixel(195)][output.pixel(510)]);
    }
    save("Surco");
    click(profileBox(0)); assert(p.menu==0);
    Draw(output,p,{1040,764}); save("Profiles");
    click(menuItem(0)); assert(p.menu==-1 && p.values[Model]==0);
    for(int i=0;i<=lastProfile;++i) {
        click(profileBox(0)); click(menuItem(i));
        click(profileBox(1)); click(menuItem(i%5));
        Draw(output,p,{1040,764});
        assert(int(p.values[Model])==i && p.values[Tool]==i%5);
    }
    click(profileBox(1)); click(menuItem(0));
    for(int i=0;i<6;++i) {
        click(kit(i)); Draw(output,p,{1040,764});
        assert(p.values[Model]==kits[i].model);
        save(kits[i].name);
    }
    click(kit(0));
    assert(p.down(406,230,false,write)==manual);
    auto before=p.values[Position];
    p.move(590,229,write);
    assert(p.values[Position]>before && p.up(590,229)==manual+keyOff);
    p.feedback(Gesture,(1<<10)|Down);
    p.feedback(Motion,3000|(174<<12));
    Draw(output,p,{1040,764}); save("Playing");
    assert(p.pose.position>.7f && p.pose.contact>.6f);
    click(views[1]);assert(!p.pose.motion);
    click(views[0]);assert(!p.pose.threeD);
    Draw(output,p,{1040,764},true); save("Strip");
    assert(down(strip)==manual);
    p.up(0,0);
    for(int i=0;i<pads;++i) {
        int note=noteFor(i);
        assert(down(pad(i))==note);
        assert(p.up(0,0)==(isRoll(note)?note+keyOff:-1));
        assert(p.letter(keys[i],true)==note);
        assert(p.letter(keys[i],true)==-1);
        assert(p.letter(keys[i],false)==(isRoll(note)?note+keyOff:-1));
    }
    p.letter('K',true); down(pad(strokes));
    int released=0;
    p.blur([&](int code){assert(code==keyOff+51 || code==keyOff+30); ++released;});
    assert(released==2);
    auto r=pianoKey(51,p.shift);
    down(r); assert(p.hold(Clock::now()+std::chrono::seconds(1))==51);
    assert(p.up(0,0)==keyOff+51);
    down(r); auto start=p.shift; p.move(r.x-91,r.y,write);
    assert(p.up(r.x,r.y)==-1 && p.shift<start);
    click(views[0]);
    p.down(406,230,true,write); p.move(524,191,write);
    assert(p.up(524,191)==-1 && p.pose.yaw!=0);
    assert(p.wheel(520,220,.5) && p.pose.zoom>1);
    click(views[4]); assert(p.pose.zoom==1 && p.pose.yaw==.34f);
    std::puts("Portable models, menu, keyboard, pads, focus loss, holds, orbit, zoom and four window sizes passed");
}
