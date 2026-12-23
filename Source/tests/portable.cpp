// SPDX-License-Identifier: MIT
#define SURCO_PORTABLE_UI
#include "Draw.hpp"
#include <cassert>
#include <cstdio>
#include <pm/dsp/radiation.hpp>
using namespace surco;
void microphoneGeometry(){
 namespace fx=pm::dsp::studio;
 Panel panel;auto& studio=panel.studioPanel;auto half=pm::acoustic::scraper(.5,0,true).half;
 auto check=[&](int j,double distance){
  auto placement=studio.values.place(0,j!=0);auto mic=studio.pair();pm::acoustic::Capsule capsule(placement,j?studio.values.slot[0][fx::angleB]:mic.angle);
  auto expected=capsule.radial*((capsule.surface(half)+distance)*10);auto actual=panel.pose.pickup[j].position;
  assert(panel.pose.pickup[j].active);assert(std::abs(actual.x-expected.x)<.001&&std::abs(actual.y-expected.y)<.001&&std::abs(actual.z-expected.z)<.001);
 };
 for(float distance:{4.f,24.f,120.f})for(auto direction:{std::pair{0.f,0.f},std::pair{37.f,28.f},std::pair{-70.f,-35.f}}){
  studio.values.set(fx::distance,distance);studio.values.slot[0][fx::azA]=direction.first;studio.values.slot[0][fx::elA]=direction.second;panel.cameraChanged();check(0,distance);
 }
 studio.options.set(pm::model::sources,0);panel.cameraChanged();assert(!panel.pose.pickup[0].active&&!panel.pose.pickup[1].active);
 studio.values.slot[0][fx::polarA]=2;studio.values.slot[0][fx::polarB]=3;panel.cameraChanged();check(0,120);check(1,studio.values.slot[0][fx::cmB]);
}
int main(){
 microphoneGeometry();
 for(unsigned background:{0x000000u,0xffffffu,0x111619u,0x56dfc4u}){
  assert(pm::ui::compositeRGB(0,background)==background);assert(pm::ui::compositeRGB(0xff123456,background)==0x123456);
  unsigned layer=pm::ui::blendPattern(0,0xffff0000),overlap=pm::ui::blendPattern(layer,0xff00ff00);
  assert(layer>>24==48&&overlap>>24>48&&overlap>>24<255);
  for(auto pixel:{layer,overlap})for(unsigned k=0;k<24;k+=8){unsigned expected=((pixel>>k)&255)+(((background>>k)&255)*(255-(pixel>>24))+127)/255;assert(((pm::ui::compositeRGB(pixel,background)>>k)&255)==expected);}
 }
 Portable output;Panel panel;auto write=[&](int id,float value){panel.feedback(id,value);};
 for(Canvas v:{Canvas{840,600},Canvas{1120,800},Canvas{1451,861},Canvas{2240,1600}}){Draw(output,panel,v);assert(output.screen.w<=v.w&&output.screen.h<=v.h);assert(panel.scene.pick(239,280,true)==0);}
 // Use the real menu hit boxes, including the new third column.
 for(int j=0;j<int(std::size(order));++j){
  panel.menu=0;Draw(output,panel,{1120,800});
  auto r=menuItem(j);int base=int(panel.get(Model));
  panel.down(r.cx(),r.cy(),false,write);panel.up(r.cx(),r.cy());
  assert(panel.menu==-1 && panel.values[Model]==order[j]);
  assert(panel.get(Model)==(order[j]<videoCount?order[j]:base));
  assert(panel.get(execution::guiroVoice)==std::max(0,order[j]-videoCount+1));
 }
 panel.feedback(execution::guiroVoice,6);panel.feedback(Model,11);
 assert(panel.values[Model]==17 && panel.get(Model)==11);
 panel.feedback(execution::guiroVoice,0);assert(panel.values[Model]==11);
 panel.feedback(Model,0);panel.feedback(Surface,0);panel.keyEditor.choose(36,0);panel.keyEditor.ensure(panel.book());
 double original=panel.book().recipe(0)[execution::Pressure];panel.keyEditor.draft.edit(execution::Pressure,89);assert(panel.book().recipe(0)[execution::Pressure]==original);
 for(int page=0;page<5;page++){panel.keyEditor.page=page;Draw(output,panel,{1120,800});}
 assert(panel.book().surface(0,0).shape==pm::execution::SurfaceShape::rectangle);
 assert(panel.book().schema().position.face<0);
 panel.keyEditor.page=0;panel.keyEditor.draft.edit(execution::Shape,1);
 auto saved=std::vector<float>(std::begin(panel.executionData),std::end(panel.executionData));auto savedPatch=panel.values;
 auto assertSaved=[&]{assert(saved==std::vector<float>(std::begin(panel.executionData),std::end(panel.executionData)));assert(savedPatch==panel.values);};
 auto physical=panel.keyEditor.pad.tool(3);panel.down(physical.cx(),physical.cy(),false,write);panel.up(physical.cx(),physical.cy());assert(!panel.keyEditor.physicalShape&&panel.keyEditor.draft.recipe[execution::Shape]==1);assertSaved();
 auto chart=panel.keyEditor.surfaceMap(panel.book());auto uv=chart.inverse(.23,.71);assert(std::abs(uv.x-.23)<1e-12&&std::abs(uv.y-.71)<1e-12);
 panel.down(physical.cx(),physical.cy(),false,write);panel.up(physical.cx(),physical.cy());assert(panel.keyEditor.physicalShape&&panel.keyEditor.draft.recipe[execution::Shape]==1);assertSaved();
 panel.keyEditor.sceneEdit=true;Draw(output,panel,{1120,800});assert(panel.keyEditor.guide.visible&&!panel.pose.surface);
 float previousZoom=panel.pose.zoom;panel.down(views[3].cx(),views[3].cy(),false,write);assert(panel.pose.zoom>previousZoom&&panel.keyEditor.open());Draw(output,panel,{1120,800});
 int x=panel.keyEditor.guide.anchorX,y=panel.keyEditor.guide.anchorY;
 assert(panel.down(x,y,false,write)<0&&panel.keyEditor.audition);assert(panel.keyEditor.draft.recipe[execution::Pressure]==89);assertSaved();
 panel.keyEditor.audition=false;double clickedX=panel.keyEditor.draft.recipe[execution::X];panel.move(x+12,y,write);panel.up(x+12,y);assert(!panel.keyEditor.audition&&panel.keyEditor.draft.recipe[execution::X]!=clickedX);assert(panel.keyEditor.open()&&panel.book().recipe(0)[execution::Pressure]==original);assertSaved();
 double draftX=panel.keyEditor.draft.recipe[execution::X],draftY=panel.keyEditor.draft.recipe[execution::Y];
 panel.down(x-12,y,true,write);assert(panel.keyEditor.audition&&panel.keyEditor.draft.recipe[execution::X]==draftX&&panel.keyEditor.draft.recipe[execution::Y]==draftY);panel.keyEditor.audition=false;panel.up(x-12,y);assertSaved();
 assert(panel.scene.pick(viewport.x+1,viewport.y+1,true)<0);panel.down(viewport.x+1,viewport.y+1,false,write);assert(!panel.keyEditor.audition);panel.up(viewport.x+1,viewport.y+1);assertSaved();
 assert(panel.keyEditor.draft.save(panel.book(),write));assert(panel.book().recipe(0)[execution::Pressure]==89);panel.keyEditor.cancel();assert(!panel.keyEditor.open());
 saved=std::vector<float>(std::begin(panel.executionData),std::end(panel.executionData));savedPatch=panel.values;
 panel.ensurePreview();auto source=panel.previewRecipe;auto previewMap=panel.previewPad.plot();
 panel.down(previewMap.x+40,previewMap.y+100,false,write);panel.up(0,0);
 assert(panel.previewRecipe[execution::X]!=source[execution::X]);assertSaved();
 auto previewX=panel.previewRecipe[execution::X],previewY=panel.previewRecipe[execution::Y];
 {pm::ui::DialModifiers shift(true);panel.down(previewMap.cx(),previewMap.cy(),false,write);}
 panel.move(previewMap.cx()+30,previewMap.cy()-15,write);panel.up(0,0);
 assert(panel.previewRecipe[execution::XVar]==std::round(3000./previewMap.w)&&panel.previewRecipe[execution::YVar]==std::round(1500./previewMap.h));
 assert(panel.previewRecipe[execution::X]==previewX&&panel.previewRecipe[execution::Y]==previewY);assertSaved();
 panel.down(previewVelocityBox.cx(),previewVelocityBox.cy(),false,write);panel.type('4',write);panel.type('5',write);panel.type(13,write);assert(panel.previewVelocity==45);assertSaved();
 auto settings=panel.previewPad.tool(2);panel.down(settings.cx(),settings.cy(),false,write);panel.up(0,0);auto angle=panel.previewPad.dial(2).knob;
 panel.down(angle.cx(),angle.cy(),false,write);panel.move(angle.cx(),angle.cy()-56,write);panel.up(0,0);assert(panel.previewRecipe[execution::Rotation]==63);assertSaved();
 auto close=panel.previewPad.closeBox();panel.down(close.cx(),close.cy(),false,write);panel.up(0,0);
 auto shape=panel.previewPad.tool(0);panel.down(shape.cx(),shape.cy(),false,write);panel.up(0,0);assert(panel.previewRecipe[execution::Shape]==0);
 auto physicalMain=panel.previewPad.tool(3);panel.down(physicalMain.cx(),physicalMain.cy(),false,write);panel.up(0,0);assert(!panel.previewPad.physical&&panel.previewRecipe[execution::Shape]==0);assertSaved();
 panel.down(previewMap.cx(),previewMap.cy(),true,write);panel.up(0,0);assert(panel.surfaceAudition&&panel.surfaceVelocity==45);
 assert(std::equal(std::begin(panel.surfaceRecipe.v),std::end(panel.surfaceRecipe.v),std::begin(panel.previewRecipe.v)));panel.surfaceAudition=false;assertSaved();
 panel.chosen=Up;panel.ensurePreview();assert(panel.previewRecipe[execution::Travel]<0&&panel.previewRecipe[execution::Rotation]!=63);
 panel.chosen=Down;panel.ensurePreview();assert(panel.previewRecipe[execution::Pressure]==89&&panel.previewRecipe[execution::X]==source[execution::X]);assertSaved();
 panel.feedback(execution::id(0,execution::Pressure),61);panel.ensurePreview();assert(panel.previewRecipe[execution::Pressure]==60);
 float positionBefore=panel.get(Position);assert(panel.down(x,y,false,write)==uiTouch);panel.move(x+20,y,write);assert(panel.get(Position)!=positionBefore);assert(panel.up(x+20,y)==uiLift);
 auto oldEdit=panel.keyboard().configure(36);panel.down(oldEdit.cx(),oldEdit.cy(),false,write);assert(!panel.keyEditor.open());panel.up(oldEdit.cx(),oldEdit.cy());
 auto key=panel.keyboard().keys[36].rect;panel.down(key.cx(),key.y+key.h-4,false,write);panel.hold(Clock::now()+std::chrono::milliseconds(600));assert(panel.keyEditor.open()&&panel.keyEditor.note==36);panel.keyEditor.cancel();panel.up(key.cx(),key.cy());
 auto oldQuick=pm::ui::dockDial(1).knob;panel.down(oldQuick.cx(),oldQuick.cy(),false,write);assert(panel.drag<0);panel.up(oldQuick.cx(),oldQuick.cy());
 for(int id:assignable)assert(panel.visible(id));
 for(int id:{Center,Pressure,Speed,Travel,Angle,Grip,Variation,Division,Lateral,Lean,Room})assert(!panel.visible(id));
 panel.chosen=Down;assert(panel.down(viewport.cx(),viewport.cy(),true,write)<0&&panel.surfaceAudition);panel.up(0,0);assert(panel.letter('q',true)==first+Down);panel.blur([](int){});
 Draw(output,panel,{1120,800});std::puts("Native grouped profiles, physical graphs, scene drafts, audition, retired visibility and all shapes/sizes passed");
}
