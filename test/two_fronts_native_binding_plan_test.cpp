#include "two_fronts/native_binding_plan.hpp"
#include <cassert>
using namespace devilution::two_fronts;
int main()
{
    static_assert(MarineStarterBindings[0].mapping==20003);
    static_assert(MarineStarterBindings[1].mapping==2);
    static_assert(MarineStarterBindings[2].mapping==20024);
    static_assert(MarineStarterBindings[2].slot==StarterSlot::BottleSlot);
    static_assert(MarineStarterBindingsPresent([](int mapping){return mapping==2||mapping==20003||mapping==20024;}));
    static_assert(!MarineStarterBindingsPresent([](int mapping){return mapping!=20024;}));
    static_assert(MarineBaseStarterBindingsPresent([](int mapping){return mapping==2||mapping==20003;}));
    static_assert(!MarineBaseStarterBindingsPresent([](int mapping){return mapping==2;}));
    static_assert(!MarineBaseStarterBindingsPresent([](int mapping){return mapping==20003;}));
    static_assert(IsFirearmMapping(20000) && IsFirearmMapping(20014) && !IsFirearmMapping(20015));
    static_assert(FirearmArtIndex(229)==0 && FirearmArtIndex(243)==14 && FirearmArtIndex(244)==-1);
    static_assert(NativeCapacityValid(6,168,90));
    static_assert(NativeCapacityValid(6,168,110));
    static_assert(!NativeCapacityValid(7,168,90));
    static_assert(!NativeCapacityValid(6,169,90));
    static_assert(!NativeCapacityValid(6,168,129));
    for(int id=20000;id<20024;++id) {
        assert(ItemFamily(id)!=NativeFamily::Invalid);
        assert(PlannedItemIndex(id,168)==168+id-20000);
        assert(PlannedItemIndex(id,169)==-1);
    }
    assert(ItemFamily(19999)==NativeFamily::Invalid&&ItemFamily(20024)==NativeFamily::Invalid);
    for(int id=21000;id<21042;++id) {
        assert(UniqueFamily(id)!=NativeFamily::Invalid);
        assert(PlannedUniqueIndex(id,90)==90+id-21000);
        assert(PlannedUniqueIndex(id,110)==110+id-21000);
    }
    assert(PlannedUniqueIndex(21042,90)==-1);
    assert(PlannedUniqueIndex(21000,129)==-1);
    static_assert(PlannedUniqueIndex(21041,110)==151);
}
