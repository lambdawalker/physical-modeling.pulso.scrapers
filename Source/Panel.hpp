// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/ui/studio.hpp"
#include "Scene.hpp"
#include "Contact.hpp"
#include "Execution.hpp"
#include <pm/ui/execution_editor.hpp>
#include <chrono>
#include <cctype>
#include <string_view>
#include <pm/ui/piano.hpp>

namespace surco {
using Canvas=pm::ui::Canvas<1120,800>;

using pm::ui::Dial;
using Clock=std::chrono::steady_clock;


constexpr Rect previewEditBox{936,308,142,28},previewVelocityBox{944,360,134,28};
constexpr int previewTag=60000;
constexpr Rect panic{954,14,150,38};
constexpr Rect kit(int i) {return {433+86*i,14,82,38};}
constexpr Rect pad(int n) {
    if(n<16) return {120+n%8*123,518+n/8*39,117,34};
    return {16+(n-16)*109,596,104,34};
}
constexpr Rect surfaceCell(int i) {return {30+(i==Lean?304:0),437,294,61};}
constexpr Dial control(int i,bool depth=false){
    int cell=0;
    for(int id:assignable){if(id==i)break;++cell;}
    if(i==Lateral||i==Lean){
        auto r=surfaceCell(i);
        return {{r.x+128,r.cy()-23,46,46},{r.x+174+(depth?60:0),r.y+30,59,24},
                {r.x+178+(depth?56:0),r.y+6,54,22},depth?2:1};
    }
    int x=716+110*(cell%4);
    int y=77+(cell/4)*108;
    if(depthId(i)>=0)return pm::ui::concentric(x,y+61,108,depth);
    return {{x-22,y+39,44,44},{x-44,y+83,88,21},{x-31,y+19,62,19}};
}
constexpr Rect profileBox(int d){return {30+304*d,125,294,34};}
constexpr Rect menuItem(int i){return {34+(i/6)*354,135+(i%6)*59,342,51};}
constexpr int order[]={0,10,1,12,13,17,16,15,14,3,2,4,11,9,8,5,6,7};
static_assert(std::size(order)==std::size(profiles));
inline pm::ui::Scale units(int i){return {specs[i].unit,i==Pitch||i==Master?1:0};}
constexpr int keyOff=128;
struct Flash {
    unsigned data=0;
    Clock::time_point start{};
    int stroke() const { return data&31; }
    int key() const { return (data>>5)&31; }
    double intensity(Clock::time_point now, double duration=.32) const {
        return data ? std::max(0.,1-std::chrono::duration<double>(now-start).count()/duration) : 0;
    }
};
class Panel: public pm::ui::PairPiano {
    bool held[128]{},releaseKey[128]{};
    int initialY=0, initialX=0;
    pm::ui::Turn turn;
    int padRoll=-1,editHold=-1;
    Clock::time_point pianoStart{};
    float startYaw=0,startPitch=0;
    bool rotating=false;
    void rebuild() { auto m=studioPanel.pair();
        studioPanel.placePhysical(pose,0,m.angle,m.distance,int(m.type),{18,6,6},10);
        scene.update(pose);dirty=true; }
public:
    bool nativeWorkspace=false;
    pm::ui::StudioPanel studioPanel{total,viewport,true,.6f,1.8f,pm::model::ridge,total+int(pm::dsp::studio::count)+int(pm::dsp::studio::extension(1))};
    bool stripVisible()const{return menu<0&&!(pose.surface&&pointPad.open)&&!keyEditor.open();}
    pm::ui::MicStrip micStrip()const{
        return studioPanel.pair();
    }
    void cameraChanged(){rebuild();}

    Scene scene;
    Patch values=defaults;
    pm::ui::PointPad pointPad{.shortView=true};
    pm::ui::PointPad::Data pointData()const{
        auto axis=[&](int i){
            int var=i==Center?depthId(Center):depthId(Lateral);
            return pm::ui::PointPad::Axis{i,var,get(i),get(var),controller(routes,i,lastAssignable(values)),
                                          depthCC(var),int(specs[i].lo),int(specs[i].hi)};
        };
        return {0,pointShape,int(get(pointShape)),axis(Center),axis(Lateral)};
    }
    pm::ui::PianoLabel pianoLabel(int n)const{
        auto now=Clock::now();
        constexpr const char* marks[]={"D","U","SD","SU","MD","MU","CD","CU","K","TD","TU","S","T","F","M","R","BD","BU","Sw","Fl","LT"};
        if(n==stop)return {n,'!',"X"};
        int k=action(n);
        if(k<0)return {n,0,nullptr,false,true};
        char shortcut=n==noteFor(k)?char(std::toupper(keys[k])):0;
        return {n,shortcut,k>=strokes?"P":marks[k],k>=strokes,false,flash.intensity(now,.26)>0&&flash.key()==k,k==chosen,0};
    }
    pm::ui::ExecutionEditor<execution::Book,execution::Draft> keyEditor;
    void keyName(int note,char* text)const{
        auto route=book().route(note);
        if(route.assigned())book().name(route,text);
        else std::snprintf(text,25,"%s",route.silent()?"Silent":action(note)>=0?padName(action(note)):"Unassigned");
    }
    float executionData[execution::size]{};
    execution::Book book()const{return execution::book(depths,executionData,values.data());}
    float depths[total]{};
    int depthCC(int id)const{
        return Depths::depth(id)?int(depths[Depths::map(id)])-1:controller(routes,id);
    }
    Routes routes{};
    pm::ui::Entry input;
    // The picker is a single list. Keep both independently automated host
    // values even if the base profile changes under a selected guiro.
    int baseModel=0,guiro=0;
    template<class Write> void selectBody(int id,Write write) {
        if(id<0||id>=int(profiles.size()))return;
        if(id<videoCount)write(Model,float(id));
        write(execution::guiroVoice,float(std::max(0,id-videoCount+1)));
    }
    float get(int i)const{
        if(i==Model)return float(baseModel);
        if(i==execution::guiroVoice)return float(guiro);
        return i>=execution::first?(i<execution::end?executionData[i-execution::first]:0):i>=depthStart?depths[i]:isMap(i)?float(routes[mappedControl(i)]):values[i];}
    bool visible(int i) const {return !retired(i)&&i<=lastAssignable(values);}
    template<class Write>void type(unsigned key,Write write){
        if(input.active()&&input.id>=previewTag&&input.id<previewTag+execution::Fields){
            input.key(key,[&](int id,float value){editPreview(id-previewTag,value);},[](int,int){});dirty=true;return;
        }
        if(keyEditor.type(key,input,book(),write)){dirty=true;return;}
        dirty=true;
        // A roll rate is a musical division. Accept the label or its denominator.
        if(input.editing(Division,pm::ui::Entry::Value)){
            if((key==13||key==10)&&input.length){
                std::string_view value(input.text);
                if(value.starts_with("1/"))value.remove_prefix(2);
                constexpr std::string_view rates[]={"8","8T","16","16T","32"};
                for(int i=0;i<int(std::size(rates));++i)if(value==rates[i]){
                    write(Division,float(i));input.cancel();return;
                }
                input.invalid=true;return;
            }
            if(key=='/'||key=='t'||key=='T'||key==' '){
                input.invalid=false;
                if(key!=' '&&input.length<6){
                    input.text[input.length++]=key=='/'?'/':'T';
                    input.text[input.length]=0;
                }
                return;
            }
        }
        input.key(key,[&](int i,float v){write(i,clean(i,v));},[&](int i,int cc){
            Depths::clear(depths,cc,write);
            if(cc>=0)for(int j:assignable)if(j!=i&&routes[j]==cc+1)write(mapId(j),0);
            write(Depths::depth(i)?Depths::map(i):mapId(i),cc+1);
        });
    }
    bool surfaceAudition=false;execution::Recipe surfaceRecipe;
    int surfaceVelocity=108;
    execution::Recipe previewRecipe,previewSource;
    int previewNote=-1,previewVelocity=108;
    pm::ui::SurfacePad previewPad{.box={680,316,244,180}};
    pm::ui::SurfacePad dockPad{{22,644,248,134}};
    int chosen=Down;
    void ensurePreview(){
        int note=noteFor(std::min(chosen,strokes-1));auto route=book().route(note);
        auto source=book().recipe(route.assigned()?route.index:0);
        if(note==previewNote&&std::equal(std::begin(source.v),std::end(source.v),std::begin(previewSource.v)))return;
        previewNote=note;previewSource=previewRecipe=source;previewVelocity=int(source[execution::Velocity]);
    }
    void editPreview(int field,double value){
        ensurePreview();previewRecipe.set(field,value);
        if(field==execution::Velocity)previewVelocity=int(previewRecipe[field]);
        dirty=true;
    }
    void auditionPreview(){ensurePreview();surfaceRecipe=previewRecipe;surfaceVelocity=previewVelocity;surfaceAudition=true;dirty=true;}
    pm::ui::SurfacePad::State previewState()const{
        auto& q=previewRecipe;return {book().surface(0,0),0,1,q[execution::X],q[execution::Y],q[execution::XVar],q[execution::YVar],q[execution::Rotation],bool(q[execution::Shape])};
    }
    void previewEvent(pm::ui::SurfacePad::Event event,double value,double other){
        using Pad=pm::ui::SurfacePad;
        switch(event){
        case Pad::Position:editPreview(execution::X,value);editPreview(execution::Y,other);break;
        case Pad::Variation:editPreview(execution::XVar,value);editPreview(execution::YVar,other);break;
        case Pad::Rotation:editPreview(execution::Rotation,value);break;
        case Pad::Shape:editPreview(execution::Shape,value);break;
        case Pad::Audition:auditionPreview();break;
        case Pad::Face:break; // The ridged strip is one physical surface.
        }
        dirty=true;
    }
    int menuId(int i) const {return menu==0?order[i]:i;}
    art::Pose pose;
    Flash flash;
    unsigned motion=0,contactInfo=0;
    int drag=-1, hover=-1,menu=-1,choice=-1;
    bool dirty=true;
    bool movingCamera() const { return rotating; }
    int options() const { return menu==0?int(std::size(profiles)):int(std::size(tools)); }
    float position(int x) const {
        if(!pose.threeD) return float(100*pm::ui::Track{66,594}.fraction(x));
        double z=pose.form==art::Form::Spring?32:pose.form==art::Form::Cane?34:54;
        double scale=pose.zoom*(pose.form==art::Form::Steel?.91:1.);
        double span=std::cos(pose.yaw);
        if(std::abs(span)<.2) span=std::copysign(.2,span);
        double u=((x-viewport.cx()-pose.pan.x)/scale-z*std::sin(pose.yaw))/(312*span);
        return float(100*std::clamp(u+.5,0.,1.));
    }
    void updatePose() {
        appearance(pose,values);
        pose.surface=surfaceEnabled(values);
        pose.pathSize=0;
        rebuild();
    }
    Panel() { studioPanel.options.instrumentOwned=true;updatePose(); }
    void animate() {
        if(!pose.motion) return;
        // At rest on the first ridge, the packed movement is exactly zero.
        // A valid Surface readback distinguishes it from the startup pose.
        float x=(motion || contactInfo)?float(motion&4095)/4095:.42f;
        float level=float(motion>>12)/255;
        float y=contactInfo?displacement(contactInfo):values[Lateral]*.01f;
        float lean=pose.tines==1?0:contactInfo?displacement(contactInfo>>11):values[Lean]*.01f;
        if(pose.position==x && pose.contact==level &&
           (!pose.surface || (pose.side==y && pose.lean==lean))) return;
        if(pose.surface) {
            pose.side=y; pose.lean=lean;
            Contact tips;
            tips.update(pose.tines,lean);
            std::copy_n(tips.loads.begin(),pose.tines,pose.load.begin());
            if(level>0) {
                if(pose.contact==0 || std::abs(x-pose.position)>.35f) pose.pathSize=0;
                if(pose.pathSize==int(pose.path.size())) {
                    std::move(pose.path.begin()+1,pose.path.end(),pose.path.begin());
                    --pose.pathSize;
                }
                pose.path[pose.pathSize++]={x,y};
            } else if(pose.contact==0 && pose.position!=x) pose.pathSize=0;
        }
        pose.position=x; pose.contact=level;
        if(pose.threeD) rebuild();
    }
    bool wheel(int x,int y,double steps) {
        if(menu>=0) return true;
        if(nativeWorkspace&&!keyEditor.open()&&dockPad.scroll(x,y,steps,previewState(),[&](auto e,double v,double o){previewEvent(e,v,o);}))return true;
        if(!keyEditor.open()&&previewPad.scroll(x,y,steps,previewState(),[&](auto e,double v,double o){previewEvent(e,v,o);})){dirty=true;return true;}
        if (pm::ui::Piano::frame.contains(x,y)) {shift=keyboard().wheel(steps);dirty=true;}
        else if (pose.threeD && viewport.contains(x,y)) {
            pose.zoom=std::clamp(pose.zoom+float(.095*steps),.6f,1.8f);
            rebuild();
        } else return false;
        return true;
    }
    void feedback(unsigned i,float v) {
        if(i==Model || i==execution::guiroVoice) {
            if(i==Model)baseModel=int(clean(i,v));
            else guiro=int(execution::clean(i,v));
            int model=instrumentId(baseModel,guiro);
            if(int(values[Model])==model)return;
            values[Model]=float(model);
            pointPad.open=false;contactInfo=0;pose.contact=0;
            updatePose();dirty=true;return;
        }
        if(i>=execution::first){if(i<execution::end)executionData[i-execution::first]=execution::clean(i,v);dirty=true;return;}
        if (i>=total) return;
        v=clean(i,v);
        if(i>=depthStart){depths[i]=v;dirty=true;return;}
        if(isMap(i)) {
            int target=mappedControl(i);
            if(routes[target]==int(v))return;
            routes[target]=int(v);
        } else if (isInput(i)) {
            if (values[i]==v) return;
            values[i]=v;
            if(i==Surface || i==Tool) {
                pointPad.open=false;contactInfo=0; pose.contact=0;
                updatePose();
            } else if(i==Ridges || i==Angle) {
                appearance(pose,values); rebuild();
            }
        } else {
            if(i==Gesture) {
                if(flash.data==unsigned(v)) return;
                flash={unsigned(v),Clock::now()};
                if(v && flash.key()<pads) chosen=flash.key();
                pose.pathSize=0;
            } else if(i==ContactInfo) {
                if(contactInfo==unsigned(v)) return;
                contactInfo=unsigned(v);
            } else {
                if(motion==unsigned(v)) return;
                motion=unsigned(v);
                if(!pose.motion && drag!=Position) return;
            }
        }
        dirty=true;
    }
    bool sustained(int note)const{
        auto r=book().route(note);
        return r.assigned()?book().recipe(r.index)[execution::Repeat]!=0:!r.silent()&&isRoll(note);
    }
    int letter(unsigned key,bool press) {
        if (key>=128) return -1;
        key=unsigned(std::tolower(int(key)));
        if(menu>=0 && (key==27 || key==' ')) {menu=-1;dirty=true;}
        if(held[key]==press) return -1;
        held[key]=press;
        if(key==' ') return press?uiStop:-1;
        for(int i=0;i<pads;++i) if(unsigned(keys[i])==key) {
            int n=noteFor(i);
            // The layout may change while the physical key is held.
            if(press){releaseKey[key]=sustained(n);return n;}
            return releaseKey[key]?keyOff+n:-1;
        }
        return -1;
    }
    template<class Send>
    void blur(Send send) {
        for(int i=0;i<pads;++i) if(releaseKey[int(keys[i])] && held[int(keys[i])]) send(keyOff+noteFor(i));
        if(padRoll>=0) send(keyOff+padRoll);
        for(bool& k:held) k=false;
        drag=padRoll=menu=hover=editHold=-1;
        input.cancel();keyEditor.drag=-1;cancelPiano();
        rotating=scrolling=false;dirty=true;
    }
    int surface(int x,int y) const {
        if(!nativeWorkspace)for (int i=0; i<pads; ++i) if (pad(i).contains(x,y)) return i;
        return -1;
    }
    bool placeDraftOnScene(int x,int y) {
        art::Point point;
        int hit=scene.locate(x,y,pose.threeD,point);
        if(hit==0&&supportsSurface(int(values[Model]))) {
            keyEditor.draft.place(127*point.along,64+63*point.side);
            return true;
        }
        // Other constructions retain the main viewport's along-ridge mapping.
        // Rim/tool clicks audition the draft without inventing a second face.
        if(scene.pick(x,y,pose.threeD)<0)return false;
        if(hit!=1&&!supportsSurface(int(values[Model])))
            keyEditor.draft.place(position(x)*1.27,keyEditor.draft.recipe[execution::Y]);
        return true;
    }
    template<class Write>
    void move(int x,int y, Write write) {
        if(dockPad.move(x,y,previewState(),[&](auto e,double v,double o){previewEvent(e,v,o);}))return;
        if(drag==-5){previewPad.move(x,y,previewState(),[&](auto e,double v,double o){previewEvent(e,v,o);});dirty=true;return;}
        if(drag==-4&&keyEditor.open()&&keyEditor.sceneEdit){
            placeDraftOnScene(x,y);dirty=true;return;
        }
        if(keyEditor.move(x,y,book(),write)){dirty=true;return;}
        if(drag==-3){
            pointPad.move(x,y,pointData(),write);
            dirty=true;return;
        }
        if(menu>=0) {
            int k=-1;
            for(int i=0;i<options();++i) if(menuItem(i).contains(x,y)) k=i;
            if(k!=choice) {choice=k; dirty=true;}
        } else if (rotating) {
            if (x!=initialX || y!=initialY || pose.yaw!=startYaw || pose.pitch!=startPitch) {
                pose.yaw=std::remainder(startYaw+.009f*(x-initialX),6.2831853f);
                pose.pitch=std::clamp(startPitch+.006f*(y-initialY),-.81f,1.06f);
                rebuild();
            }
        } else if (drag==-2) {
            chosen=int(std::lround(turn.value(y,0,pads-1)));
            dirty=true;
        } else if (drag>=0) {
            if(drag==Position) {
                if(!pose.surface) write(Position,position(x));
                else {
                    art::Point pt;
                    if(scene.locate(x,y,pose.threeD,pt,true)==0) {
                        write(Lateral,pt.side*100);
                        write(Position,pt.along*100);
                    }
                }
                return;
            }
            if(Depths::depth(drag)){write(drag,turn.value(y,0,100));return;}
            auto s=specs[drag];
            write(drag,turn.value(y,s.lo,s.hi));
        } else if(movePiano(x)) {
            dirty=true;
        } else {
            int n=surface(x,y);
            if (pm::ui::Piano::area.contains(x,y)) n=action(noteAt(x,y));
            if (n!=hover) { hover=n; dirty=true; }
        }
    }
    template<class Write>
    int down(int x,int y,bool right, Write write) {
        dirty=true;
        input.cancel();
        if(keyEditor.open()&&keyEditor.sceneEdit&&viewport.contains(x,y)){
            keyEditor.ensure(book());
            if(right)keyEditor.audition=true;
            else if(placeDraftOnScene(x,y)){drag=-4;keyEditor.audition=true;}
            return -1;
        }
        if(!keyEditor.open()&&menu<0){
            ensurePreview();
            if(previewEditBox.contains(x,y)){keyEditor.choose(previewNote,0);return -1;}
            if(previewVelocityBox.contains(x,y)){input.begin(previewTag+execution::Velocity,pm::ui::Entry::Value);return -1;}
            if(nativeWorkspace&&dockPad.down(x,y,right,previewState(),[&](auto e,double v,double o){previewEvent(e,v,o);},pm::ui::shiftDialDrag))return -1;
            if(previewPad.down(x,y,right,previewState(),[&](auto e,double v,double o){previewEvent(e,v,o);},pm::ui::shiftDialDrag)){
                if(previewPad.drag>=0)drag=-5;
                return -1;
            }
        }
        bool viewControl=std::any_of(std::begin(views),std::end(views),[&](Rect r){return r.contains(x,y);});
        viewControl|=modes[0].contains(x,y)||modes[1].contains(x,y);
        if(keyEditor.open()&&keyEditor.down(x,y,right,input,book(),write,viewControl))return -1;
        if(menu<0){
            if(keyEditor.down(x,y,right,input,book(),write,viewControl))return -1;
        }
        if (panic.contains(x,y)) {menu=-1;return uiStop;}
        if(menu>=0) {
            for(int i=0;i<options();++i)
                if(menuItem(i).contains(x,y)) {
                    if(menu==0)selectBody(menuId(i),write);
                    else write(Tool,float(menuId(i)));
                    break;
                }
            menu=choice=-1;return -1;
        }
        if(pm::ui::profileName.contains(x,y)) {menu=0;choice=-1;return -1;}
        if(pm::ui::profile.contains(x,y)) {
            int k=int(std::find(std::begin(order),std::end(order),int(values[Model]))-std::begin(order));
            int jump=x<pm::ui::profileName.x?int(std::size(order))-1:1;
            selectBody(order[(k+jump)%std::size(order)],write);
            return -1;
        }
        for(int d=0;d<2;++d) if(profileBox(d).contains(x,y)) {
            menu=d; hover=choice=-1;return -1;
        }
        if(supportsSurface(int(values[Model]))) for(int i=0;i<2;++i) {
            if(modes[i].contains(x,y)) {write(Surface,float(i));return -1;}
        }
        for (int i=0;i<int(std::size(views));++i) {
            if (i>1 && !pose.threeD) break;
            if (!views[i].contains(x,y)) continue;
            switch(i) {
            case 0: pose.threeD=!pose.threeD; break;
            case 1: pose.motion=!pose.motion; pose.pathSize=0; break;
            case 2: pose.zoom=std::max(.6f,pose.zoom-.1f); break;
            case 3: pose.zoom=std::min(1.8f,pose.zoom+.1f); break;
            case 4: pose.resetView(); break;
            }
            hover=-1;
            rebuild();
            return -1;
        }
        if (viewport.contains(x,y)) {
            if(right){
                ensurePreview();surfaceRecipe=previewRecipe;surfaceVelocity=previewVelocity;
                art::Point pt;float along=position(x)*.01f,side=0;
                if(scene.locate(x,y,pose.threeD,pt,true)==0){along=pt.along;side=pt.side;}
                surfaceRecipe.set(execution::X,127*along);surfaceRecipe.set(execution::Y,64+63*side);surfaceAudition=true;return -1;
            }
            art::Point pt;
            int hit=pose.surface?scene.locate(x,y,pose.threeD,pt):scene.pick(x,y,pose.threeD);
            if(!right && hit==1) return first+Knock;
            if(!right && hit>=0) {
                drag=Position;
                if(pose.surface) write(Lateral,pt.side*100);
                write(Position,pose.surface?pt.along*100:position(x));
                return padRoll=uiTouch;
            }
            if(pose.threeD) {
                rotating=true;
                initialX=x; initialY=y;
                startYaw=pose.yaw; startPitch=pose.pitch;
            }
            return -1;
        }
        for (int i=0; i<int(std::size(kits)); ++i) if (kit(i).contains(x,y)) {
            selectBody(kits[i].model,write);
            return -1;
        }
        if(false&&pointPad.down(x,y,right,pointData(),input,write)){
            if(pointPad.drag>=0)drag=-3;
            return -1;
        }
        if(gestureDial().contains(x,y)){
            if(right)chosen=0;
            else{drag=-2;turn={y,float(chosen)};}
            return -1;
        }
        for(int i:assignable) {
            if(!visible(i)) continue;

            int var=depthId(i);
            if(var>=0){
                auto outer=control(i,true);
                if(outer.contains(x,y)){
                    if(!outer.start(input,var,x,y,{"%"})){
                        if(right)write(var,0);
                        else {drag=var;turn={y,get(var)};}
                    }
                    return -1;
                }
            }
            auto r=control(i);
            if(!r.contains(x,y))continue;
            if(r.start(input,i,x,y,units(i)))return -1;
            if(right){write(i,defaults[i]);return -1;}
            drag=i;
            turn={y,values[i]};
            return -1;
        }
        for(int i=0;i<2;++i) if(pm::ui::dockArrow(i).contains(x,y)) {
            chosen=(chosen+(i?1:pads-1))%pads;
            return -1;
        }
        if(beginPiano(x,y)) {
            pianoStart=Clock::now();editHold=pianoNote;
            return -1;
        }
        int n=pm::ui::dockName.contains(x,y)?chosen:surface(x,y);
        if (n<0) return -1;
        int key=noteFor(n);
        if(sustained(key)) padRoll=key;
        return key;
    }
    int hold(Clock::time_point now) {
        if(!scrolling&&editHold>=0&&now-pianoStart>std::chrono::milliseconds(500)){
            int stopNote=padRoll>=0?keyOff+padRoll:-1;keyEditor.choose(editHold,0);editHold=padRoll=pianoNote=-1;dirty=true;return stopNote;
        }
        if(!scrolling && (pianoNote!=manual||book().route(pianoNote).assigned()) && sustained(pianoNote) && padRoll<0 &&
           now-pianoStart>std::chrono::milliseconds(105)) {
            padRoll=pianoNote;
            pianoNote=-1;
            return padRoll;
        }
        return -1;
    }
    int up(int x,int y) {
        editHold=-1;
        keyEditor.drag=-1;previewPad.up();dockPad.up();
        int note=endPiano(x,y);
        drag=pianoNote=-1; rotating=scrolling=false; dirty=true;
        if(padRoll>=0) {note=keyOff+padRoll;padRoll=-1;return note;}
        if(book().route(note).assigned()){
            if(sustained(note))return -1; // A roll starts after the hold threshold.
            return note;
        }
        // A short tap on a loop key previews a single stroke.
        if(note==first+Roll) return first+ShortTurn;
        if(note>=phrase && note<stop) return first+Down;
        return note==stop || action(note)>=0 || book().route(note).assigned() ? note : -1;
    }
};
} // namespace surco
