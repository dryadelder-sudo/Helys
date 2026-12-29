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
static_assert(FirearmIntent(EquipKind::Gatling,EquipKind::Gatling,true,false,true).leftSpin);
static_assert(!FirearmIntent(EquipKind::Gatling,EquipKind::Gatling,true,false,true).leftFire);
static_assert(FirearmIntent(EquipKind::Pistol,EquipKind::Gatling,true,false,true).rightFire);
static_assert(!FirearmIntent(EquipKind::Pistol,EquipKind::Gatling,false,true,true).rightFire);
static_assert(FirearmSecondary(EquipKind::Sniper,EquipKind::Empty));
static_assert(FirearmSecondary(EquipKind::Sniper,EquipKind::Sniper));
static_assert(!FirearmSecondary(EquipKind::Pistol,EquipKind::NativeShield));
static_assert(!HelysAllowsSniperZoom(GoldPistol,GoldSniper));
int main()
{
    FirearmInput input;
    assert(input.Set(0,true)); assert(input.Set(1,true));
    input.ConsumePresses();
    assert(input.Set(0,false)); assert(!input.Active(0) && input.Active(1));
    assert(input.Set(1,false)); assert(!input.Any());
    input.Set(0,true); input.Set(0,false); assert(input.Active(0)); input.ConsumePresses(); assert(!input.Any());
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
