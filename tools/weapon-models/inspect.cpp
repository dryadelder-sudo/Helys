// Orthographic diagnostic of exact runtime triangles using native z-raster.
// This is an asset diagnostic, not a screenshot of the running game.
#include "fp/fp_weapon_energy.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
using namespace devilution::first_person;
struct Panel {
    int w() const { return 480; }
    int h() const { return 360; }
    mutable std::vector<uint8_t> pixels=std::vector<uint8_t>(size_t(w())*h());
    uint8_t *at(int x,int y) const {return &pixels[size_t(y)*w()+x];}
};
int main(int argc,char **argv){
    if(argc!=2)return 2;
    const char *names[]={"energy-revolver","energy-sniper","energy-gatling"};
    constexpr double angles[]={1.57079632679,3.14159265359,2.4};
    std::array<Panel,9> panels{};
    const auto palette=EnergyPalette[0];
    for(unsigned family=0;family<3;++family){
        std::ifstream in(std::string("assets/two_fronts/models/")+names[family]+".hwm",std::ios::binary);
        const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)),{});
        WeaponModel model;
        if(!ParseWeaponModel(bytes.data(),bytes.size(),model))return 1;
        for(unsigned view=0;view<3;++view){
            auto &panel=panels[family*3+view];
            std::vector<float> z(panel.pixels.size());
            const double yaw=angles[view],pitch=view==2?.27:0.;
            for(const auto &face:model.faces){
                WeaponScreenFace f;
                for(unsigned j=0;j<3;++j){
                    auto p=face.points[j];
                    const double h=p.x*std::cos(yaw)+p.y*std::sin(yaw),d=p.y*std::cos(yaw)-p.x*std::sin(yaw);
                    f.points[j]={float(240+155*h),float(180-155*(p.z*std::cos(pitch)-d*std::sin(pitch)))};
                    f.reciprocalDepth[j]=1.-.2*(d*std::cos(pitch)+p.z*std::sin(pitch));
                }
                const auto a=face.points[0],b=face.points[1],c=face.points[2];
                const WeaponPoint u{b.x-a.x,b.y-a.y,b.z-a.z},v{c.x-a.x,c.y-a.y,c.z-a.z};
                const WeaponPoint n{u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
                const double len=std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z);
                if(len<1e-10)continue;
                const auto shade=unsigned(std::clamp(int(7*std::abs((n.x*.35-n.y*.5+n.z*.79)/len)),0,7));
                RasterWeaponFace(panel,f,uint8_t(1+face.role*8+shade),z);
            }
        }
    }
    std::ofstream out(argv[1],std::ios::binary);
    out<<"P6\n1440 1080\n255\n";
    for(unsigned row=0;row<3;++row) for(int y=0;y<360;++y)for(unsigned col=0;col<3;++col)for(int x=0;x<480;++x){
        const auto v=*panels[row*3+col].at(x,y);
        const auto rgb=v?MaterialColor(palette,WeaponEnergy(1.,1.,1000),(v-1)/8,(v-1)%8):EnergyRGB{20,23,30};
        for(auto c:rgb)out.put(char(c));
    }
    return out?0:1;
}
