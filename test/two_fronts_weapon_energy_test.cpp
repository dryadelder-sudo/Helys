#include "fp/fp_weapon_energy.hpp"
#include "two_fronts/sono_laser.hpp"
#include <cassert>
#include <fstream>
#include <iterator>
#include <iostream>
#include <limits>
#include <sstream>
using namespace devilution::first_person;
using namespace devilution::two_fronts;
struct Surface {
    int w() const { return 854; }
    int h() const { return 480; }
    mutable std::vector<uint8_t> pixels=std::vector<uint8_t>(size_t(w())*h());
    uint8_t *at(int x,int y) const { return &pixels[size_t(y)*w()+x]; }
};
int main(){
    EnergyPresentation config;
    std::ifstream paletteFile("assets/two_fronts/models/energy-palette.txt");
    assert(ReadEnergyPresentation(paletteFile,config));
    assert(config.effectsQuality==1 && config.palette[0].energy==EnergyPalette[0].energy);
    assert(config.palette[3].energy==EnergyPalette[3].energy);
    assert(config.palette[3].ceramic==EnergyPalette[3].ceramic && config.palette[3].metal==EnergyPalette[3].metal);
    assert(config.palette[3].ceramic[0]>200 && config.palette[3].ceramic[1]<40);
    assert((ReticleRayEnd(854,480,3.0,2.0)==std::array<double,3>{427.,240.,.5}));
    assert((ReticleRayEnd(641,481,4.0,std::numeric_limits<double>::infinity())==std::array<double,3>{320.,240.,.25}));
    assert((ReticleRayEnd(1280,720,2.0,9.0)==std::array<double,3>{640.,360.,.5}));
    std::istringstream malformed("99");
    assert(!ReadEnergyPresentation(malformed,config) && config.effectsQuality==1);
    const auto max=std::numeric_limits<int64_t>::max();
    assert(ManaRatio(max,max)==1. && ManaRatio(0,max)==0. && ManaRatio(-1,max)==0.);
    assert(ManaRatio(max/2,max)>.49 && ManaRatio(max/2,max)<.51);
    assert(ManaRatio(1,0)==0.);
    assert(SmoothMana(.7,0.,1)==0.);
    const auto once=SmoothMana(0.,1.,100);
    assert(std::abs(once-SmoothMana(SmoothMana(0.,1.,50),1.,50))<1e-12);
    assert(WeaponEnergy(0.,10.,0).Aura()==0.);
    assert(WeaponEnergy(.5,10.,0).Emission(EnergyPalette[0])==.5);
    assert(std::abs(RevolverSpin(1,100)-6.283185307179586/6)<1e-12);
    assert(RevolverSpin(7,0)==0.);
    const char *names[]={"energy-revolver","energy-sniper","energy-gatling"};
    const unsigned counts[]={14208,17024,15744};
    unsigned pairs=0;
    for(unsigned family=0;family<3;++family){
        std::ifstream in(std::string("assets/two_fronts/models/")+names[family]+".hwm",std::ios::binary);
        const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)),{});
        WeaponModel model;
        assert(ParseWeaponModel(bytes.data(),bytes.size(),model) && model.energy);
        assert(model.faces.size()==counts[family]);
        assert(!ParseWeaponModel(bytes.data(),bytes.size()-1,model));
        for(unsigned j=0;j<6;++j){
            const auto base=WeaponAnchor(model,Orb0+j,family,0.);
            const auto rot=WeaponAnchor(model,Orb0+j,family,1.3);
            assert(std::abs(base.y-rot.y)<1e-8);
            assert((family==1)==(std::abs(base.x-rot.x)+std::abs(base.z-rot.z)<1e-8));
            if(family==2){
                const auto a=WeaponAnchor(model,Barrel0+j,family,0.);
                const auto b=WeaponAnchor(model,Barrel0+j,family,1.3);
                assert(std::abs(a.y-b.y)<1e-8);
                assert(std::abs(a.x-b.x)+std::abs(a.z-b.z)>1e-5);
            }
        }
        for(const auto &palette:EnergyPalette)
            for(double mana:{0.,.25,.5,1.})for(double oc:{.1,1.,5.,10.}){
                const auto v=WeaponEnergy(mana,oc,60);
                assert(v.mana==mana && v.overcharge==oc);
                const auto c=MaterialColor(palette,v,2,7);
                if(mana==0.)assert((c==EnergyRGB{0,0,0}));
                else assert(c[0]+c[1]+c[2]>0);
                assert((v.Aura()==0.)==(mana==0.||oc==.1));
                ++pairs;
            }
        // A slot swap mirrors actual mesh attachments, not the HUD or aim target.
        for (bool dual : {false,true}) {
            const WeaponViewPose left(family,854,480,0.,false,0.,InventoryHandMirrored(0),true);
            const WeaponViewPose right(family,854,480,0.,false,0.,InventoryHandMirrored(1),true);
            for (unsigned index = Muzzle; index < AttachmentCount; ++index) {
                const auto p = WeaponAnchor(model,index,family,.7);
                WeaponScreenFace l{}, r{};
                l.points[0]=left.Screen(left.Camera(p)); r.points[0]=right.Screen(right.Camera(p));
                if (dual) { ApplyDualWeaponPose(l,854,480,true); ApplyDualWeaponPose(r,854,480,false); }
                assert(std::abs(l.points[0][0]+r.points[0][0]-854)<.01);
                assert(std::abs(l.points[0][1]-r.points[0][1])<.01);
            }
        }
        for(bool dual:{false,true})for(bool mirror:{false,true}){
            Surface surface;
            std::vector<float> z(surface.pixels.size());
            auto faces=ProjectWeaponModel(model,family,surface.w(),surface.h(),SingleWeaponVerticalOffset(family,surface.h(),false,dual),.7,false,0.,mirror);
            for(auto &face:faces){
                if(dual)ApplyDualWeaponPose(face,surface.w(),surface.h(),mirror);
                RasterWeaponFace(surface,face,uint8_t(face.role+1),z);
            }
            const auto above=std::count_if(surface.pixels.begin(),surface.pixels.begin()+surface.w()*324,[](uint8_t v){return v!=0;});
            const auto energy=std::count(surface.pixels.begin(),surface.pixels.begin()+surface.w()*324,uint8_t(3));
            std::cout<<names[family]<<" dual="<<dual<<" mirror="<<mirror<<" above HUD="<<above<<" energy="<<energy<<"\n";
            assert(above>1000 && energy>10);
        }
    }
    assert(pairs==192);
    std::cout<<"192 material cases + 12 native projection/depth cases PASS\n";
}
