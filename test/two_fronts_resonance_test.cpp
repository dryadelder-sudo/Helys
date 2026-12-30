#include "two_fronts/resonance.hpp"
#include "two_fronts/defense.hpp"
#include <cassert>
using namespace devilution::two_fronts;
int main() {
    static_assert(ResonanceFactor(0)==100 && ResonanceFactor(1)==150 && ResonanceFactor(2)==200 && ResonanceFactor(3)==200);
    static_assert(ResonanceCredit(1000,5,0)==50 && ResonanceCredit(1000,5,1)==75 && ResonanceCredit(1000,5,2)==100);
    static_assert(ResonanceCredit(1000,80,2)==1000);
    static_assert(ResonanceCredit(INT64_MAX,100,2)==INT64_MAX);
    static_assert(ResonanceScale(-20,2)==-40 && ResonanceChance(15,1)==2250);
    static_assert(ResonanceCooldown(70,2)==95);
    static_assert(DamageAfterAegis(1000,DefenseKind::Guardian,0)==700);
    static_assert(DamageAfterAegis(1000,DefenseKind::Guardian,2)==400);
    static_assert(AdaptiveAfterHit(195,DefenseKind::Ion,2)==200);
    static_assert(PassiveReduction(DefenseKind::Absolute,2)==90);
    static_assert(PassiveIgnoreChance(DefenseKind::Absolute,2)==5000);
    static_assert(DamageAfterAegis(1000,DefenseKind::Absolute,2)==100);
    static_assert(GodlikePhysicalFloor(1,1000,true,false)==20);
    static_assert(GodlikePhysicalFloor(1,1000,true,true)==0);
    assert(DefenseStats(DefenseKind::Eternal).cooldownMs==30000);
    DefenseState eternal;
    assert(eternal.Emergency(DefenseKind::Eternal,2,0,1000)==1000);
    assert(eternal.Emergency(DefenseKind::Eternal,2,0,1000)==0);
    eternal.Tick(30000);
    assert(eternal.Emergency(DefenseKind::Eternal,2,0,1000)==1000);
    DefenseState state;
    state.Bind(21037,123);
    for(int i=0;i<30;++i) state.Hit(DefenseKind::Ion,0);
    assert(state.adaptive==100);
    assert(state.Emergency(DefenseKind::Ion,0,64,1000)==0);
    assert(state.Emergency(DefenseKind::Ion,0,0,1000)==500 && state.cooldownMs==60000);
    state.Bind(21038,456);
    assert(state.adaptive==0 && state.cooldownMs==60000);
    assert(state.Emergency(DefenseKind::Gravity,2,0,1000)==0);
    state.Tick(59999);
    assert(state.cooldownMs==1);
    state.Tick(1);
    assert(state.Emergency(DefenseKind::Gravity,2,0,1000)==1000);
    static_assert(ReflectedHealthLoss(1000,-100,DefenseKind::Guardian,0)==500);
    static_assert(ReflectedHealthLoss(1000,1000,DefenseKind::Absolute,2)==0);
    static_assert(ReflectedHealthLoss(INT64_MAX,0,DefenseKind::Absolute,2)==INT64_MAX);
}
