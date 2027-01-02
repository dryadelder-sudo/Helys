#include "two_fronts/native_firearms.hpp"
#include <cassert>
using namespace devilution::two_fronts;
constexpr EquipItem Pistol{EquipKind::Pistol}, Sniper{EquipKind::Sniper}, Gatling{EquipKind::Gatling};
constexpr EquipItem GoldPistol{EquipKind::Pistol,EquipRarity::Godlike}, GoldSniper{EquipKind::Sniper,EquipRarity::Godlike};
static_assert(TouchFirearmControls(EquipKind::Gatling,EquipKind::Gatling,true));
static_assert(TouchFirearmControls(EquipKind::Sniper,EquipKind::Sniper,true));
static_assert(TouchFirearmControls(EquipKind::Pistol,EquipKind::Empty,true));
static_assert(!TouchFirearmControls(EquipKind::Pistol,EquipKind::Sniper,false));
static_assert(FirearmFromMapping(20003)==StarterItem::ConventionalPistol);
static_assert(FirearmFromMapping(20024)==StarterItem::WarriorBuckler);
static_assert(NativeFirearmPair(EquipClass::Marine,Pistol,Pistol,49,100,100,100)==PairPolicy::Reject);
static_assert(NativeFirearmPair(EquipClass::Marine,Pistol,Pistol,50,100,100,100)==PairPolicy::HelysOverride);
static_assert(NativeFirearmPair(EquipClass::Marine,Sniper,Sniper,100,99,200,200)==PairPolicy::Reject);
static_assert(NativeFirearmPair(EquipClass::Marine,Sniper,Sniper,100,100,200,200)==PairPolicy::HelysOverride);
static_assert(NativeFirearmPair(EquipClass::Marine,Gatling,Gatling,200,200,199,200)==PairPolicy::Reject);
static_assert(NativeFirearmPair(EquipClass::Marine,Gatling,Gatling,200,200,200,200)==PairPolicy::HelysOverride);
static_assert(NativeFirearmPair(EquipClass::Warrior,GoldPistol,GoldSniper,0,0,0,0)==PairPolicy::HelysOverride);
static_assert(NativeFirearmPair(EquipClass::Warrior,Pistol,Sniper,200,200,200,200)==PairPolicy::Reject);
// Exhaustive logical matrix: all 25 ordered pairs, both trigger states,
// independent motors, and legal/illegal pairing. No opposite-hand firing.
constexpr bool StrictHandMatrix()
{
    constexpr std::array kinds{EquipKind::Empty,EquipKind::NativeShield,EquipKind::Pistol,EquipKind::Sniper,EquipKind::Gatling};
    for (auto left:kinds) for (auto right:kinds)
    for (unsigned legal=0;legal<2;++legal)
    for (unsigned triggers=0;triggers<4;++triggers)
    for (unsigned motors=0;motors<4;++motors) {
        const bool l=triggers&1,r=triggers&2,ml=motors&1,mr=motors&2;
        const auto i=FirearmIntent(left,right,legal,l,r,{ml,mr});
        if(i.leftFire!=(legal && IsFirearm(left) && l) ||
           i.rightFire!=(legal && IsFirearm(right) && r) ||
           i.leftSpin!=(legal && left==EquipKind::Gatling && (l||ml)) ||
           i.rightSpin!=(legal && right==EquipKind::Gatling && (r||mr))) return false;
    }
    return true;
}
static_assert(StrictHandMatrix());
// Native single-action weapon/shield and unarmed cases, including swapped
// orientations. Sword, staff and bow classify as Weapon; shields (including
// Horizon) and unusable occupied slots classify as Blocked.
using S = NativeAttackSlot;
static_assert(NativeAttackHand(S::Weapon,S::Blocked)==0);
static_assert(NativeAttackHand(S::Blocked,S::Weapon)==1);
static_assert(NativeAttackHand(S::Weapon,S::Empty)==0);
static_assert(NativeAttackHand(S::Empty,S::Weapon)==1);
static_assert(NativeAttackHand(S::Empty,S::Blocked)==0);
static_assert(NativeAttackHand(S::Blocked,S::Empty)==1);
static_assert(NativeAttackHand(S::Blocked,S::Blocked)==-1);
static_assert(NativeAttackHand(S::Empty,S::Empty)==1);
static_assert(NativeAttackHand(S::Weapon,S::Weapon)==1); // legacy native dual combat

static_assert(!HelysAllowsSniperZoom(GoldPistol,GoldSniper));
int main()
{
    FirearmInput input;
    assert(input.Set(0,true)); assert(input.Set(1,true));
    input.ConsumePresses();
    assert(input.Set(0,false)); assert(!input.Active(0) && input.Active(1));
    assert(input.Set(1,false)); assert(!input.Any());
    input.Set(0,true); input.Set(0,false); assert(input.Active(0)); input.ConsumePresses(); assert(!input.Any());
    assert(input.ToggleMotor(0) && input.manual[0]);
    input.Set(0,true); input.Set(0,false); input.ConsumePresses();
    assert(input.manual[0]);
    assert(input.SyncEquipment({1,2}) && !input.manual[0]);
    input.ToggleMotor(1); assert(!input.SyncEquipment({1,2}) && input.manual[1]);
    assert(input.SyncEquipment({1,3}) && !input.manual[1]);
    FirearmClock spin;
    int preSpinMana=64*100;
    for (unsigned i=0;i<10;++i) { spin.SpunUp(StarterItem::ConventionalGatling); spin.Advance(50); }
    assert(spin.SpunUp(StarterItem::ConventionalGatling) && preSpinMana == 6400);
    spin.CancelSpin(); assert(spin.SpinMs()==0);
    // Cold automatic trigger and pre-spun manual trigger use the same clock.
    FirearmClock cold, warm;
    int coldMana=100*ManaUnit, warmMana=100*ManaUnit, coldShots=0, warmShots=0;
    for (unsigned i=0;i<10;++i) {
        assert(!(cold.SpunUp(StarterItem::ConventionalGatling) && cold.Tick(0,false,true,StarterItem::ConventionalGatling,0,true,coldMana,[&](auto){++coldShots;return true;})));
        cold.Advance(50);
        warm.SpunUp(StarterItem::ConventionalGatling);
        warm.Advance(50);
    }
    assert(coldMana==100*ManaUnit && coldShots==0 && warmMana==100*ManaUnit);
    assert(cold.SpunUp(StarterItem::ConventionalGatling) && cold.Tick(0,false,true,StarterItem::ConventionalGatling,0,true,coldMana,[&](auto){++coldShots;return true;}));
    assert(warm.SpunUp(StarterItem::ConventionalGatling) && warm.Tick(0,false,true,StarterItem::ConventionalGatling,0,true,warmMana,[&](auto){++warmShots;return true;}));
    assert(coldShots==1 && warmShots==1 && coldMana==99*ManaUnit && warmMana==99*ManaUnit);
    FirearmClock left,right; int mana=100*ManaUnit, l=0,r=0;
    auto shotL=[&](const auto&){++l;return true;};
    auto shotR=[&](const auto&){++r;return true;};
    assert(left.Tick(0,false,true,StarterItem::ConventionalPistol,0,true,mana,shotL));
    assert(right.Tick(0,false,true,StarterItem::ConventionalPistol,0,true,mana,shotR));
    assert(l==1&&r==1&&mana==96*ManaUnit);
    left.Advance(500);right.Advance(500);
    assert(left.Tick(0,false,true,StarterItem::ConventionalPistol,0,true,mana,shotL));
    assert(l==2&&r==1&&mana==94*ManaUnit);
    assert(!left.Tick(0,false,true,StarterItem::ConventionalPistol,0,true,mana,shotL));
    assert(mana==94*ManaUnit);
    input.Set(1,true); input.Clear(); assert(!input.Any());
}
