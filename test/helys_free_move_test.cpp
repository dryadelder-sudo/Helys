#include "fp/fp_free_move.hpp"
#include <cassert>
#include <cmath>
using namespace devilution::fp;
int main()
{
    auto near = [](float a,float b){return std::abs(a-b)<0.0001F;};
    const auto zero=FreeMoveAnalog(5,2,100);
    assert(zero.x==0 && zero.y==0);
    const auto partial=FreeMoveAnalog(35,21,100);
    assert(partial.x>0 && partial.y>0 && near(partial.x/partial.y,35.F/21.F));
    assert(std::hypot(partial.x,partial.y)<0.5F);
    const auto edge=FreeMoveAnalog(200,100,100);
    assert(near(std::hypot(edge.x,edge.y),1) && near(edge.x/edge.y,2));
    const auto unit=FreeMoveUnit({1,1});
    assert(near(std::hypot(unit.x,unit.y),1));
    const auto moved=TransferCellFraction({17.31F,11.67F},24,32,.2F);
    assert(near(moved.x,24.31F) && near(moved.y,32.67F));
    const auto clipped=TransferCellFraction({17.01F,11.95F},24,32,.2F);
    assert(near(clipped.x,24.2F) && near(clipped.y,32.8F));
}
