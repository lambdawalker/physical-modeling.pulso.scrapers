// SPDX-License-Identifier: MIT
// Offline companion to Demos/surface.py. Emit the two dry stems, interleaved.
#include "Engine.hpp"
#include <cstdio>
#include <vector>
using namespace surco;
int main() {
    int profile,side,lean,angle,pressure;
    while(std::scanf("%d%d%d%d%d",&profile,&side,&lean,&angle,&pressure)==5) {
        Engine e;
        e.set(Model,profile);
        e.set(Surface,side>=0);
        e.set(Angle,angle);
        e.set(Variation,0); e.set(Room,0); e.set(Master,-12);
        std::vector<Event> events;
        auto cc=[&](unsigned ms,int number,int v) {
            events.push_back({ms*48,3,{0xb0,uint8_t(number),uint8_t(v)}});
        };
        cc(0,20,pressure);
        if(side>=0) { cc(0,25,side); cc(0,26,lean); }
        for(int i=0;i<=100;++i) cc(100+i*4,1,12+i);
        constexpr int frames=36000;
        static float samples[6][frames],dry[frames][2];
        float* outputs[6];
        for(int j=0;j<6;++j) outputs[j]=samples[j];
        e.render(outputs,frames,events.data(),events.size(),48000,true);
        for(int i=0;i<frames;++i) {
            dry[i][0]=samples[0][i];
            dry[i][1]=samples[2][i];
        }
        if(std::fwrite(dry,sizeof dry,1,stdout)!=1) return 1;
    }
}
