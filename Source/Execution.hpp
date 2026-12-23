// SPDX-License-Identifier: MIT
#pragma once
#include "Motion.hpp"
#include <pm/dsp/studio.hpp>

namespace surco::execution {
// Append after every published host parameter, including the studio/model block.
constexpr int modelStart=total+int(pm::dsp::studio::count)+int(pm::dsp::studio::extension(1));
constexpr int first=modelStart+pm::model::count;
constexpr int profiles=48,importStart=21,userStart=37,layouts=13,nameWords=8;
constexpr int words=Fields+nameWords,layoutWords=128+nameWords;
constexpr int layoutStart=1+profiles*words,initialized=layoutStart+layouts*layoutWords;
constexpr int size=initialized+1,end=first+size;
static_assert(first==1066&&end==4564,"Published legacy and canonical host IDs must remain stable");
// Appended independently of the saved execution bank and its file format.
constexpr int guiroVoice=end,parameterCount=guiroVoice+1;
inline int id(int p,int f){return first+1+p*words+f;}
inline int layoutId(int l,int f){return first+layoutStart+l*layoutWords+f;}
inline float clean(int i,float v){
 if(i==guiroVoice)return std::isfinite(v)?std::clamp(std::round(v),0.f,float(std::size(guiros))):0;
 if(!std::isfinite(v)||i<first||i>=end)return 0;
 int j=i-first;
 if(j==0)return std::clamp(std::round(v),0.f,float(layouts));
 if(j==initialized)return v!=0;
 if(j<layoutStart){int f=(j-1)%words;return std::clamp(std::round(v),0.f,f<Fields?float(specs[f].hi-specs[f].lo+1):16777215.f);}
 return std::clamp(std::round(v),0.f,(j-layoutStart)%layoutWords<128?float(profiles+1):16777215.f);
}
inline void decode(const float* data,char* text){int n=0;for(int i=0;i<nameWords;i++){unsigned w=unsigned(data[i]);for(int j=0;j<3;j++,w>>=8)if((w&255)>=32&&(w&255)<127)text[n++]=char(w&255);}text[n]=0;}
struct Book:pm::play::Book {
 const float* extra;
 const float* patch;
 const char* partName(int)const{return "Scraper";}
 int profileCount()const{return profiles;}
 int layoutCount()const{return layouts;}
 // The curved ridged strip is edited in its unwrapped along/across chart.
 pm::execution::Surface surface(int,int)const{return {pm::execution::SurfaceShape::rectangle};}
 pm::execution::Schema schema(int=0)const{return {specs.data(),Fields,groups,int(std::size(groups)),{X,Y,XVar,YVar,Rotation,Shape,-1},-1,"Scraper placement, trajectory and load determine the sound."};}
 pm::execution::Preview preview(const Recipe& q)const{
  pm::execution::Preview p{"Scraper trajectory","ms","surface %",q[Duration]+q[Hold],100,{}};
  for(int j=0;j<=128;j++){double ms=p.xMax*j/128;p.points.push_back({ms,q.position(ms)*100});}return p;
 }
 std::vector<pm::execution::Preview> previews(const Recipe& q)const{
  auto trajectory=preview(q);
  pm::execution::Preview pressure{"Contact pressure","ms","load %",q[Duration]+q[Hold],100,{}};
  for(int j=0;j<=128;j++){double ms=pressure.xMax*j/128;pressure.points.push_back({ms,q.pressure(ms)*100});}
  return {trajectory,pressure};
 }
 int layout()const{return extra[0]?int(extra[0])-1:pm::play::Book::layout();}
 int routeId(int l,int n)const{return layoutId(l,n);}
 pm::play::Route routeAt(int l,int n)const{
  if(n<0||n>127||l<0||l>=layouts)return {};
  int c=int(extra[layoutId(l,n)-first]);if(c)return c==1?pm::play::Route{-2}:pm::play::Route{0,c-2};
  if(l>=5)return {};
  c=int(data[keys+l*128+n]);if(c)return c==1?pm::play::Route{-2}:pm::play::Route{0,importStart+(c-2)%16};
  if(l==0){int a=action(n);return a>=0&&a<strokes?pm::play::Route{0,a}:pm::play::Route{};}
  static constexpr int mapping[4][12]={{2,5,0,2,1,1,4,4,6,3,3,5},{0,5,1,4,0,1,2,2,3,3,6,6},{0,2,1,3,0,1,4,4,5,5,6,3},{2,3,1,5,0,4,0,1,6,2,3,4}};
  int k=n-surco::first;return k>=0&&k<12?pm::play::Route{0,importStart+mapping[l-1][k]}:pm::play::Route{};
 }
 pm::play::Route route(int n)const{return routeAt(layout(),n);}
 Recipe recipe(int p,int=0)const{
  p=std::clamp(p,0,profiles-1);
  constexpr int imported[]={Down,Up,ShortD,ShortU,Knock,Swish,Roll,Turn};
  int legacy=p>=importStart&&p<userStart?p-importStart:-1;
  Recipe q=preset(legacy>=0?imported[legacy%8]:p<strokes?p:Down);
  if(legacy>=0&&!extra[initialized]&&data[start({0,legacy})+pm::play::Gesture])q=preset(pm::play::Book::read({0,legacy})[pm::play::Gesture]);
  // Import authored old values once when the engine first renders. Once
  // initialized, retired automation is inert and canonical storage wins.
  if(!extra[initialized]){
   if((data-base)[pointShape])q.set(Shape,1);
   for(auto pair:{std::pair{X,surco::Center},std::pair{Pressure,surco::Pressure},std::pair{Angle,surco::Angle},std::pair{Lean,surco::Lean},std::pair{Damp,surco::Grip}})
    if(patch[pair.second]!=surco::defaults[pair.second])q.set(pair.first,pair.first==X?patch[pair.second]*1.27:patch[pair.second]);
   if(patch[surco::Lateral]!=0)q.set(Y,64+patch[surco::Lateral]*.63);
   if(patch[surco::Speed]!=100)q.set(Duration,q[Duration]*100/patch[surco::Speed]);
   if(patch[surco::Travel]!=100)q.set(Travel,q[Travel]*patch[surco::Travel]*.01);
   if(patch[surco::Variation]!=surco::defaults[surco::Variation]){q.set(DurationVar,patch[surco::Variation]*.2);q.set(PressureVar,patch[surco::Variation]*.2);}
   for(auto pair:{std::pair{XVar,surco::Center},std::pair{YVar,surco::Lateral},std::pair{PressureVar,surco::Pressure},std::pair{DampVar,surco::Grip},std::pair{DurationVar,surco::Speed}}){
    float amount=(data-base)[depthId(pair.second)];if(amount>0)q.set(pair.first,amount);
   }
   if(q[Repeat]&&(patch[surco::Division]!=surco::defaults[surco::Division]||patch[surco::Tempo]!=surco::defaults[surco::Tempo]))
    q.set(Period,60000/((patch[surco::Tempo]>=40?patch[surco::Tempo]:120)*stepsPerBeat[int(patch[surco::Division])]));
   if(legacy>=0){
    auto r=pm::play::Route{0,legacy};auto old=pm::play::Book::read(r);int begin=start(r);
    for(auto pair:{std::pair{X,pm::play::X},std::pair{Y,pm::play::Y},std::pair{Rotation,pm::play::Rotation},std::pair{Shape,pm::play::Shape},std::pair{Pressure,pm::play::Pressure},std::pair{PressureVar,pm::play::PressureSpread}})
     if(data[begin+pair.second])q.set(pair.first,old[pair.second]);
    if(data[begin+pm::play::SpreadX])q.set(XVar,old[pm::play::SpreadX]/1.27);
    if(data[begin+pm::play::SpreadY])q.set(YVar,old[pm::play::SpreadY]/1.27);
    if(data[begin+pm::play::Release])q.set(Duration,q[Duration]*100/(25+2.25*old[pm::play::Release]));
   }
  }
  for(int f=0;f<Fields;f++)if(float raw=extra[id(p,f)-first])q.set(f,raw-1+specs[f].lo);
  return q;
 }
 void name(pm::play::Route r,char* text)const{
  decode(extra+id(r.index,Fields)-first,text);if(*text)return;
  if(r.index<strokes)std::snprintf(text,25,"%s",strokeNames[r.index]);
  else if(r.index<userStart)pm::play::Book::name({0,r.index-importStart},text);
  else std::snprintf(text,25,"User %d",r.index-userStart+1);
 }
 bool used(int p)const{
  if(p<userStart)return true;
  for(int f=Fields;f<words;f++)if(extra[id(p,f)-first])return true;
  for(int l=0;l<layouts;l++)for(int n=0;n<128;n++)if(extra[layoutId(l,n)-first]==p+2)return true;
  return false;
 }
 bool layoutUsed(int l)const{if(l<5)return true;for(int f=0;f<layoutWords;f++)if(extra[layoutId(l,f)-first])return true;return false;}
 void layoutName(int l,char* text)const{if(l<5)std::snprintf(text,25,"%s",pm::play::layouts[l]);else decode(extra+layoutId(l,128)-first,text);}
};
inline Book book(const float* legacy,const float* extra,const float* patch){return {{pm::play::Surco,Executions::first,1,legacy+Executions::first},extra,patch};}
struct Draft {
 int note=-1,part=0,profile=0,layout=0,mode=0;Recipe recipe;bool copy=false,copyLayout=false,dirty=false,silent=false;std::string name,layoutName,error;
 void load(Book b,int n,int){note=n;layout=b.layout();mode=b.mode();auto r=b.route(n);silent=r.silent();part=0;select(b,r.assigned()?r.index:0);copy=copyLayout=dirty=false;error.clear();char text[25];b.layoutName(layout,text);layoutName=text;}
 void select(Book b,int p){profile=std::clamp(p,0,profiles-1);recipe=b.recipe(profile);char text[25];b.name({0,profile},text);name=text;dirty=true;}
 void edit(int f,double value){recipe.set(f,value);dirty=true;}
 void place(double x,double y){recipe.set(X,x);recipe.set(Y,y);dirty=true;}
 void assign(Book b,int,int p){part=0;if(p!=profile)select(b,p);dirty=true;}
 template<class Fn>void affected(Book b,Fn fn)const{if(!copy)for(int l=0;l<layouts;l++)if(b.layoutUsed(l))for(int n=0;n<128;n++){auto r=b.routeAt(l,n);if(r.assigned()&&r.index==profile)fn(l,n,0);}}
 template<class Write>bool save(Book b,Write write){
  error.clear();int p=profile,l=layout;
  if(note<0||note>127||layout<0||layout>=layouts){error="Select a layout and MIDI key";return false;}
  if(copy){
   if(!pm::execution::validName(name)){error="Enter a profile name (1-24 characters)";return false;}
   char text[25];for(int j=0;j<profiles;j++)if(b.used(j)){b.name({0,j},text);if(name==text){error="Profile name already exists";return false;}}
   p=-1;for(int j=userStart;j<profiles;j++)if(!b.used(j)){p=j;break;}if(p<0){error="All user profiles are in use";return false;}
  }
  if(copyLayout){
   if(!pm::execution::validName(layoutName)){error="Enter a layout name";return false;}
   char text[25];for(int j=0;j<layouts;j++)if(b.layoutUsed(j)){b.layoutName(j,text);if(layoutName==text){error="Layout name already exists";return false;}}
   l=-1;for(int j=5;j<layouts;j++)if(!b.layoutUsed(j)){l=j;break;}if(l<0){error="All user layouts are in use";return false;}
  }
  pm::execution::WritePlan plan;
  auto put=[&](int where,const std::string& s){for(int i=0;i<nameWords;i++){unsigned w=0;for(int j=0;j<3;j++)if(i*3+j<int(s.size()))w|=unsigned(s[i*3+j])<<(8*j);plan(where+i,w);}};
  if(copyLayout){for(int n=0;n<128;n++){auto r=b.routeAt(layout,n);plan(layoutId(l,n),r.assigned()?r.index+2:r.silent()?1:0);}put(layoutId(l,128),layoutName);}
  if(!silent){for(int f=0;f<Fields;f++)plan(id(p,f),recipe[f]-specs[f].lo+1);if(copy)put(id(p,Fields),name);}
  plan(b.base+pm::play::Book::modeId,mode);plan(layoutId(l,note),silent?1:p+2);plan(first,l+1);
  plan.commit(write);dirty=false;return true;
 }
};
struct Audition {Recipe recipe;int velocity=108;};
}
