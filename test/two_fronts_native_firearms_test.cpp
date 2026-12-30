#include "two_fronts/native_firearms.hpp"
#include <cassert>
using namespace devilution::two_fronts;
constexpr EquipItem Pistol{EquipKind::Pistol}, Sniper{EquipKind::Sniper}, Gatling{EquipKind::Gatling};
constexpr EquipItem GoldPistol{EquipKind::Pistol,EquipRarity::Godlike}, GoldSniper{EquipKind::Sniper,EquipRarity::Godlike};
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
static_assert(FirearmIntent(EquipKind::Pistol,EquipKind::Pistol,true,true,false).leftFire);
static_assert(!FirearmIntent(EquipKind::Pistol,EquipKind::Pistol,true,true,false).rightFire);
static_assert(FirearmIntent(EquipKind::Pistol,EquipKind::Pistol,true,false,true).rightFire);
static_assert(FirearmIntent(EquipKind::Sniper,EquipKind::Sniper,true,true,false).rightFire);
static_assert(!FirearmIntent(EquipKind::Gatling,EquipKind::Gatling,true,false,true).leftSpin);
static_assert(FirearmIntent(EquipKind::Gatling,EquipKind::Gatling,true,false,true).rightSpin);
static_assert(FirearmIntent(EquipKind::Gatling,EquipKind::Gatling,true,false,true).rightFire);
static_assert(!FirearmIntent(EquipKind::Gatling,EquipKind::Gatling,true,false,true).leftFire);
static_assert(FirearmIntent(EquipKind::Pistol,EquipKind::Gatling,true,false,true).rightFire);
static_assert(!FirearmIntent(EquipKind::Pistol,EquipKind::Gatling,false,true,true).rightFire);
static_assert(FirearmSecondary(EquipKind::Sniper,EquipKind::Empty));
static_assert(FirearmSecondary(EquipKind::Sniper,EquipKind::Sniper));
static_assert(!FirearmSecondary(EquipKind::Pistol,EquipKind::NativeShield));
static_assert(!HelysAllowsSniperZoom(GoldPistol,GoldSniper));
constexpr auto LeftOnly = FirearmIntent(EquipKind::Gatling,EquipKind::Gatling,true,true,false,{true,false});
constexpr auto RightOnly = FirearmIntent(EquipKind::Gatling,EquipKind::Gatling,true,true,false,{false,true});
constexpr auto Both = FirearmIntent(EquipKind::Gatling,EquipKind::Gatling,true,true,true,{true,true});
constexpr auto MotorsOnly = FirearmIntent(EquipKind::Gatling,EquipKind::Gatling,true,false,false,{true,true});
static_assert(LeftOnly.leftFire && !LeftOnly.rightFire);
static_assert(!RightOnly.leftFire && RightOnly.rightFire);
static_assert(Both.leftFire && Both.rightFire);
static_assert(MotorsOnly.leftSpin && MotorsOnly.rightSpin && !MotorsOnly.leftFire && !MotorsOnly.rightFire);
static_assert(!FirearmIntent(EquipKind::Gatling,EquipKind::Gatling,false,true,true,{true,true}).leftSpin);
static_assert(FirearmIntent(EquipKind::Empty,EquipKind::Gatling,true,false,true).rightFire);
static_assert(FirearmIntent(EquipKind::Pistol,EquipKind::Gatling,true,true,false,{false,true}).rightFire);
constexpr auto ColdCommon=FirearmIntent(EquipKind::Gatling,EquipKind::Gatling,true,false,false,{},true);
static_assert(ColdCommon.leftFire && ColdCommon.rightFire && ColdCommon.leftSpin && ColdCommon.rightSpin);
constexpr auto WarmCommon=FirearmIntent(EquipKind::Gatling,EquipKind::Gatling,true,false,false,{false,true},true);
static_assert(!WarmCommon.leftFire && WarmCommon.rightFire && !WarmCommon.leftSpin);
constexpr auto LeftLT=FirearmIntent(EquipKind::Gatling,EquipKind::Pistol,true,false,false,{},false,true);
static_assert(LeftLT.leftFire && LeftLT.leftSpin && !LeftLT.rightFire);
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
