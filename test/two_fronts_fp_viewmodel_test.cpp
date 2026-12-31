#include "fp/fp_weapon_model.hpp"
#include "two_fronts/sono_laser.hpp"
#include "two_fronts/horizon.hpp"
#include <cassert>
#include <fstream>
#include <iterator>
#include <iostream>
using namespace devilution::first_person;
using namespace devilution::two_fronts;
struct TestSurface {
    int w() const { return 640; }
    int h() const { return 352; }
    mutable std::vector<uint8_t> pixels = std::vector<uint8_t>(size_t(w())*h());
    uint8_t *at(int x,int y) const { assert(x>=0&&x<w()&&y>=0&&y<h()); return &pixels[size_t(y)*w()+x]; }
};
int main() {
    constexpr const char *names[] = {"pistol","sniper","minigun"};
    for(unsigned family=0;family<3;++family) {
        std::ifstream in(std::string("assets/two_fronts/models/")+names[family]+".hwm",std::ios::binary);
        const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)),{});
        WeaponModel model;
        assert(ParseWeaponModel(bytes.data(),bytes.size(),model));
        assert(!ParseWeaponModel(bytes.data(),bytes.size()-1,model));
        const auto a=ProjectWeaponModel(model,family,640,352,0,0,false,0,false);
        const auto b=ProjectWeaponModel(model,family,640,352,0,0,false,0,true);
        const auto changed=ProjectWeaponModel(model,family,640,352,0,1.3,false,.1,false);
        assert(a.size()>100 && a.size()==b.size() && !changed.empty());
        for(size_t i=0;i<a.size();++i) for(unsigned j=0;j<3;++j) {
            assert(std::abs(a[i].points[j][0]+b[i].points[j][0]-640)<.01);
            assert(std::abs(a[i].points[j][1]-b[i].points[j][1])<.01);
        }
        TestSurface surface;
        std::vector<float> depth(surface.pixels.size());
        for(auto &face:a) RasterWeaponFace(surface,face,7,depth);
        const auto coverage=std::count(surface.pixels.begin(),surface.pixels.end(),7);
        std::cout << names[family] << ": " << a.size() << " projected triangles, " << coverage << " visible pixels\n";
        assert(coverage>1000);
        std::fill(surface.pixels.begin(),surface.pixels.end(),0);
        std::fill(depth.begin(),depth.end(),0);
        for(auto &face:b) RasterWeaponFace(surface,face,9,depth);
        assert(std::count(surface.pixels.begin(),surface.pixels.end(),9)==coverage);
        if(family==2) {
            const auto spun=ProjectWeaponModel(model,family,640,352,0,1.3,false,0,false);
            bool rotorMoved=false;
            for(size_t i=0;i<std::min(a.size(),spun.size());++i)
                if(a[i].role==1&&a[i].points!=spun[i].points) rotorMoved=true;
            assert(rotorMoved);
        }
    }
    TestSurface surface;
    std::vector<float> depth(surface.pixels.size());
    WeaponScreenFace front,back;
    front.points={{{10,10},{20,10},{10,20}}}; back.points=front.points;
    front.reciprocalDepth={2.,2.,2.}; back.reciprocalDepth={1.,1.,1.};
    RasterWeaponFace(surface,front,9,depth); RasterWeaponFace(surface,back,3,depth);
    assert(*surface.at(12,12)==9);
    FirearmClock left,right;
    int64_t mana=10000;
    assert(left.Tick(0,false,true,StarterItem::Pistol,1,true,mana,[](const auto&){return true;}));
    assert(left.ShotAgeMs(StarterItem::Pistol)==0 && right.ShotAgeMs(StarterItem::Pistol)==1000);
    left.Advance(50); assert(left.ShotAgeMs(StarterItem::Pistol)==50);
    left.ResetVisual(); assert(left.ShotAgeMs(StarterItem::Pistol)==1000);
    right.SpunUp(StarterItem::Gatling); right.Advance(50);
    assert(right.RotorMilliradians(StarterItem::Gatling)>0 && left.RotorMilliradians(StarterItem::Gatling)==0);
    assert(HorizonBlockPose(false,.5)==0 && HorizonBlockPose(true,.5)==1);
    assert(HorizonGuardPhase(HorizonBlockPose(true,.15))==.5);
    unsigned triangles=0;
    EmitHorizonGuard(HorizonGuardRig(.5,1.8,1.18),[&](const HorizonGuardFace&){++triangles;});
    assert(triangles==96);
}