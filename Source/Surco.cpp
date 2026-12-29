// SPDX-License-Identifier: MIT
#include "DistrhoPlugin.hpp"
#include "vendor/pulso/common/include/pm/vst3/identity.hpp"
#include "Engine.hpp"
#include <cstring>
#include <sstream>

START_NAMESPACE_DISTRHO
using namespace surco;
class Surco final : public Plugin {
    static constexpr unsigned fxCount=pm::dsp::studio::count;
    static constexpr unsigned fxStart=total;
    static constexpr unsigned modelStart=total+int(pm::dsp::studio::count)+int(pm::dsp::studio::extension(1));
    Engine engine;
    bool running=false;
    pm::midi::EventOrder<MidiEvent> midi;
public:
    Surco(): Plugin(execution::parameterCount,0,1) {
        engine.studio.options.setup(pm::model::ridge,modelStart,DISTRHO_PLUGIN_NUM_OUTPUTS>2);
    }
    void initState(uint32_t,State& state) override{
        state.key="pulsoIR";state.label="Room impulse WAV";state.hints=kStateIsFilenamePath;
    }
    void setState(const char* key,const char* value) override {
        if(!std::strcmp(key,"executionPreview")){
            execution::Audition draft;std::istringstream in(value);if(!(in>>draft.velocity)||draft.velocity<1||draft.velocity>127)return;
            for(int f=0;f<execution::Fields;f++){double x;if(!(in>>x)||!std::isfinite(x)||x<execution::specs[f].lo||x>execution::specs[f].hi)return;draft.recipe.set(f,x);}
            engine.drafts.push(draft);return;
        }
        if(!std::strcmp(key,"pulsoIR")){engine.studio.measured.load(value,getSampleRate());return;}
        if(std::strcmp(key,"stopPlayback")==0){engine.uiCommand.store(uiStop);return;}
        if(std::strcmp(key,"touchSurface")==0){
            if(value[0]=='2'){std::istringstream in(value+1);float side;if(in>>side&&std::isfinite(side))engine.uiLateral.store(std::clamp(side,-100.f,100.f));}
            else engine.uiCommand.store(value[0]=='1'?uiTouch:uiLift);
        }
    }
    const char* getLabel() const override { return DISTRHO_PLUGIN_NAME; }
    const char* getMaker() const override { return "Pulso"; }
    const char* getLicense() const override { return "MIT"; }
    const char* getName() const override {
        static const auto name = pm::vst3::display(DISTRHO_PLUGIN_NUM_OUTPUTS > 2 ? "Surco Multi" : "Surco", getVersion());
        return name.data();
    }
    int64_t getUniqueId() const override {
        return pm::vst3::id(getVersion(), DISTRHO_PLUGIN_NUM_OUTPUTS > 2);
    }
    uint32_t getVersion() const override { return d_version(1,3,0); }
#ifdef SURCO_MULTI
    void initPortGroup(uint32_t i, PortGroup& g) override {
        const char* names[]={"Body","Scraper","Room","Mic_B_1","Mic_B_2"};
        g.name=g.symbol=names[i];
    }
    void initAudioPort(bool, uint32_t i, AudioPort& p) override {
        char name[32];
        snprintf(name,sizeof name,"Output_%u",i+1);
        p.groupId=i/2;
        p.name=p.symbol=name;
    }
#endif
    void initParameter(uint32_t i, Parameter& p) override {
        if(i==execution::guiroVoice) {
            p.name="Guiro voice";p.symbol="guiro_voice";
            p.hints=kParameterIsInteger|kParameterIsAutomatable;
            p.ranges.min=p.ranges.def=0;
            p.ranges.max=std::size(guiros);
            auto* items=new ParameterEnumerationValue[std::size(guiros)+1];
            p.enumValues.values=items;p.enumValues.count=std::size(guiros)+1;
            p.enumValues.restrictedMode=true;
            for(unsigned j=0;j<=std::size(guiros);++j) {
                items[j].value=float(j);items[j].label=j?guiros[j-1].name:"Use Profile";
            }
            return;
        }
        if(i>=execution::first){
            char name[80],symbol[80];std::snprintf(name,sizeof name,"Execution storage %u",i-execution::first);std::snprintf(symbol,sizeof symbol,"physical_execution_%u",i-execution::first);
            p.name=name;p.symbol=symbol;p.hints=kParameterIsHidden|kParameterIsInteger;p.ranges.min=p.ranges.def=0;p.ranges.max=execution::clean(i,16777215);return;
        }
        if(i>=modelStart){
            auto& control=p;
#include "vendor/pulso/common/include/pm/dsp/model_parameter.inc"
        }
        if(i>=fxStart){
            auto& control=p;
            unsigned field=i-fxStart;
#include "vendor/pulso/common/include/pm/dsp/studio_parameter.inc"
            return;
        }
        auto& executionParam=p;
#include <pm/play/parameter.inc>
        if(i==pointShape){
            p.name="Point shape";p.symbol="point_shape";
            p.hints=kParameterIsHidden|kParameterIsInteger;
            p.ranges.min=p.ranges.def=0;p.ranges.max=1;
            return;
        }
        if(i>=depthStart){
            int field=Depths::source(i);
            bool map=Depths::mapping(i);
            char name[80],symbol[64];
            const char* label=specs[field].name;
            snprintf(name,sizeof name,"%s variation%s",label,map?" CC":"");
            snprintf(symbol,sizeof symbol,"depth_%d%s",field,map?"_cc":"");
            p.name=name;p.symbol=symbol;p.unit=map?"":"%";
            p.hints=kParameterIsAutomatable;
            if(map)p.hints|=kParameterIsHidden|kParameterIsInteger;
            if(retired(i)||i==Position)p.hints=kParameterIsHidden;
            p.ranges.min=p.ranges.def=0;p.ranges.max=map?120:100;
            return;
        }
        if(isMap(i)){
            const auto& target=specs[mappedControl(i)];
            char name[64],symbol[64];
            snprintf(name,sizeof name,"%s CC",target.name);
            snprintf(symbol,sizeof symbol,"%s_cc",target.symbol);
            p.name=name;p.symbol=symbol;
            p.hints=kParameterIsInteger|kParameterIsHidden|kParameterIsAutomatable;
            p.ranges.min=p.ranges.def=0;p.ranges.max=120;
            return;
        }
        const auto& s=specs[i];
        p.name=s.name; p.symbol=s.symbol; p.unit=s.unit;
        p.hints=!isInput(i) ? kParameterIsOutput|kParameterIsHidden : kParameterIsAutomatable;
        if(retired(i)||i==Position)p.hints=kParameterIsHidden;
        if (discrete(i)) {
            const unsigned choices=unsigned(s.hi)+1;
            p.hints|=kParameterIsInteger;
            auto* items=new ParameterEnumerationValue[choices];
            p.enumValues.values=items;
            p.enumValues.count=choices;
            p.enumValues.restrictedMode=true;
            for (unsigned k=0; k<choices; ++k) {
                items[k].value=float(k); items[k].label=option(i,k);
            }
        }
        p.ranges.min=s.lo; p.ranges.max=s.hi; p.ranges.def=s.initial;
    }
    float getParameterValue(uint32_t i) const override {
        if(i>=execution::first)return engine.get(i);
        if(i>=modelStart)return engine.studio.options.v[i-modelStart];
        if(i>=fxStart)return engine.studio.get(i-fxStart,fxCount);
        return engine.get(i); }
    void setParameterValue(uint32_t i, float v) override {
        if(i>=execution::first){engine.set(i,v);return;}
        if(i>=modelStart){if(i<modelStart+pm::model::fields)engine.studio.options.set(i-modelStart,v);return;}
        if(i>=fxStart){engine.studio.set(i-fxStart,v,fxCount);return;}
        engine.set(i,v); }
    void activate() override { running=false; engine.activate(); }
    void run(const float**, float** out, uint32_t frames, const MidiEvent* events, uint32_t size) override {
        // Preserve the original A/room pair indices. In one-mix mode all
        // additional buses, including the newly appended B pairs, are silent.
        for(unsigned ch=2;ch<DISTRHO_PLUGIN_NUM_OUTPUTS;++ch)std::fill_n(out[ch],frames,0.f);
        auto& time=getTimePosition();
        if (running && !time.playing) engine.endRolls();
        running=time.playing;
        const double bpm=time.bbt.valid?time.bbt.beatsPerMinute:120;
        engine.render(out,frames,midi.prepare(events,size),size,getSampleRate(),engine.studio.options.grouped(),bpm);
    }
};
Plugin* createPlugin() { return new Surco; }
END_NAMESPACE_DISTRHO

