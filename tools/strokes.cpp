// SPDX-License-Identifier: MIT
// Input rows: profile, damping, MIDI note, speed, length, velocity, hold in ms.
// Stream 4 consecutive dry 48 kHz mono float renders per row (native endian).
#include "Engine.hpp"
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

using namespace surco;
int main(int argc,char** argv) {
    bool shallow=argc==2 && std::strcmp(argv[1],"--shallow")==0;
    if(argc>1 && !shallow) return 1;
    int model, grip, note, speed, length, velocity, hold;
    auto synth=std::make_unique<Engine>();
    std::vector<float> a(96000),b(96000);
    float* out[]={a.data(),b.data()};
    while(std::scanf("%d%d%d%d%d%d%d",&model,&grip,&note,&speed,&length,&velocity,&hold)==7) {
        if(model<0 || model>lastProfile || note<first || note>=first+strokes ||
           velocity<1 || velocity>127 || hold<1 || hold>=2000) return 2;
        synth->activate();
        synth->set(Room,0); synth->set(Model,model); synth->set(Grip,grip);
        if(shallow) synth->set(Angle,model==2?27:model==3?22:45);
        synth->set(Speed,speed); synth->set(Travel,length);
        Event events[]={{0,3,{0xb0,24,127}}, {0,3,{0x90,uint8_t(note),uint8_t(velocity)}},
                        {unsigned(48*hold),3,{0x80,uint8_t(note),0}}};
        for(int i=0;i<4;++i) {
            synth->render(out,unsigned(a.size()),events,3,48000);
            if(std::fwrite(a.data(),sizeof(float),a.size(),stdout)!=a.size()) return 3;
        }
    }
    return std::feof(stdin)?0:1;
}
