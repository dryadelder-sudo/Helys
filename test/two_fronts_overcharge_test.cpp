#include "two_fronts/overcharge.hpp"
#include "two_fronts/sono_laser.hpp"
#include <cassert>
using namespace devilution::two_fronts::overcharge;
int main()
{
    static_assert(FreeAttackCost(MeleeBase,10)==0);
    static_assert(FreeAttackCost(MeleeBase,11)==16);
    static_assert(FreeAttackCost(BowBase,50)==20*ManaUnit);
    static_assert(ManaAttackCost(2*ManaUnit,10)==2*ManaUnit);
    static_assert(ManaAttackCost(2*ManaUnit,11)==157); // ceil(128*1.225)
    static_assert(ManaAttackCost(10*ManaUnit,50)==100*ManaUnit);
    static_assert(Damage(1000,25)==2500);
    static_assert(Damage(INT64_MAX,50)==INT64_MAX);
    static_assert(DecodeMissileStep(EncodeMissileStep(37))==37);
    static_assert(DecodeMissileStep(0)==10);
    static_assert(DecodeMissileStep(WideMissileLegacyTag)==10);
    static_assert(IsWideMissileTag(WideMissileLegacyTag));
    static_assert(IsWideMissileTag(EncodeMissileStep(50)));
    static_assert(!IsWideMissileTag(0));
    static_assert(DecodeMissileStep(MissileSaveTag | 255)==10);
    static_assert(Clamp(9)==10 && Clamp(51)==50);
    static_assert(FreeAttackCost(MeleeBase,50)==10*ManaUnit);
    static_assert(ManaAttackCost(2*ManaUnit,50)==20*ManaUnit);
    static_assert(ManaAttackCost(ManaUnit,50)==10*ManaUnit);
    static_assert(ManaAttackCost(10*ManaUnit,50)==100*ManaUnit);
    for (int step=10; step<=50; ++step) {
        assert(Damage(1000, step)==step*100);
        assert(ManaAttackCost(64, step) >= 64);
        assert(FreeAttackCost(64,step)==16*(step-10));
    }
    Stat mana=640, base=600;
    assert(Pay(mana,base,157,false) && mana==483 && base==443);
    assert(!Pay(mana,base,484,false) && mana==483 && base==443);
    assert(!Pay(mana,base,1,true));
    assert(Pay(mana,base,0,true) && mana==483);
    using devilution::two_fronts::FirearmClock;
    using devilution::two_fronts::StarterItem;
    FirearmClock gun;
    const auto cost=ManaAttackCost(2*ManaUnit,50);
    Stat gunMana=cost-1;
    unsigned shots=0;
    const auto emit=[&](const auto &) { ++shots; return true; };
    const auto rejected=[](const auto &) { return false; };
    assert(!gun.Tick(0,false,true,StarterItem::Pistol,1,true,gunMana,emit,0,false,80,0,cost));
    assert(gunMana==cost-1 && shots==0);
    gunMana=2*cost;
    assert(!gun.Tick(0,false,true,StarterItem::Pistol,1,true,gunMana,rejected,0,false,80,0,cost));
    assert(gunMana==2*cost && shots==0);
    assert(gun.Tick(0,false,true,StarterItem::Pistol,1,true,gunMana,emit,0,false,80,0,cost));
    assert(gunMana==cost && shots==1);
    assert(!gun.Tick(499,false,true,StarterItem::Pistol,1,true,gunMana,emit,0,false,80,0,cost));
    assert(gun.Tick(1,false,true,StarterItem::Pistol,1,true,gunMana,emit,0,false,80,0,cost));
    assert(gunMana==0 && shots==2);
}
