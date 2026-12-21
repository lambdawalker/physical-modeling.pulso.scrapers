// SPDX-License-Identifier: MIT
#include "DistrhoUI.hpp"
#include "vendor/pulso/common/include/pm/ui/studio.hpp"
#include "Draw.hpp"
#include <sstream>
#ifdef PULSO_BROWSER_UI
#include "studio-panels.hpp"
#include "execution-editor.hpp"
#include "surface-map.hpp"
#endif

START_NAMESPACE_DISTRHO
using namespace surco;
class Editor final : public UI {
    Panel panel;
    Clock::time_point next{};
    int editing=-1;
    bool tracing=false;
    Canvas view() const { return {int(getWidth()),int(getHeight())}; }
    void finish() {
        if (editing>=0) editParameter(editing,false);
        if(tracing) {
            editParameter(Position,false); editParameter(Lateral,false);
            tracing=false;
        }
        editing=-1;
    }
    void write(int i,float v) {
        if(i>=execution::first){v=execution::clean(i,v);if(panel.get(i)==v)return;editParameter(i,true);panel.feedback(i,v);setParameterValue(i,v);editParameter(i,false);return;}
        v=clean(i,v);
        if (panel.get(i)==v) return;
        if(panel.drag==Position && panel.pose.surface && (i==Lateral || i==Position)) {
            if(!tracing) {
                editParameter(Position,true); editParameter(Lateral,true);
                tracing=true;
            }
        } else if (editing!=i) {
            finish(); editParameter(i,true); editing=i;
        }
        panel.feedback(i,v);
        if(i==Lateral&&panel.drag==Position){std::string command="2 "+std::to_string(v);setState("touchSurface",command.c_str());}
        setParameterValue(i,v);
        if (panel.drag<0) finish();
    }
    bool play(int note) {
        if (note<0) return false;
        if(note==uiStop){setState("stopPlayback","1");return true;}
        if(note==uiTouch||note==uiLift){setState("touchSurface",note==uiTouch?"1":"0");return true;}
        if(note>=keyOff) sendNote(0,note-keyOff,0);
        else {
            sendNote(0,note,108);
            if(!panel.sustained(note)) sendNote(0,note,0);
        }
        return true;
    }

    void flushAudition(){
        if(panel.surfaceAudition){panel.surfaceAudition=false;std::ostringstream out;out<<panel.surfaceVelocity;for(double x:panel.surfaceRecipe.v)out<<" "<<x;setState("executionPreview",out.str().c_str());}
        if(!panel.keyEditor.audition)return;
        panel.keyEditor.audition=false;panel.keyEditor.ensure(panel.book());
        std::ostringstream out;out<<108;for(double x:panel.keyEditor.draft.recipe.v)out<<" "<<x;
        setState("executionPreview",out.str().c_str());
    }
    int studioEdit=-1;
    void endStudio(){
        if(studioEdit>=0)editParameter(studioEdit,false);
        studioEdit=-1;
    }
    void writeStudio(int i,float v){
        if(studioEdit!=i){endStudio();editParameter(i,true);studioEdit=i;}
        parameterChanged(i,v);setParameterValue(i,v);
        if(panel.studioPanel.drag<0)endStudio();
    }
    void parameterChanged(uint32_t i,float v) override {
        if(i>=execution::first){panel.feedback(i,v);repaint();return;}
        auto& model=panel.studioPanel;
        if(model.modelChange(i,v)){
            if(i==unsigned(model.options.base+pm::model::polar)||i==unsigned(model.options.base+pm::model::sources))panel.cameraChanged();
            if(i<unsigned(model.options.base+pm::model::fields)||model.open){panel.dirty=true;repaint();}
            return;
        }
        if(i>=total){
            panel.studioPanel.values.set(i-total,v);panel.cameraChanged();
            panel.dirty=true;repaint();return;
        }
        panel.feedback(i,v);
    }
    void uiFocus(bool focus,CrossingMode) override {
        if(!focus){endStudio();panel.studioPanel.blur();}
        if (!focus) { finish(); panel.blur([this](int note){play(note);}); }
    }
    bool onKeyboard(const KeyboardEvent& e) override {
        if(e.press&&!panel.input.active()&&panel.stripVisible()&&
           !(e.mod&(kModifierControl|kModifierAlt|kModifierSuper))&&
           panel.studioPanel.key(panel.pose,panel.pose.threeD,e.key==kKeyHome,
               pm::ui::editorKey(e.key,kKeyPad0,kKeyPad1,kKeyPadEnter,kKeyPadDecimal,kKeyPadSubtract),
               [this](int i,float v){writeStudio(i,v);})){
            panel.cameraChanged();repaint();return true;
        }
        if (e.press && (e.mod&(kModifierAlt|kModifierControl|kModifierSuper))) return false;
        if((panel.input.active()||panel.keyEditor.open())&&e.press){
            panel.type(pm::ui::editorKey(e.key,kKeyPad0,kKeyPad1,kKeyPadEnter,kKeyPadDecimal,kKeyPadSubtract),
                       [this](int i,float v){write(i,v);});
            repaint();return true;
        }
        return play(panel.letter(e.key,e.press));
    }
    bool onMouse(const MouseEvent& e) override {
        pm::ui::DialModifiers modifiers(e.press&&e.button==kMouseButtonLeft&&(e.mod&kModifierShift));
        int x=view().localX(e.pos.getX()),y=view().localY(e.pos.getY());
        if(e.press&&e.button==kMouseButtonLeft&&(e.mod&kModifierControl)&&pm::ui::Piano::area.contains(x,y)){
            int note=panel.noteAt(x,y);if(note>=0){panel.keyEditor.choose(note,0);panel.dirty=true;repaint();return true;}
        }
        if(panel.studioPanel.mouse(panel.micStrip(),panel.stripVisible()||panel.keyEditor.sceneEdit,panel.pose.threeD,x,y,e.press,
                           e.button==kMouseButtonMiddle,e.mod&kModifierShift,e.mod&kModifierControl,
                           [this](int i,float v){writeStudio(i,v);})){
            if(e.press)panel.input.cancel();
            else endStudio();
            panel.dirty=true;repaint();return true;
        }
        finish();
        if (e.press) play(panel.down(x,y,e.button==kMouseButtonRight,[this](int i,float v){write(i,v);}));
        else play(panel.up(x,y));
        flushAudition();repaint();
        return true;
    }
    bool onMotion(const MotionEvent& e) override {
        int x=view().localX(e.pos.getX()),y=view().localY(e.pos.getY());
        if(panel.studioPanel.move(panel.pose,x,y,[this](int i,float v){writeStudio(i,v);})){
            panel.cameraChanged();repaint();return true;
        }
        panel.move(view().localX(e.pos.getX()),view().localY(e.pos.getY()),
                   [this](int i,float v){write(i,v);});
        return panel.drag!=-1 || panel.scrolling || panel.movingCamera();
    }
    bool onScroll(const ScrollEvent& e) override {
        if(panel.keyEditor.scroll(view().localX(e.pos.getX()),view().localY(e.pos.getY()),e.delta.getY()+e.delta.getX(),e.mod&kModifierControl,e.mod&kModifierShift,panel.book())){repaint();return true;}
        return panel.wheel(view().localX(e.pos.getX()),view().localY(e.pos.getY()),
                           e.delta.getY()+e.delta.getX());
    }
    void uiIdle() override {
        if(panel.studioPanel.loadIR){panel.studioPanel.loadIR=false;requestStateFile("pulsoIR");}
        if(panel.studioPanel.inspecting()){panel.studioPanel.phase+=.13;panel.dirty=true;repaint();}
        play(panel.hold(Clock::now()));flushAudition();
        if (panel.dirty && Clock::now()>=next) repaint();
    }
#ifdef SURCO_PORTABLE_UI
    Portable output;
    void onDisplay() override {
        auto v=view();
        if (v.w<2 || v.h<2) return;
        Draw(output,panel,v,DISTRHO_PLUGIN_NUM_OUTPUTS==6);
        glClearColor(17.f/255,22.f/255,25.f/255,1);
        glClear(GL_COLOR_BUFFER_BIT);
        glDisable(GL_BLEND);
        glMatrixMode(GL_PROJECTION); glLoadIdentity();
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        glRasterPos2f(-1.f+2.f*v.x()/v.w,1.f-2.f*v.y()/v.h);
        glPixelZoom(1,-1);
        auto& screen=output.screen;
        glDrawPixels(screen.w,screen.h,0x80E1 /* BGRA */,GL_UNSIGNED_BYTE,screen.data.data());
        glPixelZoom(1,1);
        next=Clock::now()+std::chrono::milliseconds(33);
    }
#else
    void onCairoDisplay(const CairoGraphicsContext& context) override {
        if (view().scale()>0) Draw(context.handle,panel,view(),DISTRHO_PLUGIN_NUM_OUTPUTS==6);
        next=Clock::now()+std::chrono::milliseconds(33);
    }
#endif
public:
#ifdef PULSO_BROWSER_UI
#include "cc-adapter.inc"
#include "Browser.inc"
#endif
    Editor():UI(Canvas::width,Canvas::height) {
        panel.studioPanel.options.multi=DISTRHO_PLUGIN_NUM_OUTPUTS>2;
        static_assert(DISTRHO_UI_DEFAULT_WIDTH==Canvas::width && DISTRHO_UI_DEFAULT_HEIGHT==Canvas::height);
        setGeometryConstraints(840,600,true,false,false);
    }
};
UI* createUI() { return new Editor; }
END_NAMESPACE_DISTRHO

