// SPDX-License-Identifier: MIT
#pragma once
#include "Controls.hpp"

namespace surco {
// A scraper follows the local normal as it travels around the shell.
// Lean is transverse roll about the direction of travel. It changes loading
// across the rake independently of the existing longitudinal Angle.
struct Contact {
    static constexpr int maxTips=10;
    std::array<double,maxTips> loads{};
    double coverage=1;
    int tips=0;
    double lean=0;

    static constexpr double offset(int k,int n) {return n>1?2.*k/(n-1)-1.:0.;}
    void update(int n,double roll) {
        if(n==1) roll=0;
        if(tips==n && lean==roll) return;
        tips=n; lean=roll;
        double sum=0, squares=0;
        for(int k=0;k<n;++k) {
            // The outer end unloads first. Bend the flexible tips over a
            // finite range instead of switching them at an integer count.
            double lift=std::abs(roll)-roll*offset(k,n);
            double compression=std::clamp((1.50-lift)/1.30,0.,1.);
            double w=compression*compression*(3-2*compression);
            loads[k]=w;
            sum+=w; squares+=w*w;
        }
        // Preserve total normal load while limiting concentration on a tip.
        // Effective contact width controls the continuous rubbing energy.
        double redistribute=n/std::max(sum,n/3.);
        for(int k=0;k<n;++k) loads[k]*=redistribute;
        coverage=sum*sum/(n*std::max(squares,1.e-12));
    }
};

// Two signed displacements and a validity bit fit exactly in one float.
// Report the smoothed contact to the editor independently of its knobs.
constexpr unsigned packSurface(double y,double lean) {
    auto pack=[](double v) {return unsigned(std::lround(v*1023)+1023);};
    return (1u<<22) | pack(y) | (pack(lean)<<11);
}
constexpr float displacement(unsigned bits) {return (int(bits&2047)-1023)/1023.f;}
} // namespace surco
