#include "two_fronts/class_menu.hpp"
#include <cassert>
using namespace devilution::two_fronts;
static_assert(MarineNativeReadiness.Playable());
static_assert(!MarineNativeReadiness.Ready());
static_assert(!MarineReadiness{true,true,true,true,false,false,false}.Playable());
static_assert(MarineReadiness{true,true,true,true,false,false,true}.Playable());
static_assert(MarineReadiness{true,true,true,true,true,true,true}.Ready());
static_assert(!MarineReadiness{true,true,true,true,true,false,true}.Ready());
static_assert(NativeClassLoadAllowed(5,6,false,false,false,false));
static_assert(!NativeClassLoadAllowed(6,6,false,false,false,true));
static_assert(!NativeClassLoadAllowed(6,7,false,false,false,false));
static_assert(NativeClassLoadAllowed(6,7,false,false,false,true));
static_assert(!NativeClassLoadAllowed(6,7,false,true,false,true));
static_assert(!NativeClassLoadAllowed(6,7,true,false,false,true));
static_assert(!NativeClassLoadAllowed(6,7,false,false,true,true));
static_assert(!NativeClassLoadAllowed(7,8,false,false,false,true));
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
