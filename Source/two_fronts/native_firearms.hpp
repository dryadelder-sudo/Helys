#pragma once

#include <array>
#include "two_fronts/dual_input_plan.hpp"
#include "two_fronts/native_binding_plan.hpp"

namespace devilution::two_fronts {
constexpr StarterItem FirearmFromMapping(int mapping)
{
    return ItemFamily(mapping) == NativeFamily::Firearm
        ? static_cast<StarterItem>(mapping - OriginalItemMappingBase) : StarterItem::WarriorBuckler;
}
constexpr EquipKind FirearmKind(StarterItem item)
{
    if (!FindFirearm(item)) return EquipKind::NativeOther;
    return IsGatling(item) ? EquipKind::Gatling : IsSniper(item) ? EquipKind::Sniper : EquipKind::Pistol;
}
constexpr PairPolicy NativeFirearmPair(EquipClass cls, EquipItem left, EquipItem right,
    int str, int dex, int mag, int vit)
{
    if (!HelysClassAllows(cls, left) || !HelysClassAllows(cls, right)) return PairPolicy::Reject;
    if (IsFirearm(left.kind) && IsFirearm(right.kind) &&
        MarineDualTalent(cls,left.kind,right.kind,str,dex,mag))
        return PairPolicy::HelysOverride;
    // Do not turn a mixed melee/firearm loadout into an ambiguous ranged attack.
    if ((IsFirearm(left.kind) && right.kind == EquipKind::NativeOther) ||
        (IsFirearm(right.kind) && left.kind == EquipKind::NativeOther))
        return PairPolicy::Reject;
    return HelysPairPolicy(cls,left,right,dex,vit);
}

// The last emitted ray per hand is renderer-neutral. Only a paid shot
// updates it; future beam drawing must consume this event, never apply damage.
struct FirearmShotTrace {
    int fromX=0,fromY=0,toX=0,toY=0;
    StarterItem item=StarterItem::WarriorBuckler;
    uint64_t serial=0;
};

struct FirearmInput {
    std::array<bool,2> held {};
    std::array<bool,2> pressed {};
    bool Set(unsigned button, bool down)
    {
        if (button >= held.size()) return false;
        const bool consumed = held[button] || pressed[button];
        if (down && !held[button]) pressed[button] = true;
        held[button] = down;
        return down || consumed;
    }
    bool Active(unsigned button) const { return held[button] || pressed[button]; }
    void ConsumePresses() { pressed = {}; }
    void Clear() { held = {}; pressed = {}; }
    bool Any() const { return Active(0) || Active(1); }
};

// Primary fires the only gun (regardless of hand). Two pistols/mixed guns
// use separate fire requests; two snipers or Gatlings share primary fire.
// Secondary independently pre-spins Gatlings when not a mixed pair.
constexpr DualTriggerIntent FirearmIntent(EquipKind left, EquipKind right,
    bool legal, bool primary, bool secondary)
{
    if (!legal) return {};
    if (IsFirearm(left) && IsFirearm(right)) {
        if (left == right) return SameFamilyDualIntent(left,right,true,primary,secondary,secondary,false);
        return {primary,secondary,primary && left==EquipKind::Gatling,secondary && right==EquipKind::Gatling};
    }
    if (IsFirearm(left)) return {primary,false,left==EquipKind::Gatling&&(primary||secondary),false};
    if (IsFirearm(right)) return {false,primary,false,right==EquipKind::Gatling&&(primary||secondary)};
    return {};
}
constexpr bool FirearmSecondary(EquipKind left, EquipKind right)
{
    if (IsFirearm(left) && IsFirearm(right))
        return true; // secondary: independent fire, shared Gatling spin, or sniper zoom
    return (left==EquipKind::Gatling && right==EquipKind::Empty) ||
        (right==EquipKind::Gatling && left==EquipKind::Empty) ||
        (left==EquipKind::Sniper && right==EquipKind::Empty) ||
        (right==EquipKind::Sniper && left==EquipKind::Empty);
}
} // namespace devilution::two_fronts
