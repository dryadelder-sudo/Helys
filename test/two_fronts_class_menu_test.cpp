#include "two_fronts/class_menu.hpp"
#include <cassert>
using namespace devilution::two_fronts;
int main()
{
    for (unsigned id=0;id<7;++id) {
        assert(GroupForClass(id)==(id<3?ClassGroup::Diablo:id<6?ClassGroup::Hellfire:ClassGroup::Helys));
        assert(ClassAvailable(id,true,false,false,false,true));
        assert(ClassAvailable(id,false,false,false,false,true)==(id<3||id==6));
        assert(ClassAvailable(id,true,false,true,false,true)==(id<6));
        assert(ClassAvailable(id,true,true,false,false,true)==(id<3));
        assert(ClassAvailable(id,true,false,false,false,false)==(id<6));
    }
    assert(!ClassAvailable(6,true,false,false,true,true));
    assert(!ClassAvailable(7,true,false,false,false,true));
}
