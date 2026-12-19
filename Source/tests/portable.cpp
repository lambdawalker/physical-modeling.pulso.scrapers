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
    for(Canvas v:{Canvas{840,600},Canvas{1451,861},Canvas{2240,1600},Canvas{1120,800}}) {
        Draw(output,p,v);
        auto& im=output.screen;
        assert(im.w==output.pixel(Canvas::width) && im.h==output.pixel(Canvas::height));
        assert(im.w<=v.w && im.h<=v.h);
        assert(p.scene.pick(239,280,true)==0 && p.scene.pick(414,280,true)==0);
        assert(im[output.pixel(281)][output.pixel(265)]!=im[output.pixel(281)][output.pixel(391)]);
    }
    save("Surco");
    click(profileBox(0)); assert(p.menu==0);
    Draw(output,p,{1120,800}); save("Profiles");
    click(menuItem(0)); assert(p.menu==-1 && p.values[Model]==0);
    for(int i=0;i<=lastProfile;++i) {
        click(profileBox(0)); click(menuItem(i));
        click(profileBox(1)); click(menuItem(i%5));
        Draw(output,p,{1120,800});
        assert(int(p.values[Model])==order[i] && p.values[Tool]==i%5);
    }
    click(profileBox(1)); click(menuItem(0));
    for(int i=0;i<6;++i) {
        click(kit(i)); Draw(output,p,{1120,800});
        assert(p.values[Model]==kits[i].model);
        save(kits[i].name);
    }
    auto type=[&](Rect r,const char* value){
        click(r);assert(p.input.active());
        while(*value)p.type(*value++,write);
        p.type(13,write);assert(!p.input.active());
    };
    type(control(Pan).value,"-27");assert(p.values[Pan]==-27);
    type(control(Division).value,"1/16 t"); assert(p.values[Division]==3);
    type(control(Division).value,"16"); assert(p.values[Division]==2);
    type(control(Variation).value,"25");
    click(variationSwitch);assert(!p.values[Variation]);
    click(variationSwitch);assert(p.values[Variation]==25);
    type(control(Pan).cc,"20");
    assert(controller(p.routes,Pan)==20&&controller(p.routes,Pressure)<0);
    click(control(Pan).cc);p.type(127,write);
    assert(controller(p.routes,Pressure)==20&&controller(p.routes,Pan)<0);
    click(pm::ui::Piano::step(1));
    assert(down(pm::ui::Piano::fire)==first+Up);
    p.up(0,0);
    click(kit(0));
    assert(p.down(221,287,false,write)==manual);
    auto before=p.values[Position];
    p.move(433,280,write);
    assert(p.values[Position]>before && p.up(433,280)==manual+keyOff);
    p.feedback(Gesture,(1<<10)|Down);
    p.feedback(Motion,3000|(174<<12));
    Draw(output,p,{1120,800}); save("Playing");
    assert(p.pose.position>.7f && p.pose.contact>.6f);
    click(views[1]);assert(!p.pose.motion);
    click(views[0]);assert(!p.pose.threeD);
    Draw(output,p,{1120,800},true); save("Strip");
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
    auto r=p.keyboard().keys[51].rect;
    down(r); assert(p.hold(Clock::now()+std::chrono::seconds(1))==51);
    assert(p.up(0,0)==keyOff+51);
    down(r); auto start=p.shift; p.move(r.x-91,r.y,write);
    assert(p.up(r.x,r.y)==-1 && p.shift>start);
    click(views[0]);
    p.down(221,287,true,write); p.move(524,191,write);
    assert(p.up(524,191)==-1 && p.pose.yaw!=0);
    assert(p.wheel(330,265,.5) && p.pose.zoom>1);
    click(views[4]); assert(p.pose.zoom==1 && p.pose.yaw==.34f);
    std::puts("Portable models, menu, keyboard, pads, focus loss, holds, orbit, zoom and four window sizes passed");
}
