// SPDX-License-Identifier: MIT
#pragma once
#include <pm/play/execution.hpp>
#include <pm/dsp/performance.hpp>
#include "Guiros.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace surco {
// Editor commands never consume a playable MIDI note.
constexpr int uiStop=256,uiTouch=257,uiLift=385;
constexpr int maxSlots=2, first=36, stop=35, phrase=30, manual=60;
constexpr const char* parts[]={"Body","Scraper"};
enum Stroke { Down, Up, ShortD, ShortU, MidD, MidU, ChipD, ChipU,
              Knock, TipD, TipU, Swish, Turn, Tremolo, Muted, Roll,
              BrushD, BrushU, Swell, ShortTurn, LongTurn, strokes };
constexpr const char* strokeNames[]={
    "Down","Up","Short D","Short U","Mid D","Mid U","Cut D","Cut U",
    "Knock","Tip D","Tip U","Swish","Turn","Flutter","Muted","Roll",
    "Brush D","Brush U","Swell","Flip","Long turn"
};
constexpr const char* grooves[]={"Salsa","Cha cha","Bolero","Merengue","Cumbia"};
constexpr char keys[]="qwertyuiasdfghjkoplnmzxcvb";
constexpr int pads=strokes+int(std::size(grooves));
constexpr int manualPad=pads;
constexpr int noteFor(int n) {return n<strokes?first+n:phrase+n-strokes;}
constexpr int action(int key) {
    if(key==73) return ShortD; // GM
    if(key==74) return Down;
    if(key>=phrase && key<stop) return strokes+key-phrase;
    return key>=first && key<first+strokes ? key-first : -1;
}
constexpr bool isRoll(int n) {return n==first+Roll || (n>=phrase && n<stop) || n==manual;}
constexpr const char* padName(int i) {return i<strokes?strokeNames[i]:grooves[i-strokes];}
enum ParameterId {
    Pitch, Ridges, Grip, Center, Pressure, Speed, Travel, Angle,
    Body, Rasp, Pan, Variation, Division, Tempo, Room, Master,
    Model, Tool, Position, count, Gesture=count, Motion, mapStart,
    // All existing host IDs, including the hidden assignments, are fixed.
    Surface=mapStart+Model, Lateral, Lean, ContactInfo, lateralMap, leanMap, depthStart
};
using Depths=pm::dsp::DepthBank<depthStart,1,Pitch,Grip,Center,Pressure,Speed,Travel,Angle,Body,Rasp,Pan,Lateral,Lean>;
constexpr int pointShape=Depths::end;
using Executions=pm::play::Library<pm::play::Surco,pointShape+1>;
constexpr int total=Executions::end;
constexpr int depthId(int i){return Depths::id(i);}

constexpr const char* tools[]={"Matched","Wood stick","Steel comb","Wire brush","Nylon pick"};
constexpr const char* divisions[]={"1/8","1/8 T","1/16","1/16 T","1/32"};
constexpr int stepsPerBeat[]={2,3,4,6,8};
struct Spec {
    const char *name, *symbol, *unit;
    float lo, hi, initial;
};
// Keep the original Profile parameter's normalized range intact. The editor
// merges its eleven intervals and the additional Guiro voice choices.
constexpr int videoCount=std::size(videoProfiles);
constexpr float lastProfile=videoCount-1;
constexpr auto profiles=[] {
    std::array<Profile,videoCount+std::size(guiros)> all{};
    std::copy_n(videoProfiles,videoCount,all.begin());
    std::copy_n(guiros,std::size(guiros),all.begin()+videoCount);
    return all;
}();
constexpr int instrumentId(int base,int voice) {return voice?videoCount+voice-1:base;}
constexpr Spec originalSpecs[]={
    {"Pitch","pitch","st",-7,7,0}, {"Ridges","ridges","%",50,160,100},
    {"Damping","grip","%",0,100,0}, {"Center","center","%",0,100,50},
    {"Pressure","pressure","%",0,100,50}, {"Speed","speed","%",25,250,100},
    {"Length","travel","%",15,120,100}, {"Angle","angle","deg",5,85,45},
    {"Body level","body","%",0,150,100}, {"Scraper level","rasp","%",0,150,100},
    {"Pan","pan","%",-100,100,0}, {"Humanize","variation","%",0,100,38},
    {"Roll rate","division","",0,4,2}, {"Tempo","tempo","bpm",39,240,39},
    {"Room","room","%",0,100,10}, {"Output","output","dB",-36,6,-3},
    {"Profile","model","",0,lastProfile,0}, {"Scraper type","tool","",0,4,0},
    {"Scrape position","position","%",0,100,50},
    {"Gesture","gesture","",0,16777215,0}, {"Movement","movement","",0,16777215,0}
};
static_assert(std::size(originalSpecs)==mapStart && std::size(strokeNames)==strokes && sizeof(keys)==pads+1);
static_assert(Gesture==19 && mapStart==21 && Surface==37);
constexpr auto specs=[] {
    std::array<Spec,total> s{};
    std::copy_n(originalSpecs,mapStart,s.begin());
    s[Surface]={"Playing mode","surface","",0,1,0};
    s[Lateral]={"Placement Y","lateral","%",-100,100,0};
    s[Lean]={"Wrist lean","lean","%",-100,100,0};
    s[ContactInfo]={"Surface motion","surface_motion","",0,16777215,0};
    return s;
}();
constexpr bool isMap(unsigned i) {return (i>=mapStart && i<Surface) || i==lateralMap || i==leanMap;}
constexpr bool isInput(unsigned i) {return i<count || (i>=Surface && i<=Lean);}
constexpr int mapId(int i) {return i==Lateral?lateralMap:i==Lean?leanMap:mapStart+i;}
constexpr int mappedControl(int i) {return i==lateralMap?Lateral:i==leanMap?Lean:i-mapStart;}
constexpr bool executionControl(int i){
    return i==Grip||i==Center||i==Pressure||i==Speed||i==Travel||i==Angle||i==Variation||i==Division||i==Lateral||i==Lean;
}
constexpr bool retired(unsigned i){
    if(executionControl(int(i))||i==pointShape||i==Room)return true;
    if(i>=depthStart&&i<Depths::end)return executionControl(Depths::source(i));
    if(isMap(i))return executionControl(mappedControl(i));
    return false;
}
constexpr std::array<int,7> assignable={Pitch,Ridges,Body,Rasp,Pan,Tempo,Master};
// Index by host parameter ID, leaving gaps for readbacks and CC assignments.
// Route codes 1..120 represent CC0..119. Zero restores the default.
using Routes=std::array<int,Lean+1>;
inline int controller(const Routes& routes,int i,int last=Lean) {
    if(i>last) return -1;
    if(routes[i]) return routes[i]-1;
    int cc=-1;
    if(cc>=0) for(int j:assignable)
        if(j<=last && routes[j]==cc+1) return -1;
    return cc;
}
using Patch=std::array<float,Lean+1>;
constexpr Patch defaults=[] {
    Patch p{};
    for(int i=0;i<=Lean;++i) if(isInput(i)) p[i]=specs[i].initial;
    return p;
}();
constexpr bool supportsSurface(int profile) {
    auto shape=profiles[profile].shape;
    return shape==Shape::Gourd || shape==Shape::Slim;
}
constexpr bool surfaceEnabled(const Patch& p) {return p[Surface]!=0 && supportsSurface(int(p[Model]));}
constexpr float ccValue(int i,int v) {
    if(i==Lateral || i==Lean) return (v-64)*(100.f/(v<64?64:63));
    const auto& s=specs[i];
    return s.lo+v*((s.hi-s.lo)/127.f);
}
struct Kit { const char* name; int model; };
constexpr Kit kits[]={
    {"Cuban",0},{"Boricua",1},{"Merengue",2},{"Resin",5},{"Fish",7},{"Reco",9}
};
constexpr bool discrete(unsigned i){return i==Division || i==Model || i==Tool || i==Surface;}
constexpr const char* option(int i,int n) {
    return i==Surface?(n?"Surface":"Classic"):i==Division?divisions[n]:i==Tool?tools[n]:profiles[n].name;
}
constexpr int ridges(const Patch& p) {
    return int(profiles[int(p[Model])].grooves*p[Ridges]*.01f+.5f);
}
constexpr int prongs(const Patch& p) {
    constexpr int teeth[]={0,1,7,10,1};
    return p[Tool]==0 ? profiles[int(p[Model])].tines : teeth[int(p[Tool])];
}
// A hidden Surface assignment cannot take a controller away from a
// Classic body or from the single stick when changing tools mid-phrase.
constexpr int lastAssignable(const Patch& p) {
    if(!surfaceEnabled(p)) return Master;
    return prongs(p)>1?Lean:Lateral;
}
inline float clean(unsigned i,float v) {
    if(i>=Executions::first)return i<total?Executions::clean(i,v):0;
    if(i==pointShape)return std::isfinite(v)?std::clamp(std::round(v),0.f,1.f):0;
    if(i>=depthStart)return Depths::clean(i,v);
    if(i>=total) return 0;
    if(isMap(i)) return std::isfinite(v)?std::clamp(std::round(v),0.f,120.f):0;
    const auto& s=specs[i];
    v=std::isfinite(v)?std::clamp(v,s.lo,s.hi):s.initial;
    return discrete(i) || i==Tempo?std::round(v):v;
}
struct Event { uint32_t frame, size; uint8_t data[3]; };
} // namespace surco

