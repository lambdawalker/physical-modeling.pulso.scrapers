// SPDX-License-Identifier: MIT
// Dry factory renders for tools/guiro_fit.py. Use 48 kHz float32 mono.
#include "Engine.hpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

int main(int argc,char** argv) {
    using namespace surco;
    constexpr int notes[]={36,37,42,43,45,46,38,39,52,53,48,54};
    constexpr int velocities[]={1,15,29,43,57,71,85,99,113,127};
    auto engine=std::make_unique<Engine>();
    std::vector<float> left(38400),right(left.size());
    float* out[]={left.data(),right.data()};
    for(int i=1;i<argc;i++) {
        int id=std::atoi(argv[i]);
        if(id<0 || id>=int(profiles.size())) return 1;
        engine->set(execution::guiroVoice,std::max(0,id-videoCount+1));
        engine->set(Model,id<videoCount?id:0);
        for(int note:notes) for(int velocity:velocities) {
            engine->activate();
            Event hit{0,3,{0x90,uint8_t(note),uint8_t(velocity)}};
            engine->render(out,left.size(),&hit,1,48000);
            if(std::fwrite(left.data(),sizeof(float),left.size(),stdout)!=left.size())return 2;
        }
    }
    return 0;
}
