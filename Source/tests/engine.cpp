// SPDX-License-Identifier: MIT
#include "Engine.hpp"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace surco;
namespace ex=surco::execution;
using Samples=std::vector<float>;
Samples render(Engine& e,int note=36,int velocity=108,int frames=24000,int block=113,int off=-1,double rate=48000){
 Samples result(frames*2);
 for(int pos=0;pos<frames;pos+=block){
  unsigned n=std::min(block,frames-pos);std::vector<float> l(n),r(n);float* out[]={l.data(),r.data()};std::vector<Event> events;
  if(!pos)events.push_back({0,3,{0x90,uint8_t(note),uint8_t(velocity)}});
  if(off>=pos&&off<pos+int(n))events.push_back({unsigned(off-pos),3,{0x80,uint8_t(note),0}});
  e.render(out,n,events.data(),events.size(),rate);
  for(unsigned j=0;j<n;j++)for(int c=0;c<2;c++){float v=out[c][j];assert(std::isfinite(v)&&std::abs(v)<=1);result[(pos+j)*2+c]=v;}
 }return result;
}
double energy(const Samples& a){double sum=0;for(float v:a)sum+=v*v;return sum;}
double diff(const Samples& a,const Samples& b){double sum=0;for(unsigned i=0;i<a.size();i++)sum+=std::abs(a[i]-b[i]);return sum;}
void set(Engine& e,int f,double v){e.set(ex::id(0,f),float(v-ex::specs[f].lo+1));}
void ownership(){
 Engine base;base.prepareProfiles();auto ref=render(base);assert(energy(ref)>1e-5);
 for(int id=0;id<total;id++)if(retired(id)){Engine e;e.prepareProfiles();e.set(id,isMap(id)?120:id==pointShape?1:id>=depthStart?100:specs[id].hi);assert(diff(ref,render(e))==0);}
 for(int id:{Pitch,Ridges,Body,Rasp,Pan,Master,Model,Tool}){Engine e;e.prepareProfiles();e.set(id,id==Model?2:id==Tool?2:id==Master?-24:specs[id].lo);assert(diff(ref,render(e))>.01);}
 Engine a,b;a.set(Tempo,65);b.set(Tempo,173);assert(diff(render(a,30),render(b,30))>.01);
 Engine migrated;migrated.set(Pressure,80);migrated.set(Speed,200);migrated.set(pointShape,1);migrated.prepareProfiles();
 assert(migrated.get(ex::id(0,ex::Pressure))==81);assert(migrated.get(ex::id(0,ex::Duration))==172);assert(migrated.get(ex::id(0,ex::Shape))==2);
 migrated.set(Pressure,1);migrated.prepareProfiles();assert(migrated.get(ex::id(0,ex::Pressure))==81);
 std::puts("Retained-control response, retired-control inertness and one-time authored-state migration passed");
}
void physical(){
 Engine base;base.prepareProfiles();auto ref=render(base);
 for(auto [f,v]:{std::pair{ex::X,25.},std::pair{ex::Y,10.},std::pair{ex::Travel,-35.},std::pair{ex::Duration,120.},std::pair{ex::Passes,3.},std::pair{ex::Bend,0.},std::pair{ex::Pressure,10.},std::pair{ex::Angle,10.},std::pair{ex::Impact,150.},std::pair{ex::Damp,70.},std::pair{ex::LoadTime,200.},std::pair{ex::UnloadTime,250.},std::pair{ex::EndPressure,80.},std::pair{ex::Hold,300.}}){Engine e;e.prepareProfiles();set(e,f,v);auto sound=render(e);if(diff(ref,sound)<=.0001)std::fprintf(stderr,"Inert field %d\n",f);assert(diff(ref,sound)>.0001);}
 Engine l,r;l.set(Tool,2);r.set(Tool,2);set(r,ex::Lean,90);assert(diff(render(l),render(r))>.01);
 Engine a,b;set(a,ex::Fixed,1);set(b,ex::Fixed,1);set(a,ex::Velocity,44);set(b,ex::Velocity,44);assert(render(a,36,20)==render(b,36,120));
 Engine low,high;assert(energy(render(low,36,20))<energy(render(high,36,120))*.2);
 Engine gate,one;set(gate,ex::Gate,1);assert(diff(render(gate,36,108,24000,113,2000),render(one,36,108,24000,113,2000))>.01);
 Engine loop,single;set(loop,ex::Repeat,1);set(loop,ex::Period,150);assert(diff(render(loop),render(single))>.01);
 Engine blockA,blockB;assert(render(blockA,36,108,24000,64)==render(blockB,36,108,24000,257));
 for(int model=0;model<=lastProfile;model++)for(int stroke=0;stroke<strokes;stroke++){Engine e;e.set(Model,model);assert(energy(render(e,first+stroke,108,4096))>1e-10);}
 for(double rate:{8000.,22050.,44100.,48000.,96000.,192000.,768000.}){Engine e;set(e,ex::Passes,8);set(e,ex::Duration,9);render(e,36,127,6000,127,-1,rate);}
 std::puts("Independent physical controls, velocity, gates, repeat, block sizes, all bodies/strokes and sample rates passed");
}
void transactions(){
 std::array<float,total> old{};std::array<float,ex::size> data{};auto patch=defaults;
 auto book=[&]{return ex::book(old.data(),data.data(),patch.data());};auto write=[&](int id,float v){if(id>=ex::first)data[id-ex::first]=v;else old[id]=v;};
 ex::Draft d;d.load(book(),36,0);auto before=data;d.edit(ex::Pressure,78);d.place(34,100);assert(data==before);
 Engine audio;audio.prepareProfiles();std::vector<float> state;for(int i=ex::first;i<ex::end;i++)state.push_back(audio.get(i));
 float selectedKey=audio.get(Gesture);
 audio.drafts.push({d.recipe,108});float l[128]{},r[128]{},*out[]={l,r};audio.render<Event>(out,128,nullptr,0,48000);assert(audio.get(Gesture)==selectedKey);for(int i=ex::first;i<ex::end;i++)assert(state[i-ex::first]==audio.get(i));
 d.load(book(),36,0);assert(d.recipe[ex::Pressure]!=78);
 old[Executions::first+pm::play::Book::keys+72]=2;assert(book().route(72).index==ex::importStart);
 d.edit(ex::Pressure,78);assert(d.save(book(),write));assert(book().recipe(0)[ex::Pressure]==78&&book().route(74).index==0);
 d.load(book(),36,0);d.copy=true;d.name="My scrape";d.edit(ex::Pressure,18);assert(d.save(book(),write));
 assert(book().route(36).index==ex::userStart&&book().route(74).index==0&&book().recipe(0)[ex::Pressure]==78&&book().recipe(ex::userStart)[ex::Pressure]==18);
 d.load(book(),36,0);d.copy=true;d.name="My scrape";before=data;assert(!d.save(book(),write)&&before==data);
 d.load(book(),36,0);d.copyLayout=true;d.layoutName="Session";assert(d.save(book(),write));assert(book().layout()==5&&book().route(36).index==ex::userStart);
 d.load(book(),36,0);d.silent=true;assert(d.save(book(),write)&&book().route(36).silent());
 auto preview=book().previews(ex::preset(Turn));assert(preview.size()==2&&preview[0].points.size()==129&&preview[1].points.size()==129);
 std::puts("Draft audition/cancel isolation, shared update, copy, duplicate rejection and layout state passed");
}
void guiroVoices(){
 static_assert(ex::guiroVoice==4564 && lastProfile==11);
 Engine e;
 e.set(Model,7);
 e.set(ex::guiroVoice,99);assert(e.get(ex::guiroVoice)==6);
 e.set(ex::guiroVoice,NAN);assert(e.get(ex::guiroVoice)==0);
 auto original=render(e);
 auto hit=[&](int velocity,int block){
  e.activate();
  return render(e,36,velocity,24000,block);
 };
 Samples previous=original;
 for(int id=1;id<=int(std::size(guiros));++id){
  e.set(ex::guiroVoice,id);
  assert(e.get(Model)==7 && e.get(ex::guiroVoice)==id);
  auto soft=hit(1,113),loud=hit(127,113);
  assert(loud==hit(127,512) && diff(loud,previous)>.01);
  assert(energy(soft)>1e-7 && energy(soft)<energy(loud));
  // The contact spectrum should change even after level matching.
  double ratio=std::sqrt(energy(loud)/energy(soft));
  for(float& sample:soft)sample*=ratio;
  assert(diff(soft,loud)>.01);
  e.set(Model,11);
  assert(loud==hit(127,113));
  e.set(Model,7);
  previous=loud;
  for(int stroke=0;stroke<strokes;++stroke){
   e.activate();
   assert(energy(render(e,first+stroke,108,4096))>1e-10);
  }
  for(double rate:{8000.,44100.,96000.,192000.,768000.}){
   e.activate();
   render(e,36,127,6000,127,-1,rate);
  }
 }
 e.set(ex::guiroVoice,0);
 assert(original==hit(108,113));
 std::puts("Guiro velocity, all gestures, host blocks, rates and original Profile restoration passed");
}
int main(){ownership();physical();guiroVoices();transactions();}
