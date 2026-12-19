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
class Draw {
#ifdef SURCO_PORTABLE_UI
    Portable& c;
#else
    cairo_t* c;
#endif
    Panel& panel;
    Clock::time_point now=Clock::now();
    static constexpr double pi=std::numbers::pi;
    static constexpr unsigned bg=0x101b20, well=0x19282e, edge=0x32444b, ink=0xf6efdf,
        muted=0xa2b7bc, mint=0x70dccd, amber=0xffba66, accents[]={amber,mint};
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
    void gradient(double x,double y,double u,double v,std::initializer_list<unsigned> colors) {
        auto g=cairo_pattern_create_linear(x,y,u,v);
        int i=0;
        for (unsigned rgb:colors)
            cairo_pattern_add_color_stop_rgb(g,double(i++)/(colors.size()-1),
                (rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.);
        cairo_set_source(c,g); cairo_pattern_destroy(g);
    }
#endif
    void menu() {
        int d=panel.menu;
        if(d<0) return;
        box({225,77,590,325},0x030d13,12);
        box({228,80,584,319},edge,10);
        box({229,81,582,317},0x16252c,9);
        text(252,107,d?"Scraper":"Instrument",17,accents[d],0,true);
        text(788,106,"Click outside to close",13,muted,2);
        for(int i=0;i<panel.options();++i) {
            auto r=menuItem(i);
            bool selected=int(panel.values[Model+d])==i;
            box(r,selected?accents[d]:panel.choice==i?edge:0x21343b,5);
            disc(r.x+17,r.cy(),7,bg);
            disc(r.x+17,r.cy(),5,d?mint:paint[i]);
            text(r.x+36,r.cy()+5,option(Model+d,i),14,selected?bg:ink,0,true);
            if(!d) {
                char size[32];
                snprintf(size,sizeof size,"%d ridges",profiles[i].grooves);
                text(r.x+r.w-12,r.cy()+5,size,12,selected?bg:muted,2);
            }
        }
    }
    void stage() {
        const auto& pose=panel.pose;
        const char* names[]={"3D","Motion","−","+","Reset view"};
        for(int i=0;i<int(std::size(views));++i) {
            if(i && !pose.threeD) break;
            auto r=views[i];
            bool on=i==0?pose.threeD:i==1 && pose.motion;
            box(r,on?0x203e3e:well,5);
            text(r.cx(),r.cy()+5,names[i],13,on?mint:muted,1,true);
        }
        if(pose.threeD) {
            for(int i=-13;i<=13;++i) for(int j=-5;j<=5;++j)
                disc(520+21*i,230+21*j,.92,edge,.54);
            panel.animate();
            panel.scene.paint(c);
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
            text(520,322,"Drag across the ridges to play",15,ink,1,true);
        }
        auto f=panel.flash;
        double a=f.intensity(now,.82);
        int n=a>0 ? f.key() : panel.hover;
        if(n>=0) {
            char msg[104];
            if(n==manualPad) snprintf(msg,sizeof msg,"Free scrape    ·    %.0f %%",(panel.motion&4095)/40.95);
            else if(n>=strokes) snprintf(msg,sizeof msg,"%s    /    %s    ·    MIDI %d",padName(n),strokeNames[f.stroke()],noteFor(n));
            else snprintf(msg,sizeof msg,"%s    ·    MIDI %d",padName(n),noteFor(n));
            text(520,367,msg,15,n<8?amber:mint,1,true,a>0?std::min(1.,a*4):1.);
        } else text(520,367,pose.threeD?"Drag the ridges to play    ·    Tap the rim to knock":"Hold K for a roll",15,ink,1,true);
        text(520,388,pose.threeD ? "Right-drag to rotate    ·    Wheel to zoom    ·    Hold Z to B for grooves"
            : "Hold Z to B for grooves    ·    Drag the keyboard to scroll",13,muted,1);
    }
    void controls() {
        for(int d=0;d<2;++d) {
            int x=20+d*814;
            box({x,87,186,307},well,10);
            disc(x+20,106,4,accents[d]);
            text(x+33,110,d?"SCRAPER":"INSTRUMENT",12,accents[d],0,true);
            auto r=profileBox(d);
            box(r,edge,5);
            text(r.x+8,r.cy()+5,option(Model+d,int(panel.values[Model+d])),14,ink,0,true);
            int u=r.x+r.w-15;
            line(u-4,r.cy()-2,u,r.cy()+2,accents[d],2);
            line(u+4,r.cy()-2,u,r.cy()+2,accents[d],2);
        }
        box({20,410,1000,119},well,9);
        for(int i=0;i<Model;++i) {
            Rect r=control(i);
            auto s=specs[i];
            double v=panel.values[i], u=(v-s.lo)/(s.hi-s.lo);
            char label[40];
            if(i==Tempo && v<40) snprintf(label,sizeof label,"Auto");
            else if(i==Division) snprintf(label,sizeof label,"%s",divisions[int(v)]);
            else snprintf(label,sizeof label,i==Master || i==Pitch ? "%.1f %s" : "%.0f %s",v,s.unit);
            if (i<8) {
                text(r.x,r.y+17,s.name,14,ink);
                text(r.x+r.w,r.y+17,label,14,accents[i/4],2,true);
                int y=r.y+36,x=Track{r.x,r.x+r.w-1}.pixel(u);
                line(r.x,y,r.x+r.w-1,y,bg,6);
                line((i==Pitch || i==Center || i==Angle)?r.cx():r.x,y,x,y,accents[i/4],4);
                disc(x,y,6,ink);
            } else {
                int x=r.cx(), y=470;
                unsigned accent=i<=Pan?amber:mint;
                if (i==Variation || i==Room) line(r.x,427,r.x,512,edge);
                text(x,434,s.name,14,ink,1,true);
                double start=.76*pi, end=start+1.48*pi*u;
#ifdef SURCO_PORTABLE_UI
                c.arc(x,y,25,start,2.24*pi,bg,4);
                if (end>start) c.arc(x,y,25,start,end,accent,4);
                disc(x,y+2,20,0x0b1519);
                disc(x,y,19,0x354950);
#else
                color(bg); cairo_new_sub_path(c); cairo_set_line_width(c,4);
                cairo_arc(c,x,y,25,start,2.24*pi); cairo_stroke(c);
                color(accent); cairo_arc(c,x,y,25,start,end); cairo_stroke(c);
                disc(x,y+2,20,0x0b1519);
                gradient(x,y-19,x,y+19,{0x536970,0x26383e});
                ellipse(x,y,19,19); cairo_fill(c);
#endif
                line(x+8*std::cos(end),y+8*std::sin(end),x+17*std::cos(end),y+17*std::sin(end),ink,3);
                text(x,515,label,14,accent,1,true);
            }
        }
    }
    static unsigned accentFor(int i) {return i<8?amber:i<strokes?mint:0xd1b1ff;}
    bool active(int i) const {return panel.flash.intensity(now,.26)>0 && panel.flash.key()==i;}
    void triggers() {
        text(24,568,"Strokes",15,amber,0,true);
        text(24,612,"Accents",15,mint,0,true);
        for (int n=0; n<pads; ++n) {
            Rect r=pad(n);
            unsigned accent=accentFor(n);
            bool lit=active(n);
            box(r,lit?accent:panel.hover==n?edge:n>=strokes?0x312c41:well,5);
            box({r.x+5,r.y+7,21,24},bg,4);
            char key[2]={char(std::toupper(keys[n])),0};
            text(r.x+15,r.cy()+5,key,13,accent,1,true);
            text(r.x+30,r.cy()+5,padName(n),n==24?11:n>=16?13:14,lit?bg:ink);
        }
#ifndef SURCO_PORTABLE_UI
        cairo_save(c);
        cairo_rectangle(c,keyboard.x,keyboard.y,keyboard.w,keyboard.h); cairo_clip(c);
#endif
        for (bool dark:{false,true}) for (int n=0; n<128; ++n) if (black(n)==dark) {
            auto r=pianoKey(n,panel.shift);
            if (r.x+r.w<keyboard.x || r.x>=keyboard.x+keyboard.w) continue;
            int k=action(n);
            bool lit=k>=0 && active(k);
            unsigned rgb=k>=0 ? accentFor(k) : 0x63757a;
            box(r,dark?0x0c161c:k>=0?ink:0x8e9c9d,3);
            if (k>=0 || n==stop) {
                box({r.x+2,r.y+r.h-6,r.w-4,4},n==stop?0xed826a:rgb,1);
                if (lit) box(r,rgb,3);
                char number[8];
                snprintf(number,sizeof number,"%d",n);
                text(r.cx(),r.y+r.h-10,number,11,dark && !lit?ink:bg,1,true);
            }
        }
#ifdef SURCO_PORTABLE_UI
        box({0,keyboard.y,keyboard.x,keyboard.h},bg);
        box({keyboard.x+keyboard.w,keyboard.y,Canvas::width-keyboard.x-keyboard.w,keyboard.h},bg);
#else
        cairo_restore(c);
#endif
    }
public:
#ifdef SURCO_PORTABLE_UI
    Draw(Portable& context, Panel& p, Canvas view, bool multi=false):c(context),panel(p) {
        c.begin(view,bg);
#else
    Draw(cairo_t* context, Panel& p, Canvas view, bool multi=false):c(context),panel(p) {
        cairo_save(c);
        color(bg); cairo_paint(c);
        cairo_translate(c,view.x(),view.y()); cairo_scale(c,view.scale(),view.scale());
        cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);
#endif
        box({0,0,1040,72},well);
        for(int i=0;i<6;++i) {
            int x=24+i*6;
            line(x,46+i%2,x+4,27-i%2,amber,3.5);
        }
        line(28,37,60,19,mint,4);
        text(75,45,"Surco",29,ink,0,true);
        text(189,43,multi?"MULTI":"PULSO",12,muted,0,true);
        for(int i=0;i<int(std::size(kits));++i) {
            Rect r=kit(i);
            bool chosen=kits[i].model==int(panel.values[Model]);
            box(r,chosen?ink:edge,5);
            text(r.cx(),r.cy()+5,kits[i].name,13,chosen?bg:ink,1,true);
        }
        box(panic,0x493439,5);
        box({890,31,10,10},0xff9b84,1);
        text(911,41,"Stop",14,0xffad95,0,true);
        text(1008,41,"Space",13,ink,2);
        stage(); controls(); triggers(); menu();
#ifndef SURCO_PORTABLE_UI
        cairo_restore(c);
#endif
        panel.dirty=panel.flash.intensity(now,.85)>0;
    }
};
} // namespace surco
