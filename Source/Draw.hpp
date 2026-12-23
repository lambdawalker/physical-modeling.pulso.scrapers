// SPDX-License-Identifier: MIT
#pragma once
#include "Panel.hpp"
#ifdef SURCO_PORTABLE_UI
#include "Portable.hpp"
#else
#include <cairo.h>
#endif
#include <cstdio>
#include <numbers>

namespace surco {
namespace theme=pm::ui::theme;
class Draw {
#ifdef SURCO_PORTABLE_UI
    Portable& c;
#else
    cairo_t* c;
#endif
    Panel& panel;
    Clock::time_point now=Clock::now();
    static constexpr double pi=std::numbers::pi;
    static constexpr unsigned bg=theme::backgroundColor, well=theme::well, edge=theme::edge, ink=theme::paper,
        muted=theme::muted, mint=theme::teal, amber=theme::amber, accents[]={amber,mint};
#ifdef SURCO_PORTABLE_UI
    void text(double x,double y,const char* s,int size,unsigned rgb,int align=0,bool bold=false,double alpha=1) {
        c.label(x,y,s,size,rgb,align,bold,alpha);
    }
    void box(Rect r,unsigned rgb,double radius=0) { c.fillRect(r,rgb,int(radius)); }
    void line(double x,double y,double u,double v,unsigned rgb,double w=1,double a=1) {
        c.stroke(x,y,u,v,rgb,w,a);
    }
    void disc(double x,double y,double r,unsigned rgb,double alpha=1) {
        c.stroke(x,y,x,y,rgb,2*r,alpha);
    }
#else
    void color(unsigned rgb,double a=1) {
        cairo_set_source_rgba(c,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,a);
    }
    void text(double x,double y,const char* s,int size,unsigned rgb,int align=0,bool bold=false,double alpha=1) {
        cairo_select_font_face(c,"DejaVu Sans",CAIRO_FONT_SLANT_NORMAL,
                              bold ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
        cairo_set_font_size(c,size);
        cairo_text_extents_t e{};
        cairo_text_extents(c,s,&e);
        color(rgb,alpha);
        cairo_move_to(c,x-e.x_advance*align*.5,y);
        cairo_show_text(c,s);
    }
    void box(Rect r,unsigned rgb,double radius=0,double alpha=1) {
        color(rgb,alpha);
        double x=r.x,y=r.y,b=y+r.h,z=x+r.w,t=radius;
        if (t>0) {
            cairo_new_sub_path(c);
            cairo_arc(c,z-t,y+t,t,-pi/2,0);
            cairo_arc(c,z-t,b-t,t,0,pi/2);
            cairo_arc(c,x+t,b-t,t,pi/2,pi);
            cairo_arc(c,x+t,y+t,t,pi,1.5*pi);
            cairo_close_path(c);
        } else cairo_rectangle(c,x,y,r.w,r.h);
        cairo_fill(c);
    }
    void line(double x,double y,double u,double v,unsigned rgb,double w=1,double a=1) {
        color(rgb,a); cairo_set_line_width(c,w);
        cairo_move_to(c,x,y); cairo_line_to(c,u,v); cairo_stroke(c);
    }
    void ellipse(double x,double y,double rx,double ry) {
        cairo_save(c);
        cairo_translate(c,x,y); cairo_scale(c,rx,ry);
        cairo_arc(c,0,0,1,0,2*pi); cairo_restore(c);
    }
    void disc(double x,double y,double r,unsigned rgb,double alpha=1) {
        color(rgb,alpha); ellipse(x,y,r,r); cairo_fill(c);
    }
#endif
    struct Brush final : theme::Brush {
        Draw& owner;
        explicit Brush(Draw& d):owner(d){}
        void tint(Rect r,unsigned rgb,int opacity)override{
#ifdef SURCO_PORTABLE_UI
            owner.c.tintRect(r,rgb,opacity);
#else
            owner.box(r,rgb,0,opacity/255.);
#endif
        }
        void fill(Rect r,unsigned rgb,int radius)override{
            if(r.w>0&&r.h>0)owner.box(r,rgb,std::min(radius,std::min(r.w,r.h)/2));
        }
        void line(int x,int y,int u,int v,unsigned color,double w)override{owner.line(x,y,u,v,color,w);}
        void arc(int x,int y,int r,double a,double b,unsigned rgb,double w)override{
#ifdef SURCO_PORTABLE_UI
            owner.c.arc(x,y,r,a,b,rgb,w);
#else
            auto c=owner.c;
            owner.color(rgb);cairo_set_line_width(c,w);
            cairo_new_sub_path(c);cairo_arc(c,x,y,r,a,b);cairo_stroke(c);
#endif
        }
#ifdef SURCO_PORTABLE_UI
        int measure(const char* s,pm::ui::Type t)override{
            auto& c=owner.c;
            return int(std::lround(c.font(pm::ui::sizes[t],t).width(s)/c.density));
        }
        void text(int x,int y,const char* s,unsigned color,pm::ui::Type t)override{
            owner.c.drawText(x,y,s,color,owner.c.font(pm::ui::sizes[t],t));
        }
#else
        void font(pm::ui::Type t){
            cairo_select_font_face(owner.c,t==pm::ui::mono?"DejaVu Sans Mono":"DejaVu Sans",CAIRO_FONT_SLANT_NORMAL,
                                   t==pm::ui::regular?CAIRO_FONT_WEIGHT_NORMAL:CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(owner.c,pm::ui::sizes[t]);
        }
        int measure(const char* s,pm::ui::Type t)override{
            font(t);
            cairo_text_extents_t extents{};
            cairo_text_extents(owner.c,s,&extents);
            return int(std::lround(extents.x_advance));
        }
        void text(int x,int y,const char* s,unsigned color,pm::ui::Type t)override{
            font(t);owner.color(color);cairo_move_to(owner.c,x,y);cairo_show_text(owner.c,s);
        }
#endif
    } g{*this};

    void menu() {
        int d=panel.menu;
        if(d<0) return;
        g.frame({16,74,1088,436},well,12);
        text(36,114,d?"SCRAPER":"INSTRUMENT",14,mint,0,true);
        text(1082,114,"Click outside to close",13,theme::sand,2);
        for(int j=0;j<panel.options();++j) {
            int i=panel.menuId(j);
            auto r=menuItem(j);
            bool selected=int(panel.values[Model+d])==i;
            g.frame(r,selected?mint:panel.choice==j?theme::raised:theme::surface,6);
            disc(r.x+22,r.cy(),8,bg);
            disc(r.x+22,r.cy(),6,d?mint:paint[i]);
            text(r.x+44,r.cy()+5,option(Model+d,i),15,selected?bg:ink,0,true);
            char size[52];
            if(!d) {
                auto& f=profiles[i];
                snprintf(size,sizeof size,"%d ridges / %d %s",f.grooves,f.tines,f.tines==1?"tip":"tines");
            } else {
                constexpr const char* labels[]={"Follows instrument","Rounded attack","Seven tines","Soft swish","Flexible tip"};
                snprintf(size,sizeof size,"%s",labels[i]);
            }
            text(r.x+r.w-16,r.cy()+5,size,13,selected?bg:muted,2);
        }
    }
    void playingStrip() {
        auto& p=panel.pose;
        auto x=[](float u) {return field.x+(field.w-1)*u;};
        auto y=[](float side) {return field.y+(field.h-1)*(.5f-.5f*side);};
        g.frame(field,theme::surface,8);
        for(int i=0;i<p.ridges;++i) {
            float u=(i+.5f)/p.ridges;
            bool over=p.motion && p.contact>0 && std::abs(u-p.position)<.025f;
            line(x(u),field.y+6,x(u),field.y+field.h-6,over?mint:amber,
                 std::min(8.,290./p.ridges),over?1.:.61);
        }
        for(int i=field.x+4;i<field.x+field.w-7;i+=12) line(i,y(0),i+5,y(0),ink,1.3,.8);
        text(66,184,"MOUTH",12,muted,0,true);
        text(594,184,"TAIL",12,muted,2,true);
        text(45,228,"Y+",12,mint,1,true);
        text(45,353,"Y-",12,mint,1,true);
        if(!p.motion) return;
        for(int i=1;i<p.pathSize;++i) {
            auto a=p.path[i-1],b=p.path[i];
            line(x(a.along),y(a.side),x(b.along),y(b.side),well,6);
            line(x(a.along),y(a.side),x(b.along),y(b.side),mint,3,.35+.65*i/p.pathSize);
        }
        for(int k=0;k<p.tines;++k) {
            float tip=p.side+.36f*float(Contact::offset(k,p.tines));
            double u=x(p.position),v=y(tip);
            bool on=p.contact>0 && p.load[k]>0;
            disc(u,v,p.tines==1?8:4.8,bg);
            disc(u,v,p.tines==1?5:3.2,on?mint:muted);
            if(!on) disc(u,v,p.tines==1?3:1.8,bg);
        }
    }
    void surfaceControls() {
        const auto& p=panel.pose;
        for(int i:{Lateral,Lean}) {
            auto r=surfaceCell(i);
            g.frame(r,theme::surface,7);
            if(!panel.visible(i)) {
                text(r.x+15,r.y+24,"Single tip",14,ink,0,true);
                text(r.x+15,r.y+45,"Choose a rake to play wrist lean",13,muted);
                continue;
            }
            text(r.x+13,r.y+24,specs[i].name,14,ink,0,true);
            char readout[32];
            if(i==Lateral) snprintf(readout,sizeof readout,"X   %.0f %%",100.*p.position);
            else {
                int touching=0;
                for(int j=0;j<p.tines;++j) if(p.load[j]>0) ++touching;
                snprintf(readout,sizeof readout,"%d / %d tips",p.contact>0?touching:0,p.tines);
            }
            text(r.x+13,r.y+45,p.motion?readout:"Motion off",13,muted);
            double actual=i==Lateral?p.side:p.lean;
            int var=depthId(i);if(var<0)continue;
            control(i,true).paint(g,panel.input,var,panel.get(var),0,100,{"%"},panel.depthCC(var));
            control(i).paint(g,panel.input,i,panel.values[i],-100,100,units(i),
                             controller(panel.routes,i,lastAssignable(panel.values)),mint,p.motion?.5+.5*actual:-1);
        }
        if(p.motion && p.contact>0) {
            char nowPlaying[128];
            int key=panel.flash.key();
            snprintf(nowPlaying,sizeof nowPlaying,"%s    ·    X %.0f %%    ·    Y %+.0f %%",
                     key<pads?padName(key):"Free scrape",p.position*100.,p.side*100.);
            text(330,422,nowPlaying,14,mint,1,true);
        } else text(330,422,p.threeD?"MMB orbit  /  Shift + MMB pan  /  Ctrl + MMB or wheel zoom":
                    "Drag along X to scrape    ·    Move up or down for Y",13,ink,1);
    }
    void stage() {
        g.fill({16,74,628,436},well,0);
        const auto& pose=panel.pose;
        for(int d=0;d<2;++d) {
            auto r=profileBox(d);
            g.frame(r,theme::surface,6);
            int n=d?pose.tines:pose.ridges;
            char label[20];
            snprintf(label,sizeof label,"%d %s",n,d?(n==1?"TIP":"TINES"):"RIDGES");
            text(r.x+12,r.cy()+4,label,12,accents[d],0,true);
            auto name=option(Model+d,int(panel.values[Model+d]));
            text(r.x+105,r.cy()+5,name,14,ink,0,true);
            g.right(r.x+r.w-12,r.cy()+4,"v",mint);
        }
        const char* names[]={"3D","Motion","−","+","Reset view"};
        for(int i=0;i<int(std::size(views));++i) {
            if(i>1 && !pose.threeD) break;
            auto r=views[i];
            bool on=i==0?pose.threeD:i==1 && pose.motion;
            g.button(r,names[i],on);
        }
        if(supportsSurface(int(panel.values[Model]))) {
            g.button(modes[0],"Classic",!pose.surface);
            g.button(modes[1],"Surface",pose.surface);
        } else text(299,107,"Classic",13,muted,1,true);
        if(pose.threeD || pose.surface) panel.animate();
        if(pose.threeD) {
            for(int i=-13;i<=13;++i) for(int j=-5;j<=5;++j)
                disc(viewport.cx()+21*i,viewport.cy()+21*j,.92,edge,.54);
            panel.scene.paint(c);
        } else if(pose.surface) {
            playingStrip();
        } else {
            box(strip,well,12);
            int rows=ridges(panel.values);
            float u=(panel.motion&4095)/4095.f;
            for(int i=0;i<rows;++i) {
                double t=(i+.5)/rows;
                double h=21+16*std::sin(pi*t);
                int x=strip.x+10+int(528*t);
                bool active=panel.pose.motion && (panel.motion>>12) && std::abs(t-u)<.04;
                line(x,strip.cy()-h,x,strip.cy()+h,active?mint:amber,std::min(9.,310./rows));
            }
            text(330,387,"Drag across the ridges to play",15,ink,1,true);
        }
        if(pose.threeD&&panel.keyEditor.open()){
            if(supportsSurface(int(panel.values[Model]))){
                panel.keyEditor.legend(g,panel.book(),443);
                g.text(32,477,"Click: audition   /   Drag: placement   /   MMB: orbit   /   Shift + MMB: pan",muted,pm::ui::regular);
            }else g.center({28,422,604,64},"Click to audition the draft. Drag along the ridges to place it.",muted);
            return;
        }
        if(pose.surface) {g.text(44,477,"Ctrl-click a key to edit placement, trajectory and pressure",mint,pm::ui::regular);return;}
        auto f=panel.flash;
        double a=f.intensity(now,.82);
        int n=a>0 ? f.key() : panel.hover;
        if(n>=0) {
            char msg[104];
            if(n==manualPad) snprintf(msg,sizeof msg,"Free scrape    ·    %.0f %%",(panel.motion&4095)/40.95);
            else if(n>=strokes && a>0) snprintf(msg,sizeof msg,"%s    /    %s    ·    MIDI %d",padName(n),strokeNames[f.stroke()],noteFor(n));
            else snprintf(msg,sizeof msg,"%s    ·    MIDI %d",padName(n),noteFor(n));
            text(330,449,msg,15,n<8?amber:mint,1,true,a>0?std::min(1.,a*4):1.);
        } else text(330,449,pose.threeD?"Drag the ridges to play    ·    Tap the rim to knock":"Hold K for a roll",15,ink,1,true);
        text(330,482,pose.threeD ? "MMB orbit  /  Shift + MMB pan  /  Ctrl + MMB or wheel zoom"
            : "Hold Z to B for grooves    ·    Drag the keyboard to scroll",13,muted,1);
    }
    void controls(){
        g.frame({660,74,444,436},theme::surface,11);
        box({672,182,420,1},edge);
        panel.ensurePreview();
        g.text(680,304,"Audition preview",ink,pm::ui::smallBold);
        panel.previewPad.paint(g,panel.previewState());
        g.button(previewEditBox,"Edit key profile");
        g.text(944,354,"Velocity",muted,pm::ui::smallBold);
        char value[16];std::snprintf(value,sizeof value,"%d",panel.previewVelocity);
        if(panel.input.editing(previewTag+execution::Velocity,pm::ui::Entry::Value))panel.input.field(g,previewVelocityBox,value,amber);
        else {g.frame(previewVelocityBox,well,4);g.center(previewVelocityBox,value,amber,pm::ui::mono);}
        g.text(944,420,"Drag: position",muted,pm::ui::tiny);
        g.text(944,444,"Shift: variation",muted,pm::ui::tiny);
        g.text(944,468,"Right: audition",muted,pm::ui::tiny);
        for(int i:assignable) {

            int var=depthId(i);
            if(var>=0)control(i,true).paint(g,panel.input,var,panel.get(var),0,100,{"%"},panel.depthCC(var));
            auto dial=control(i);
            auto s=specs[i];
            auto value=panel.values[i];
            text(dial.knob.cx(),dial.cc.y-5,s.name,12,ink,1,true);
            dial.paint(g,panel.input,i,value,s.lo,s.hi,units(i),controller(panel.routes,i,lastAssignable(panel.values)),
                       amber);
            if(i==Division || (i==Tempo && value<40)) {
                box(dial.value,theme::surface);
                const char* label=i==Tempo?"Auto":divisions[int(value)];
                if(panel.input.editing(i,pm::ui::Entry::Value))
                    panel.input.field(g,dial.value,label,amber);
                else g.center(dial.value,label,amber,pm::ui::mono);
            }
        }
    }
    bool active(int i) const {return panel.flash.intensity(now,.26)>0 && panel.flash.key()==i;}
    void triggers(){
        if(!panel.nativeWorkspace){
            text(24,540,"Strokes",14,amber,0,true);
            text(24,579,"Accents",14,mint,0,true);
            for(int n=0;n<pads;++n) {
                auto r=pad(n);
                unsigned accent=n<8?amber:n<strokes?mint:0xd2b4fb;
                bool lit=active(n);
                g.frame(r,lit?accent:panel.hover==n?theme::raised:n>=strokes?0x302b40:theme::surface,
                        5,panel.hover==n||panel.chosen==n?accent:edge);
                box({r.x+6,r.cy()-11,22,22},well,4);
                char key[2]={char(std::toupper(keys[n])),0};
                text(r.x+17,r.cy()+5,key,13,accent,1,true);
                char label[25],shortName[12];panel.keyName(noteFor(n),label);
                std::snprintf(shortName,sizeof shortName,"%.10s",label);
                text(r.x+33,r.cy()+5,shortName,n==24?12:13,lit?bg:ink);
            }
        }
        if(panel.nativeWorkspace){
            g.frame(pm::ui::Piano::articulation,theme::surface,10);
            panel.ensurePreview();panel.dockPad.paint(g,panel.previewState());
        }else{
            int current=panel.chosen;
            char label[25],shortName[16];panel.keyName(noteFor(current),label);
            std::snprintf(shortName,sizeof shortName,"%.14s",label);
            panel.heading(g,current>=strokes?"Loop":"Key",shortName,noteFor(current),char(std::toupper(keys[current])),current,pads,"Key");
            const auto route=panel.book().route(noteFor(current));
            if(route.assigned()){
                const auto recipe=panel.book().recipe(route.index);char summary[40];
                std::snprintf(summary,sizeof summary,"Travel %.0f%%",recipe[execution::Travel]);text(110,706,summary,13,muted);
                std::snprintf(summary,sizeof summary,"Duration %.0f ms",recipe[execution::Duration]);text(110,732,summary,13,muted);
                if(recipe[execution::Fixed])std::snprintf(summary,sizeof summary,"Fixed velocity %.0f",recipe[execution::Velocity]);
                else std::snprintf(summary,sizeof summary,"From MIDI");
                text(110,758,summary,13,muted);
            }else text(110,732,route.silent()?"Silent key":current>=strokes?"Groove key":"Unassigned key",13,muted);
        }
        panel.keyboard().paint(g,[&](int n){return panel.pianoLabel(n);},panel.book(),panel.keyEditor.note,panel.selected,false);
    }
public:
#ifdef SURCO_PORTABLE_UI
    Draw(Portable& context, Panel& p, Canvas view, bool multi=false):c(context),panel(p) {
        if(pm::ui::browser::sceneOnly){panel.animate();panel.scene.paint(c);panel.dirty=true;return;}
        c.begin(view,bg);
#else
    Draw(cairo_t* context, Panel& p, Canvas view, bool multi=false):c(context),panel(p) {
        cairo_save(c);
        color(bg); cairo_paint(c);
        cairo_translate(c,view.x(),view.y()); cairo_scale(c,view.scale(),view.scale());
        cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);
#endif
        int model=int(panel.values[Model]);
        pm::ui::brand(g,"SURCO",profiles[model].name);
        text(382,38,multi?"MULTI":"PULSO",13,theme::sand,1,true);
        for(int i=0;i<int(std::size(kits));++i) {
            auto r=kit(i);
            bool on=kits[i].model==model;
            g.frame(r,on?mint:theme::surface,6,on?mint:edge);
            text(r.cx(),r.cy()+4,kits[i].name,12,on?bg:ink,1,true);
        }
        g.button(panic,"Stop   /   Space");
        triggers();
        if(panel.menu<0){
            stage();
            if(panel.keyEditor.open()){
                auto& editor=panel.keyEditor;
                if(panel.pose.threeD&&supportsSurface(int(panel.values[Model]))){
                    editor.project(g,viewport,panel.book(),[&](auto& guide,pm::play::Kind){
                        const auto& mesh=panel.scene.body();
                        guide.raster(mesh.triangles,mesh.bodyEnd,[&](pm::ui::Hit h)->pm::ui::ExecutionSurface::Point{
                            art::Point p;
                            if(!mesh.locate(h.first,h.u,h.v,p))return {};
                            return {127*p.along,guide.bipolar(p.side),0};
                        });
                    });
                }else editor.guide.clear();
                editor.paint(g,panel.input,panel.book());
            }
            else if(panel.pose.surface&&panel.pointPad.open)
                panel.pointPad.paint(g,panel.input,panel.pointData(),true);
            else controls();
        }
        menu();
        if(panel.stripVisible())panel.studioPanel.paint(g,panel.micStrip());
#ifndef SURCO_PORTABLE_UI
        cairo_restore(c);
#endif
        panel.dirty=panel.flash.intensity(now,.85)>0;
    }
};
} // namespace surco
