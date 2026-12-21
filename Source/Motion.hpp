// SPDX-License-Identifier: MIT
#pragma once
#include "Controls.hpp"
#include <numbers>
#include <pm/play/execution_model.hpp>

namespace surco::execution {
// Coordinates describe the scraper on the ridged surface. These are physical
// inputs; a technique name is never supplied to the contact solver.
enum Field { X,Y,XVar,YVar,Rotation,Shape,Velocity,VelocityVar,Fixed,
    Travel,Duration,DurationVar,Passes,Bend,Pressure,PressureVar,Angle,Lean,
    Impact,Damp,DampVar,LoadTime,UnloadTime,EndPressure,Hold,Gate,Repeat,Period,Fields };
using Spec=pm::execution::Spec;
inline constexpr Spec rawSpecs[]={
 {"Along ridges","",0,127,64,0},{"Across surface","",0,127,64,0},
 {"Along variation","%",0,100,0,0},{"Across variation","%",0,100,0,0},
 {"Area angle","deg",0,179,0,0},{"Variation shape","",0,1,0,0},
 {"Velocity","",1,127,108,1},{"Velocity variation","%",0,100,0,1},{"Velocity source","",0,1,0,1},
 {"Signed travel","%",-100,100,88,2},{"Stroke duration","ms",9,2400,360,2},
 {"Duration variation","%",0,100,0,2},{"Passes","",1,8,1,2},{"Acceleration rounding","%",0,100,52,2},
 {"Contact pressure","%",0,100,50,1},{"Pressure variation","%",0,100,0,1},
 {"Scraper angle","deg",5,85,45,1},{"Scraper lean","%",-100,100,0,1},
 {"Approach velocity","cm/s",0,200,44,1},{"Holding hand damping","%",0,100,0,3},
 {"Damping variation","%",0,100,0,3},{"Loading time","ms",0,500,18,3},
 {"Unloading time","ms",0,500,35,3},{"Remaining pressure","%",0,100,0,3},
 {"Contact hold","ms",0,2000,0,3},{"Release on note-off","",0,1,0,3},
 {"Repeat while held","",0,1,0,4},{"Repeat period","ms",20,4000,125,4}};
inline constexpr const char* areaChoices[]={"Ellipse","Rectangle"},*velocityChoices[]={"From MIDI","Fixed"},*onOff[]={"Off","On"};
inline constexpr auto specs=[] {
 std::array<Spec,Fields> s{};std::copy_n(rawSpecs,Fields,s.begin());
 for(auto p:{std::pair{X,XVar},std::pair{Y,YVar},std::pair{Velocity,VelocityVar},std::pair{Duration,DurationVar},std::pair{Pressure,PressureVar},std::pair{Damp,DampVar}})s[p.first].variation=p.second;
 s[Shape].choices=areaChoices;s[Shape].choiceCount=2;
 s[Fixed].choices=velocityChoices;s[Fixed].choiceCount=2;s[Velocity].selector=Fixed;
 for(int f:{Gate,Repeat}){s[f].choices=onOff;s[f].choiceCount=2;s[f].toggle=true;}
 return s;
}();
static_assert(std::size(specs)==Fields);
inline const char* choice(int f,int v){
 static constexpr const char* shape[]={"Ellipse","Rectangle"},*velocity[]={"From MIDI","Fixed"},*toggle[]={"Off","On"};
 if(f==Shape)return shape[std::clamp(v,0,1)];
 if(f==Fixed)return velocity[std::clamp(v,0,1)];
 if(f==Gate||f==Repeat)return toggle[std::clamp(v,0,1)];
 return nullptr;
}
inline constexpr const char* groups[]={"Placement","Contact","Trajectory","Load / release","Repeat"};
inline int variation(int f){return f==X?XVar:f==Y?YVar:f==Velocity?VelocityVar:f==Duration?DurationVar:f==Pressure?PressureVar:f==Damp?DampVar:-1;}
struct Recipe {
 double v[Fields];
 Recipe(){for(int f=0;f<Fields;f++)v[f]=specs[f].initial;}
 double operator[](int f)const{return v[f];}
 void set(int f,double value){if(f>=0&&f<Fields&&std::isfinite(value))v[f]=std::clamp(std::round(value),specs[f].lo,specs[f].hi);}
 bool enabled(int f)const{return f!=Velocity||v[Fixed];}
 void project(){}
 void samplePosition(pm::dsp::Performance& rng){
  double cx=v[X],cy=v[Y],a=v[Rotation]*std::numbers::pi/180.,c=std::cos(a),s=std::sin(a);
  double rx=v[XVar]*1.27,ry=v[YVar]*1.27;
  for(int j=0;j<32;j++){
   double u=rx?rng.draw():0,w=ry?rng.draw():0;if(!v[Shape]&&u*u+w*w>1)continue;
   double x=cx+c*u*rx-s*w*ry,y=cy+s*u*rx+c*w*ry;
   if(x<0||x>127||y<0||y>127)continue;
   v[X]=x;v[Y]=y;break;
  }
 }
 double length()const{return std::abs(v[Travel])*.01;}
 double origin()const{return std::clamp(v[X]/127.-length()*.5,0.,1.-length());}
 double position(double ms)const{
  double q=std::clamp(ms/v[Duration],0.,1.)*v[Passes];
  int pass=std::min(int(v[Passes])-1,int(q));double t=q-pass,bend=v[Bend]*.01;
  double u=t*(1-bend+bend*t*(3-2*t));
  if(bool(pass&1)!=(v[Travel]<0))u=1-u;
  return origin()+length()*u;
 }
 double pressure(double ms)const{
  if(ms<0||ms>=v[Duration]+v[Hold])return 0;
  double attack=v[LoadTime]?std::clamp(ms/v[LoadTime],0.,1.):1.;
  double end=v[Duration]+v[Hold],release=v[UnloadTime]?std::clamp((end-ms)/v[UnloadTime],0.,1.):1.;
  return v[Pressure]*.01*attack*(v[EndPressure]*.01+(1-v[EndPressure]*.01)*release);
 }
 double auditionVelocity(int midi,pm::dsp::Performance& rng)const{return rng.apply(v[Fixed]?v[Velocity]:midi,1,127,v[VelocityVar])/127.;}
};
// These names seed editable recipes only. All presets use the same equations.
inline Recipe preset(int s){
 Recipe q;
 struct Motion {double travel,duration,pressure,impact;int passes;};
 static constexpr Motion motion[]={
  {88,360,50,44,1},{-88,330,46,44,1},{26,90,50,44,1},{-26,80,47,44,1},
  {55,190,50,44,1},{-55,175,45,44,1},{11,36,60,55,1},{-11,32,55,55,1},
  {0,25,50,185,1},{7,36,35,106,1},{-7,33,33,106,1},{77,220,39,4,1},
  {49,275,50,44,2},{-17,270,38,30,6},{46,160,44,44,1},{34,100,50,44,1},
  {41,205,31,4,1},{-41,190,30,4,1},{95,550,48,4,1},{-18,115,50,44,2},{82,620,50,44,2}};
 const auto& m=motion[std::clamp(s,0,strokes-1)];q.set(Travel,m.travel);q.set(Duration,m.duration);q.set(Pressure,m.pressure);q.set(Impact,m.impact);q.set(Passes,m.passes);
 if(s==Muted){q.set(Hold,500);q.set(EndPressure,100);q.set(Pressure,90);q.set(Damp,89);}
 if(s==Swell)q.set(LoadTime,450);
 if(s==Roll){q.set(Repeat,1);q.set(Gate,1);}
 return q;
}
}
