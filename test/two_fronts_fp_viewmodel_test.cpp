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
    int width = 640, height = 352;
    int w() const { return width; }
    int h() const { return height; }
    mutable std::vector<uint8_t> pixels = std::vector<uint8_t>(size_t(w())*h());
    uint8_t *at(int x,int y) const { assert(x>=0&&x<w()&&y>=0&&y<h()); return &pixels[size_t(y)*w()+x]; }
};
static_assert(InventoryHandMirrored(0));
static_assert(!InventoryHandMirrored(1));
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
        // Full 16:9 480p framebuffer: the HUD begins at y=352; the
        // Overcharge bar begins at y=324. Test actual triangle coverage
        // above both in every family and both single/dual hand poses.
        for (bool dual : {false,true}) for (bool mirror : {false,true}) {
            TestSurface hud {854,480};
            std::vector<float> z(hud.pixels.size());
            const auto vertical=SingleWeaponVerticalOffset(family,hud.h(),false,dual);
            const auto baselineFaces=ProjectWeaponModel(model,family,hud.w(),hud.h(),0,0,false,0,mirror);
            auto faces=ProjectWeaponModel(model,family,hud.w(),hud.h(),vertical,0,false,0,mirror);
            assert(vertical==(dual ? 0. : std::array<double,3>{8.,5.,0.}[family]));
            assert(SingleWeaponVerticalOffset(family,hud.h(),true,dual)==0.);
            assert(baselineFaces.size()==faces.size());
            for(size_t k=0;k<faces.size();++k) for(unsigned j=0;j<3;++j) {
                assert(faces[k].points[j][0]==baselineFaces[k].points[j][0]);
                assert(std::abs(faces[k].points[j][1]-baselineFaces[k].points[j][1]-vertical)<.001);
                assert(faces[k].reciprocalDepth[j]==baselineFaces[k].reciprocalDepth[j]);
            }
            for (auto &face:faces) {
                if (dual) ApplyDualWeaponPose(face,hud.w(),hud.h(),mirror);
                RasterWeaponFace(hud,face,7,z);
            }
            int top=hud.h(), visible=0;
            for (int y=0;y<324;++y) for (int x=0;x<hud.w();++x) {
                if (*hud.at(x,y)!=7) continue;
                top=std::min(top,y);
                ++visible;
                assert(mirror ? x< hud.w()/2-7 : x> hud.w()/2+7);
            }
            std::cout << names[family] << " 480p dual=" << dual << " mirror=" << mirror
                      << " top=" << top << " above HUD=" << visible << "\n";
            assert(top>=215 && top<=280);
            assert(visible>1000);
        }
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
    // Real R24 framebuffer showed a sleeve descending from the top in PM_BLOCK.
    // In all nine poses, the mechanical arm must connect from below the field.
    for(unsigned i=0;i<HorizonPoseCount;++i) {
        const double phase=double(i)/(HorizonPoseCount-1);
        for (const auto dims : {std::array<int,2>{640,352},std::array<int,2>{1920,952}}) {
            const int w=dims[0],h=dims[1];
            const auto idle=HorizonViewAnchor(HorizonVisualState::Standby,w,h);
            const auto active=HorizonViewAnchor(HorizonVisualState::Block,w,h);
            assert(idle.bottomY-idle.height < h*.45);
            assert(active.bottomY==h*105/100);
            const double x=idle.centerX+(active.centerX-idle.centerX)*phase;
            const double y=idle.bottomY+(active.bottomY-idle.bottomY)*phase
                -(idle.height+(active.height-idle.height)*phase)*.5;
            const auto rig=HorizonViewGuardRig(phase,w,h,x,y);
            const auto project=[&](HorizonGuardPoint p) {
                const double depth=HorizonViewGuardDepth+p.forward;
                assert(depth>.25);
                return std::array<double,2>{x-p.left*h*.52/depth,y-p.z*h*.52/depth};
            };
            assert(project(rig.shoulder)[1]>h && project(rig.elbow)[1]>y);
            assert(std::abs(project(rig.shoulder)[0]-w*.10)<.01);
            unsigned count=0;
            EmitHorizonGuard(rig,[&](const HorizonGuardFace &f) {
                ++count;
                for(auto p:f.points) {
                    const auto v=project(p);
                    assert(v[1]>=y-h*.10);
                    assert(std::isfinite(v[0])&&std::isfinite(v[1]));
                }
            });
            assert(count==96);
        }
    }

}
