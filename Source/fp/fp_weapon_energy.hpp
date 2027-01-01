#pragma once
#include "fp/fp_weapon_model.hpp"
#include <cstdint>
#include <istream>

namespace devilution::first_person {
using EnergyRGB = std::array<int,3>;
struct EnergyMaterial {
    EnergyRGB energy, ceramic;
    EnergyRGB metal {40,48,57};
    std::array<double,3> roughness{.38,.30,.22};
    std::array<double,3> metalness{.75,.15,0.};
    double baseEmissive=1.;
};
// Provisional palette, deliberately separate from geometry. CPU indexed
// color fallback quantizes this profile; a future GPU renderer can reuse it.
inline constexpr std::array<EnergyMaterial,4> EnergyPalette {{
    {{30,205,255},{224,235,245}},
    {{40,255,125},{175,184,199}},
    {{185,65,255},{70,65,86}},
    {{255,190,35},{235,22,32},{155,12,24}}
}};
struct EnergyPresentation {
    std::array<EnergyMaterial,4> palette=EnergyPalette;
    unsigned effectsQuality=1;
};
inline bool ReadEnergyPresentation(std::istream &in,EnergyPresentation &out)
{
    EnergyPresentation candidate;
    if(!(in>>candidate.effectsQuality)||candidate.effectsQuality>2)return false;
    for(auto &m:candidate.palette){
        for(auto *rgb:{&m.energy,&m.ceramic,&m.metal})
            for(auto &c:*rgb)if(!(in>>c)||c<0||c>255)return false;
        for(unsigned role=0;role<3;++role)
            if(!(in>>m.roughness[role]>>m.metalness[role])
                ||!std::isfinite(m.roughness[role])||!std::isfinite(m.metalness[role])
                ||m.roughness[role]<0.||m.roughness[role]>1.||m.metalness[role]<0.||m.metalness[role]>1.)return false;
        if(!(in>>m.baseEmissive)||!std::isfinite(m.baseEmissive)||m.baseEmissive<0.||m.baseEmissive>4.)return false;
    }
    out=candidate;return true;
}
inline double ManaRatio(int64_t current,int64_t maximum)
{
    if(current<=0||maximum<=0)return 0.;
    if(current>=maximum)return 1.;
    return double(current)/double(maximum);
}
inline double SmoothMana(double shown,double target,unsigned elapsedMs)
{
    if(target==0.)return 0.; // zero mana must never show residual energy
    const double alpha=1.-std::exp(-double(elapsedMs)/90.);
    return std::clamp(shown+(target-shown)*alpha,0.,1.);
}
struct EnergyVisual {
    double mana=0., overcharge=1., pulse=0.;
    double Aura() const { return mana*std::clamp((overcharge-.1)/9.9,0.,1.); }
    double Emission(const EnergyMaterial &m) const { return m.baseEmissive*mana; }
};
inline EnergyVisual WeaponEnergy(double mana,double overcharge,unsigned ageMs)
{
    return {std::clamp(mana,0.,1.),std::clamp(overcharge,.1,10.),mana*std::max(0.,1.-double(ageMs)/150.)};
}
inline EnergyRGB MaterialColor(const EnergyMaterial &m,const EnergyVisual &v,unsigned role,unsigned shade)
{
    const double light=.44+.10*shade;
    const double specular=role<2?m.metalness[role]*(1.-m.roughness[role])*.18*std::pow(shade/7.,4):0.;
    EnergyRGB rgb=role==0?m.metal:role==1?m.ceramic:m.energy;
    const double k=role==2?v.Emission(m)*(.72+.04*shade):light+specular;
    for(auto &c:rgb)c=std::clamp(int(c*k),0,255);
    return rgb;
}
// Native game aim uses tile coordinates for collision. Render the paid beam
// at the reticle pixel instead of projecting the center of the target tile;
// keep its native depth and clip it to a nearer visible surface if present.
inline std::array<double,3> ReticleRayEnd(int width,int height,double nativeDepth,double surfaceDepth)
{
    const double depth=std::max(.15,std::min(nativeDepth,surfaceDepth));
    return {double(width/2),double(height/2),1./depth};
}
inline double RevolverSpin(uint64_t serial,unsigned age)
{
    constexpr double turn=6.283185307179586/6.;
    if(serial==0)return 0.;
    return double((serial-1)%6)*turn+turn*std::min(1.,double(age)/100.);
}
} // namespace devilution::first_person
