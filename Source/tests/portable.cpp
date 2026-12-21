// SPDX-License-Identifier: MIT
#define SURCO_PORTABLE_UI
#include "Draw.hpp"
#include <cassert>
#include <cstdio>
using namespace surco;
int main(){
 Portable output;Panel panel;auto write=[&](int id,float value){panel.feedback(id,value);};
 for(Canvas v:{Canvas{840,600},Canvas{1120,800},Canvas{1451,861},Canvas{2240,1600}}){Draw(output,panel,v);assert(output.screen.w<=v.w&&output.screen.h<=v.h);assert(panel.scene.pick(239,280,true)==0);}
 for(int m=0;m<=lastProfile;m++){panel.feedback(Model,m);Draw(output,panel,{1120,800});}
 panel.feedback(Model,0);panel.feedback(Surface,1);panel.keyEditor.choose(36,0);panel.keyEditor.ensure(panel.book());
 double original=panel.book().recipe(0)[execution::Pressure];panel.keyEditor.draft.edit(execution::Pressure,89);assert(panel.book().recipe(0)[execution::Pressure]==original);
 for(int page=0;page<5;page++){panel.keyEditor.page=page;Draw(output,panel,{1120,800});}
 panel.keyEditor.sceneEdit=true;Draw(output,panel,{1120,800});assert(panel.keyEditor.guide.visible);
 float previousZoom=panel.pose.zoom;panel.down(views[3].cx(),views[3].cy(),false,write);assert(panel.pose.zoom>previousZoom&&panel.keyEditor.open());Draw(output,panel,{1120,800});
 int x=panel.keyEditor.guide.anchorX,y=panel.keyEditor.guide.anchorY;
 assert(panel.down(x,y,false,write)<0);panel.move(x+12,y,write);panel.up(x+12,y);assert(panel.keyEditor.open()&&panel.book().recipe(0)[execution::Pressure]==original);
 panel.down(x,y,true,write);assert(panel.keyEditor.audition);panel.keyEditor.audition=false;
 assert(panel.keyEditor.draft.save(panel.book(),write));assert(panel.book().recipe(0)[execution::Pressure]==89);panel.keyEditor.cancel();assert(!panel.keyEditor.open());
 for(int id:assignable)assert(panel.visible(id));
 for(int id:{Center,Pressure,Speed,Travel,Angle,Grip,Variation,Division,Lateral,Lean,Room})assert(!panel.visible(id));
 panel.chosen=Down;assert(panel.down(viewport.cx(),viewport.cy(),true,write)<0&&panel.surfaceAudition);panel.up(0,0);assert(panel.letter('q',true)==first+Down);panel.blur([](int){});
 Draw(output,panel,{1120,800});std::puts("Native grouped profiles, physical graphs, scene drafts, audition, retired visibility and all shapes/sizes passed");
}
