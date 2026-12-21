// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/dsp/modelling.hpp"
#include "Contact.hpp"
#include "Motion.hpp"
#include <pm/dsp/resonators.hpp>
#include <numbers>

namespace surco {
class Scrape {
    static constexpr double pi=std::numbers::pi;
    struct Random {
        uint32_t state=1;
        double sample() {
            state^=state<<13; state^=state>>17; state^=state<<5;
            return state*(2./4294967296.)-1;
        }
    } noise;
    struct Band {
        pm::dsp::Resonator shell, contact;
        double body=0, rasp=0, coupling=1;
    };
    Band modes[std::size(centers)]{};
    Contact contactPatch;
    bool surface=false;
    double lateral=0;
    std::array<double,4> azimuth{1,1,1,1};
    double rate=48000, lastPitch=-100, footprint=-1, gain=0, friction=0, decay=0, scatter=0;
    double p=.5, elapsed=0, level=0, strength=0;
    execution::Recipe motion;
    double destination=.5, edge=0, gap=0, hold=0, smooth=0;
    // A flexible rake stores energy on first contact. Unloading the tines
    // produces a short, diffuse attack in addition to individual ridge hits.
    double flex=0, loss=0, liftStep=0, release=1;
    bool metal=false, lifting=false;
    int model=-1, tool=-1, teeth=0, rows=0, tail=0;
    bool active=false, hand=false;
    // A fixed map keeps the very same tooth under the stick on the return pass.
    std::array<double,132> marks{};
    std::array<double,10> offset{};
    std::array<int,10> index{};
    std::array<double,10> stagger{};
    static double sqr(double x) {return x*x;}
    void tune(pm::dsp::Resonator& m,double hz,double width) {
        double r=std::exp(-pi*width/rate), a=2*pi*std::min(.48,hz/rate);
        m.c=r*std::cos(a); m.s=r*std::sin(a);
        double d=m.c*m.c-m.s*m.s;
        // Unit impulse energy and a guard band at Nyquist.
        double norm=.5*(1/(1-r*r)-(1-d)/(1-2*d+r*r*r*r));
        m.drive=std::clamp((.49-hz/rate)*18.,0.,1.)/std::sqrt(std::max(norm,.00001));
    }
    void place(double pos) {
        p=pos;
        for(int k=0;k<teeth;++k)
            index[k]=int(std::lower_bound(marks.begin(),marks.begin()+rows,p+offset[k])-marks.begin());
    }
    double cross(double next) {
        double sum=0;
        for(int k=0;k<teeth;++k) {
            double u=next+offset[k];
            int& i=index[k];
            // Adjacent ridges, even on a low-rate host with a very fast rake.
            // Even a lifted tine advances its cursor and noise stream. On
            // recontact it cannot replay ridges crossed while in the air.
            double load=surface?contactPatch.loads[k]:1.;
            while(i<rows && u>marks[i]) sum+=load*(1+stagger[k]*.22+.17*noise.sample()),++i;
            while(i>0 && u<=marks[i-1]) sum+=load*(.92-stagger[k]*.2+.17*noise.sample()),--i;
        }
        p=next;
        return sum;
    }
public:
    pm::model::Response responseModel;
    void reset(double sr) {
        *this=Scrape{};
        rate=sr;
        smooth=1-std::exp(-125/rate);
    }
    void configure(const Patch& patch,double pitch,double angle) {
        int id=int(patch[Model]),pick=int(patch[Tool]),n=ridges(patch);
        const auto& f=profiles[id];
        bool changed=model!=id;
        bool entering=!surface;
        surface=true;
        if(changed || n!=rows || tool!=pick) {
            if(changed) {
                for(auto& m:modes) m={};
                friction=flex=0;
                footprint=-1;
            }
            model=id; tool=pick; rows=n; teeth=prongs(patch);
            scatter=f.roughness;
            if(pick==1) scatter*=.47;
            if(pick==2) scatter=.57;
            if(pick==3) scatter=.92;
            if(pick==4) scatter=.20;
            Random map{0x2581fc87u+unsigned(model)*177};
            for(int i=0;i<rows;++i)
                marks[i]=(i+.5+(.065+.22*scatter)*map.sample())/rows;
            for(int j=0;j<teeth;++j) {
                stagger[j]=map.sample();
                offset[j]=teeth==1?0:(.36*stagger[j]+double(j)/teeth-.5)/rows;
            }
            place(p);
            decay=std::exp(-1/(rate*(.00063+.003*scatter)));
        }
        if(surface && (entering || contactPatch.tips!=teeth))
            orient(patch[Lateral]*.01,patch[Lean]*.01);
        // At a grazing angle multiple tines share a wider contact area.
        // Suppress the shorter spatial wavelengths in both drive paths.
        // Recompute the weights at control rate, only as the rake moves.
        double width=f.shape==Shape::Steel && teeth>1 ?
                     sqr(std::max(0.,(45-angle)/40)) : 0;
        if(width!=footprint) {
            footprint=width;
            for(size_t j=0;j<std::size(modes);++j)
                modes[j].coupling=(1+2.6*width)/sqr(1+width*sqr(centers[j]/6000.));
        }
        if(!changed && std::abs(pitch-lastPitch)<.001) return;
        lastPitch=pitch;
        double shift=std::exp2(pitch/12);
        gain=std::sqrt(rate/48000.);
        for(size_t j=0;j<std::size(modes);++j) {
            auto& m=modes[j];
            double hz=centers[j],bw=65+hz*.066;
            tune(m.shell,hz*shift,bw*(f.shape==Shape::Spring?.27:.78));
            tune(m.contact,hz*(.75+.25*shift),bw*1.22);
            double x=hz/13000.;
            m.body=f.weights[j]*(1.14-.36*x);
            m.rasp=f.weights[j]*(.88+.25*x);
        }
    }
    void orient(double y,double roll) {
        contactPatch.update(teeth,roll);
        if(lateral==y) return;
        lateral=y;
        // Approximate transverse mode shapes on the curved face. Alternate
        // lobes respond differently to each shoulder. Only the next drive
        // changes, never the pitch or the energy already in the resonators.
        double theta=1.03*y;
        double c=std::cos(theta),s=std::sin(theta),x=c,z=s;
        for(int i=0;i<4;++i) {
            azimuth[i]=.70+.30*x+(i%2?-.48:.48)*z;
            double next=x*c-z*s;
            z=z*c+x*s; x=next;
        }
    }
    void start(execution::Recipe recipe,double v,double maxSeconds=5) {
        motion=recipe;motion.set(execution::Duration,std::min(recipe[execution::Duration],maxSeconds*1000));
        hand=false;active=true;elapsed=0;place(motion.position(0));
        metal=profiles[model].shape==Shape::Steel;
        // Normal momentum and sustained contact load are independent. Material
        // changes contact compliance, never a named technique's loudness.
        strength=level=v;
        edge=motion[execution::Impact]*.01;
        loss=1-std::exp(-1/(rate*(.006+.011*scatter)));
        lifting=false;release=1;
        liftStep=1/(rate*std::max(.001,motion[execution::UnloadTime]*.001));
        gap=0;
    }
    void touch(double pos,double velocity) {
        hand=true; active=false; strength=level=velocity;
        edge=0; lifting=false; release=1;
        metal=profiles[model].shape==Shape::Steel;
        place(destination=pos);
    }
    // A simultaneous on/off pair from the editor is a one-shot trigger.
    void releaseTool() { if(active && elapsed>0) lifting=true; }
    void slide(double pos) { destination=pos; }
    void lift() {if(hand) { hand=false; hold=0; }}

    double position() const {return p;}
    double contact() const {return hold;}
    // Return dry modal and rubbing components. One moving tool excites one
    // shell. Reversals never clear the shell or re-trigger a recorded attack.
    void tick(double pressure,double angle,double grip,double& body,double& rasp) {
        body=rasp=0;
        double drive=0,amount=0,dir=0;
        hold=0;
        if(active || hand) {
            double next=p;
            if(hand) {
                next+=std::clamp((destination-p)*smooth,-6./rate,6./rate);
                if(std::abs(destination-p)<.00002) next=destination;
                amount=std::min(1.,std::abs(next-p)*rate*.74);
            } else {
                next=motion.position(elapsed);
                amount=motion.pressure(elapsed);
                if(lifting) {
                    release=std::max(0.,release-liftStep);
                    amount*=release;
                    if(release==0)active=false;
                }
                elapsed+=1000./rate;
                if(elapsed>=motion[execution::Duration]+motion[execution::Hold])active=false;
            }

            double speed=std::abs(next-p)*rate;
            dir=next>=p?1:-1;
            hold=std::clamp(strength*amount,0.,1.);
            double hits=cross(next);
            double energy=level*gain;
            if(hand)amount*=pressure;
            double acceleration=std::clamp(std::sqrt(speed*.44),0.,1.72);
            double excitation=amount*energy*acceleration;
            double intensity=hits/(teeth*rows/25.);
            double brush=scatter;
            drive=energy*edge+excitation*std::sqrt(intensity)*(.98-.70*brush);
            // Sliding friction remains between impacts. A crossing also
            // throws a short, exponentially decaying shower of microcontacts.
            double contact=sqr(excitation)*intensity*(.74+.35*brush);
            double delayed=metal && !hand ? .28*contact : 0;
            friction+=sqr(energy*edge)*.32+contact-delayed;
            flex+=delayed;
            gap=sqr(excitation)*sqr((teeth==1?(profiles[model].shape==Shape::Resin?.44:.34):.12)+1.06*brush)*(65/rate);
            if(surface) gap*=contactPatch.coverage;
            if(metal && edge>0) flex+=sqr(energy*edge)*2.4;
            edge=0;
            if(amount>0 || drive>0) tail=int(rate*.12);
        } else gap=0;
        if(tail<=0) return;
        --tail;
        double damp=grip;
        double scrape=std::sqrt(friction*(1-decay)+gap+flex*loss);
        friction*=decay;
        if(flex>1.e-18) flex*=std::max(0.,1-loss*(1+.83*damp+(lifting?4.:0.)));
        else flex=0;
        double force[6];
        for(auto& x:force) x=noise.sample()*scrape*1.73;
        double retain=1-damp*std::min(.75,3200./rate);
        double tilt=1.05*(angle-.5)+.39*(pressure-.5)+.10*dir+
                    (tool==2?.22:tool==1?-.2:tool==4?-.38:0);
        if(metal) tilt+=.18*damp-.20*dir+.18*(strength-.8);
        double positionColor=(p-.5)*.46;
        for(size_t j=0;j<std::size(modes);++j) {
            auto& m=modes[j];
            double high=(centers[j]-6500)/8100.;
            double color=m.coupling*std::clamp(1+tilt*high,.12,1.95);
            double point=1+((j%3==1)?positionColor:-positionColor);
            if(surface) point*=azimuth[j%azimuth.size()];
            responseModel.rotate(m.shell.x,m.shell.v,int(j),m.shell.s);
            responseModel.rotate(m.contact.x,m.contact.v,int(j),m.contact.s);
            body+=m.body*m.shell.step((j&1?-drive:drive)*color*point,retain);
            rasp+=m.rasp*m.contact.step(force[j%6]*color,1);
        }
        body*=1-.79*damp;
        rasp*=1-.35*damp;
        if(tail==0) {
            friction=flex=0;
            for(auto& m:modes) m.shell.v=m.shell.x=m.contact.x=m.contact.v=0;
        }
    }
};
} // namespace surco

