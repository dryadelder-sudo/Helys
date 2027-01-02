#pragma once
// Camera-space view models, independent of world collision, actor art and renderer.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#include <utility>

namespace devilution::first_person {
struct WeaponPoint { double x=0,y=0,z=0; };
struct WeaponFace { std::array<WeaponPoint,3> points{}; uint8_t role=0; bool rotor=false; };
enum WeaponAttachment : unsigned { Chamber, Muzzle, Barrel0, Orb0=8, Grip=14, Trigger, Optic, BarrelPivot, AttachmentCount };
struct WeaponModel {
    WeaponPoint pivot{};
    std::vector<WeaponFace> faces;
    std::array<WeaponPoint,AttachmentCount> attachments{};
    bool energy=false;
    double orbRadius=0.;
};
inline bool ParseEnergyWeaponModel(const uint8_t *bytes,size_t size,WeaponModel &out)
{
    constexpr size_t header=8+AttachmentCount*12;
    if(size<header)return false;
    const auto u32=[](const uint8_t *p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);};
    const auto scalar=[&](const uint8_t *p){const uint32_t bits=u32(p);float v;std::memcpy(&v,&bits,sizeof(v));return double(v);};
    const auto point=[&](const uint8_t *p){return WeaponPoint{scalar(p),scalar(p+4),scalar(p+8)};};
    const auto valid=[](WeaponPoint p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z)&&std::max({std::abs(p.x),std::abs(p.y),std::abs(p.z)})<=1.5;};
    const auto n=u32(bytes+4);
    if(!n||n>25000||size!=header+size_t(n)*37)return false;
    WeaponModel candidate;
    candidate.energy=true;
    for(unsigned i=0;i<AttachmentCount;++i){
        candidate.attachments[i]=point(bytes+8+i*12);
        if(!valid(candidate.attachments[i]))return false;
    }
    candidate.pivot=candidate.attachments[Chamber];
    candidate.faces.reserve(n);
    for(unsigned i=0;i<n;++i){
        const auto *p=bytes+header+i*37;
        if(*p>6||(*p&3)==3)return false;
        WeaponFace f{{point(p+1),point(p+13),point(p+25)},uint8_t(*p&3),bool(*p&4)};
        for(auto v:f.points)if(!valid(v))return false;
        candidate.faces.push_back(f);
        if(f.role==2)for(const auto &v:f.points){
            double nearest=10.;
            for(unsigned j=0;j<6;++j){
                const auto &c=candidate.attachments[Orb0+j];
                nearest=std::min(nearest,std::hypot(v.x-c.x,v.z-c.z));
            }
            candidate.orbRadius=std::max(candidate.orbRadius,nearest);
        }
    }
    out=std::move(candidate);return true;
}
inline bool ParseWeaponModel(const uint8_t *bytes,size_t size,WeaponModel &out)
{
    if(!bytes||size<12||bytes[0]!='H'||bytes[1]!='W'||bytes[2]!='M')return false;
    if(bytes[3]=='2')return ParseEnergyWeaponModel(bytes,size,out);
    if(bytes[3]!='1')return false;
    const auto u16=[](const uint8_t *p){return unsigned(p[0])|(unsigned(p[1])<<8);};
    const auto field=[&](const uint8_t *p){const int v=int(u16(p));return (v>=32768?v-65536:v)/16384.0;};
    const auto point=[&](const uint8_t *p){return WeaponPoint{field(p),field(p+2),field(p+4)};};
    const auto valid=[](WeaponPoint p){return std::max({std::abs(p.x),std::abs(p.y),std::abs(p.z)})<=1.5;};
    const unsigned n=u16(bytes+4);
    if(!n||n>2500||size!=12+size_t(n)*19)return false;
    WeaponModel candidate;
    candidate.pivot=point(bytes+6);
    if(!valid(candidate.pivot))return false;
    candidate.faces.reserve(n);
    for(unsigned i=0;i<n;++i){
        const auto *p=bytes+12+i*19;
        if(*p>2)return false;
        WeaponFace f{{point(p+1),point(p+7),point(p+13)},*p,*p==1};
        for(auto v:f.points)if(!valid(v))return false;
        candidate.faces.push_back(f);
    }
    out=std::move(candidate);return true;
}
struct WeaponScreenFace {
    std::array<std::array<float,2>,3> points{};
    double depth=0;
    std::array<double,3> reciprocalDepth{};
    uint8_t role=0,shade=0;
};
// Right-handed source: +Y muzzle-forward, +Z up. Camera projection is fixed
// independent of world FOV. Rotor turns about its authored Y-axis pivot.
inline WeaponPoint SpinWeaponPoint(WeaponPoint p,WeaponPoint pivot,double angle)
{
    const double x=p.x-pivot.x,z=p.z-pivot.z;
    const double c=std::cos(angle),s=std::sin(angle);
    return {pivot.x+x*c+z*s,p.y,pivot.z+z*c-x*s};
}
// Inventory draws hand index 0 on screen-left and index 1 on screen-right.
// The authored firearm pose is right-handed; mirror its complete camera pose
// only for the left inventory slot (including attachments and recoil).
constexpr bool InventoryHandMirrored(unsigned hand) { return hand == 0; }

struct WeaponViewPose {
    double scale, focal, offsetX, offsetY, offsetZ, yawC, yawS, pitchC, pitchS, bob;
    int width,height;
    bool mirror;
    WeaponViewPose(unsigned family,int w,int h,double b,bool zoom,double recoil,bool mirrored,bool energetic=false)
        : scale(std::array<double,3>{0.55,0.93,0.86}[family]), focal(h*1.05), offsetX(zoom?0.:.24),
          offsetY(zoom?.82:std::array<double,3>{1.02,1.15,1.15}[family]),
          offsetZ(zoom?-.25:std::array<double,3>{-.14,-.13,-.12}[family]),
          bob(b),width(w),height(h),mirror(mirrored)
    {
        // Extended-arm FPS pose: move the energy mesh away from the
        // camera and reduce inward/upward rotation. Preserve zoom and T1.
        // T1 retains the exact accepted legacy pose.
        if(energetic){
            scale=zoom?.57:std::array<double,3>{.47,.75,.66}[family];
            offsetX=zoom?0.:std::array<double,3>{.47,.60,.60}[family];
            offsetY=zoom?1.30:std::array<double,3>{1.85,2.10,2.13}[family];
            offsetZ=zoom?-.29:std::array<double,3>{-.28,-.30,-.28}[family];
        }
        const double yaw=energetic&&!zoom?-(.30-0.17453292519943295):std::atan2(-offsetX,4.-offsetY);
        const double pitch=(energetic&&!zoom?.22:std::atan2(-offsetZ,4.-offsetY))+recoil;
        yawC=std::cos(yaw);yawS=std::sin(yaw);pitchC=std::cos(pitch);pitchS=std::sin(pitch);
    }
    WeaponPoint Camera(WeaponPoint v) const
    {
        v={v.x,v.y*pitchC-v.z*pitchS,v.y*pitchS+v.z*pitchC};
        WeaponPoint p{offsetX+scale*(v.x*yawC+v.y*yawS),offsetY+scale*(v.y*yawC-v.x*yawS),offsetZ+scale*v.z};
        if(mirror)p.x=-p.x;
        return p;
    }
    std::array<float,2> Screen(WeaponPoint p) const
    {
        return {float(width*.5+focal*p.x/p.y),float(height*.5-focal*p.z/p.y+bob)};
    }
};
inline WeaponPoint WeaponAnchor(const WeaponModel &model,unsigned anchor,unsigned family,double spin)
{
    auto p=model.attachments[anchor];
    if((family==2 && anchor>=Barrel0 && anchor<Orb0)||(family!=1 && anchor>=Orb0 && anchor<Grip))
        p=SpinWeaponPoint(p,model.pivot,spin);
    return p;
}
inline void ProjectWeaponModelInto(const WeaponModel &model,unsigned family,
    int width,int height,double bob,double spin,bool zoom,double recoil,bool mirror,std::vector<WeaponScreenFace> &result)
{
    result.clear();
    if(family>2||width<=0||height<=0)return;
    const WeaponViewPose pose(family,width,height,bob,zoom,recoil,mirror,model.energy);
    const double rotorC=std::cos(spin),rotorS=std::sin(spin);
    result.reserve(model.faces.size());
    for(const auto &face:model.faces){
        std::array<WeaponPoint,3> p{};
        WeaponScreenFace f;f.role=face.role;
        bool valid=true;
        for(unsigned i=0;i<3;++i){
            auto v=face.points[i];
            if(face.rotor){
                const double x=v.x-model.pivot.x,z=v.z-model.pivot.z;
                v={model.pivot.x+x*rotorC+z*rotorS,v.y,model.pivot.z+z*rotorC-x*rotorS};
            }
            p[i]=pose.Camera(v);
            if(p[i].y<=0.12){valid=false;break;}
            f.points[i]=pose.Screen(p[i]);
            f.depth+=p[i].y/3;
            f.reciprocalDepth[i]=1.0/p[i].y;
        }
        if(!valid)continue;
        const WeaponPoint a{p[1].x-p[0].x,p[1].y-p[0].y,p[1].z-p[0].z};
        const WeaponPoint b{p[2].x-p[0].x,p[2].y-p[0].y,p[2].z-p[0].z};
        const WeaponPoint n{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
        const double len=std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z);
        if(len<1e-10)continue;
        // Two-sided materials support the supplied art's disconnected components.
        f.shade=uint8_t(std::clamp(int(7*std::abs((n.x*.35-n.y*.5+n.z*.79)/len)),0,7));
        result.push_back(f);
    }
}
inline std::vector<WeaponScreenFace> ProjectWeaponModel(const WeaponModel &model,unsigned family,
    int width,int height,double bob,double spin,bool zoom,double recoil=0,bool mirror=false)
{
    std::vector<WeaponScreenFace> result;
    ProjectWeaponModelInto(model,family,width,height,bob,spin,zoom,recoil,mirror,result);
    return result;
}
// Lower only the single, unzoomed pistol and sniper view models a little.
inline double SingleWeaponVerticalOffset(unsigned family,int height,bool zoom,bool dual)
{
    if(zoom||dual||family>2)return 0.;
    return height*std::array<double,3>{8.0/480.0,5.0/480.0,0.0}[family];
}
// Shrink both hands around screen center, then lift and separate them so the
// front portions remain visible above the shared Overcharge HUD.
inline void ApplyDualWeaponPose(WeaponScreenFace &face,int width,int height,bool mirror)
{
    for(auto &point:face.points) {
        point[0]=point[0]*.72F+width*(mirror?.10F:.18F);
        point[1]=point[1]*.72F+height*.17F;
    }
}
template<class Surface>
inline void RasterWeaponFace(const Surface &out,const WeaponScreenFace &face,uint8_t color,std::vector<float> &depth)
{
    const auto &p=face.points;
    const auto edge=[](const auto &a,const auto &b,double x,double y){return (b[0]-a[0])*(y-a[1])-(b[1]-a[1])*(x-a[0]);};
    const double area=edge(p[0],p[1],p[2][0],p[2][1]);
    if(std::abs(area)<1e-5)return;
    const int left=std::max(0,int(std::floor(std::min({p[0][0],p[1][0],p[2][0]}))));
    const int right=std::min(out.w()-1,int(std::ceil(std::max({p[0][0],p[1][0],p[2][0]}))));
    const int top=std::max(0,int(std::floor(std::min({p[0][1],p[1][1],p[2][1]}))));
    const int bottom=std::min(out.h()-1,int(std::ceil(std::max({p[0][1],p[1][1],p[2][1]}))));
    if(depth.size()!=size_t(out.w())*out.h())return;
    for(int y=top;y<=bottom;++y)for(int x=left;x<=right;++x) {
        const double a=edge(p[1],p[2],x+.5,y+.5)/area,b=edge(p[2],p[0],x+.5,y+.5)/area,c=edge(p[0],p[1],x+.5,y+.5)/area;
        if(a<0||b<0||c<0)continue;
        const float inv=static_cast<float>(a*face.reciprocalDepth[0]+b*face.reciprocalDepth[1]+c*face.reciprocalDepth[2]);
        auto &z=depth[size_t(y)*out.w()+x];
        if(inv>z){z=inv;*out.at(x,y)=color;}
    }
}
} // namespace devilution::first_person

