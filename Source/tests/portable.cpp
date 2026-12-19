// SPDX-License-Identifier: MIT
#define SURCO_PORTABLE_UI
#include "Draw.hpp"
#include <cassert>
#include <fstream>
#include <string>
using namespace surco;
int main(int argc,char** argv) {
    Portable output;
    {
        Panel editor;
        auto write=[&](int i,float v){editor.feedback(i,v);};
        editor.feedback(Surface,1);
        editor.keyEditor.choose(36,0);
        auto book=editor.book();
        editor.keyEditor.assign(book,{0,0},write);
        Draw(output,editor,{1120,800});
        auto& guide=editor.keyEditor.guide;
        assert(guide.visible&&guide.part==0);
        int x=guide.anchorX,y=guide.anchorY;
        assert(editor.down(x,y,false,write)<0);
        editor.move(x+16,y,write);
        assert(editor.up(x+16,y)<0&&editor.keyEditor.open());
        assert(book.read(book.route(36))[pm::play::X]>64);
        Draw(output,editor,{1344,960});
        assert(guide.visible&&std::abs(guide.anchorX-x-16)<3);
    }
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
    auto priorPressure=p.get(Pressure);
    type(pm::ui::dockDial(3,true).value,"33");
    assert(p.get(depthId(Pressure))==33&&p.get(Pressure)==priorPressure);
    type(pm::ui::dockDial(3,true).value,"0");
    assert(p.get(depthId(Pressure))==0);
    type(control(Pan).value,"-27");assert(p.values[Pan]==-27);
    type(control(Division).value,"1/16 t"); assert(p.values[Division]==3);
    type(control(Division).value,"16"); assert(p.values[Division]==2);
    type(control(Variation).value,"25");
    type(control(Pressure).value,"62");
    type(control(Pressure,true).value,"25");
    assert(p.get(depthId(Pressure))==25);
    type(control(Pressure,true).value,"0");
    assert(p.get(depthId(Pressure))==0);
    type(control(Pan).cc,"20");
    assert(controller(p.routes,Pan)==20&&controller(p.routes,Pressure)<0);
    click(control(Pan).cc);p.type(127,write);
    assert(controller(p.routes,Pressure)==20&&controller(p.routes,Pan)<0);
    click(pm::ui::dockArrow(1));
    assert(down(pm::ui::dockName)==first+Up);
    p.up(0,0);
    click(kit(0));
    assert(p.down(221,287,false,write)==uiTouch);
    auto before=p.values[Position];
    p.move(433,280,write);
    assert(p.values[Position]>before && p.up(433,280)==uiLift);
    p.feedback(Gesture,(1<<10)|Down);
    p.feedback(Motion,3000|(174<<12));
    Draw(output,p,{1120,800}); save("Playing");
    assert(p.pose.position>.7f && p.pose.contact>.6f);
    click(views[1]);assert(!p.pose.motion);
    click(views[0]);assert(!p.pose.threeD);
    Draw(output,p,{1120,800},true); save("Strip");
    assert(down(strip)==uiTouch);
    p.up(0,0);
    for(int i=0;i<pads;++i) {
        int note=noteFor(i);
        assert(down(pad(i))==note);
        assert(p.up(0,0)==(isRoll(note)?note+keyOff:-1));
        assert(p.letter(keys[i],true)==note);
        assert(p.letter(keys[i],true)==-1);
        assert(p.letter(keys[i],false)==(isRoll(note)?note+keyOff:-1));
    }
    assert(p.letter(' ',true)==uiStop);
    p.letter(' ',false);
    int mapping=p.book().base+p.book().keyId(first);
    p.feedback(mapping,pm::play::Route{0,6}.code());
    assert(p.letter(keys[0],true)==first);
    p.feedback(mapping,0);
    assert(p.letter(keys[0],false)==keyOff+first);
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
    // Physical coordinates survive camera transforms. The moving tool and
    // trace must not intercept picks. Exercise the actual panel gestures.
    click(kit(0)); click(modes[1]); assert(p.pose.surface && !p.visible(Lean));
    click(pm::ui::PointPad::expand); assert(p.pointPad.open);
    click(pm::ui::PointPad::shape(1,true)); assert(p.get(pointShape)==1);
    click(pm::ui::PointPad::close); assert(!p.pointPad.open);
    click(kit(1)); assert(p.pose.surface && p.visible(Lean));
    type(control(Lateral).value,"-45"); type(control(Lean).value,"80");
    assert(p.values[Lateral]==-45 && p.values[Lean]==80);
    type(control(Lean).cc,"25");
    assert(controller(p.routes,Lateral)<0 && controller(p.routes,Lean)==25);
    click(control(Lean).cc); p.type(127,write);
    assert(controller(p.routes,Lateral)==25 && controller(p.routes,Lean)==26);
    if(!p.pose.motion) click(views[1]);
    for(float yaw:{-.61f,0.f,.65f}) for(float zoom:{.8f,1.26f}) {
        p.pose.yaw=yaw; p.pose.zoom=zoom; p.pose.pitch=.12f;
        p.scene.update(p.pose);
        for(float x:{.25f,.5f,.77f}) for(float y:{-.55f,0.f,.55f}) {
            auto q=p.scene.project({x,y});
            int px=viewport.cx()+std::lround(q.x),py=viewport.cy()-std::lround(q.y);
            assert(p.down(px,py,false,write)==uiTouch);
            assert(std::abs(p.values[Position]-100*x)<1.7f && std::abs(p.values[Lateral]-100*y)<5);
            assert(p.up(px,py)==uiLift);
        }
    }
    click(views[4]);
    auto q=p.scene.project({.3f,-.2f}),z=p.scene.project({.69f,.5f});
    assert(p.down(viewport.cx()+q.x,viewport.cy()-q.y,false,write)==uiTouch);
    p.move(viewport.cx()+z.x,viewport.cy()-z.y,write);
    assert(std::abs(p.values[Position]-69)<2 && std::abs(p.values[Lateral]-50)<5);
    assert(p.up(0,0)==uiLift);
    p.feedback(Motion,0);
    p.feedback(ContactInfo,float(packSurface(0,0)));
    p.animate();
    assert(p.pose.position==0 && !p.pose.contact);
    p.feedback(Gesture,(2<<10)|(manualPad<<5));
    for(int j=0;j<=30;++j) {
        p.feedback(ContactInfo,float(packSurface(.5*std::sin(.08*j),1)));
        p.feedback(Motion,(200+j*80)|(174<<12));
        p.animate();
    }
    assert(p.pose.pathSize==24 && p.pose.load[0]==0 && p.pose.load[1]==0 && p.pose.load[2]>0);
    Draw(output,p,{1120,800});save("Rake");
    click(views[0]);
    assert(p.down(field.x,field.y,false,write)==uiTouch && p.values[Lateral]==100 && !p.values[Position]);
    p.move(field.x+field.w-1,field.y+field.h-1,write);
    assert(p.values[Lateral]==-100 && p.values[Position]==100 && p.up(0,0)==uiLift);
    click(views[1]); assert(!p.pose.motion);
    click(views[1]); Draw(output,p,{840,600});
    click(kit(2)); assert(!p.pose.surface);
    click(kit(1)); assert(p.pose.surface);
    click(modes[0]); assert(!p.pose.surface);
    std::puts("Surface projection, 2D and 3D gestures, tines, routing and profile fallback passed");
    std::puts("Portable models, menu, keyboard, pads, focus loss, holds, orbit, zoom and four window sizes passed");
}
