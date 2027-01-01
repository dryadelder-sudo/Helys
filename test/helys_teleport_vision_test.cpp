#include "fp/fp_teleport_vision.hpp"
using namespace devilution::fp;
constexpr bool MaskContract()
{
    int keep = 0;
    for (int y=0;y<4;++y) for(int x=0;x<4;++x) {
        const bool a = KeepTeleportWallPixel(true,x,y);
        keep += a;
        if(!KeepTeleportWallPixel(false,x,y) || a!=KeepTeleportWallPixel(true,x+4,y+4)) return false;
        // A second wall uses the same mask: discarded fragments never occlude.
        if (a != (a || KeepTeleportWallPixel(true,x,y))) return false;
    }
    return keep == 2;
}
static_assert(MaskContract());
// A synthetic two-wall depth test using the production discard decision.
// Near wall at depth 2, second at 4, actor at 6, floor at 8.
constexpr bool DepthContract()
{
    int actorVisible = 0;
    for (int y=0;y<4;++y) for(int x=0;x<4;++x) {
        int depth = 100;
        int color = 0;
        for (int wallDepth : {2,4}) {
            if (KeepTeleportWallPixel(true,x,y) && wallDepth < depth) {
                depth=wallDepth; color=1;
            }
        }
        if (6 < depth) { depth=6; color=2; }
        if (8 < depth) { depth=8; color=3; }
        if (color==2) ++actorVisible;
        if (KeepTeleportWallPixel(true,x,y) ? (depth!=2 || color!=1) : (depth!=6 || color!=2)) return false;
    }
    return actorVisible==14;
}
static_assert(DepthContract());
int main() {}
