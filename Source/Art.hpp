// SPDX-License-Identifier: MIT
#pragma once
#include "Controls.hpp"
#include "vendor/pulso/art/include/pulso/art/scrapers.hpp"

namespace surco {
namespace art=pulso::art::scrapers;
constexpr unsigned paint[]={0xeaa243,0xcf7137,0xbac8d5,0xd5be95,0x91a9bd,
                             0xd89432,0xdb673a,0xf5c475,0xc9d8e1,0xeeae54,0xb67644,0xb7c1cd,
                             0xf4b66d,0xb77949,0xef7945,0xd79832,0xb75837,0x97acb9};
static_assert(std::size(paint)==std::size(profiles));
inline void appearance(art::Pose& h,const Patch& p) {
    using F=art::Form;
    constexpr F forms[]={F::Gourd,F::Slim,F::Steel,F::Resin,F::Fish,F::Spring,F::Cane};
    auto id=int(p[Model]);
    h.form=forms[int(profiles[id].shape)];
    h.finish=paint[id]; h.ridges=ridges(p); h.tines=prongs(p);
    h.ribbed=id==11;
    h.springs=profiles[id].tines;h.angle=p[Angle]/90;
}
} // namespace surco
