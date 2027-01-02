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
    int64_t str, int64_t dex, int64_t mag, int64_t vit)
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
    int overchargeStep=10;
    unsigned rotorMilliradians=0;
    bool elemental=false;
};

struct FirearmInput {
    std::array<bool,4> held {};
    std::array<bool,4> pressed {};
    std::array<bool,2> manual {};
    std::array<bool,2> motorKeyHeld {};
    std::array<uint64_t,2> equipment {};
    bool ToggleMotor(unsigned hand) {
        if (hand >= manual.size()) return false;
        manual[hand] = !manual[hand];
        return true;
    }
    bool SyncEquipment(std::array<uint64_t,2> current) {
        if (equipment == current) return false;
        Clear();
        equipment = current;
        return true;
    }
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
    void Clear() { held = {}; pressed = {}; manual = {}; motorKeyHeld = {}; }
    bool Any() const { return Active(0) || Active(1) || Active(2) || Active(3); }
};

// Primary fires the only gun (regardless of hand). Two pistols/mixed guns
// use separate fire requests; dual snipers share primary fire. Manual motors
// select the common primary trigger, independent secondary remains available.
constexpr DualTriggerIntent FirearmIntent(EquipKind left, EquipKind right,
    bool legal, bool primary, bool secondary, std::array<bool,2> manual = {}, bool common = false, bool gatlingSecondary = false)
{
    if (!legal) return {};
    primary = primary || common;
    if (left == EquipKind::Gatling && right == EquipKind::Gatling) {
        const bool shared = manual[0] || manual[1];
        const bool l = primary && (!shared || manual[0]);
        const bool r = secondary || gatlingSecondary || (primary && ((shared && manual[1]) || (common && !shared)));
        return {l,r,l || manual[0],r || manual[1]};
    }
    if (IsFirearm(left) && IsFirearm(right)) {
        if (left == right) return SameFamilyDualIntent(left,right,true,primary,secondary || (common && left == EquipKind::Pistol),secondary,false);
        const bool leftMotor = left == EquipKind::Gatling && manual[0];
        const bool rightMotor = right == EquipKind::Gatling && manual[1];
        const bool shared = leftMotor || rightMotor;
        const bool l = (primary && (!shared || leftMotor)) || (gatlingSecondary && left == EquipKind::Gatling);
        const bool r = secondary || (primary && rightMotor) || (gatlingSecondary && right == EquipKind::Gatling);
        return {l,r,(l || leftMotor) && left==EquipKind::Gatling,(r || rightMotor) && right==EquipKind::Gatling};
    }
    if (IsFirearm(left)) return {primary || ((secondary || gatlingSecondary) && left==EquipKind::Gatling),false,left==EquipKind::Gatling&&(primary||secondary||gatlingSecondary||manual[0]),false};
    if (IsFirearm(right)) return {false,primary || ((secondary || gatlingSecondary) && right==EquipKind::Gatling),false,right==EquipKind::Gatling&&(primary||secondary||gatlingSecondary||manual[1])};
    return {};
}
// Dedicated interaction when the touch secondary trigger is occupied by a gun.
constexpr bool TouchSecondaryFires(EquipKind left, EquipKind right, bool legal)
{
    return legal && IsFirearm(left) && IsFirearm(right)
        && !(left == EquipKind::Gatling && right == EquipKind::Gatling)
        && !(left == EquipKind::Sniper && right == EquipKind::Sniper);
}
constexpr int TouchPickupSlot(bool secondaryFires, bool leftMotor, bool rightMotor)
{
    if (!secondaryFires || (leftMotor && rightMotor)) return -1;
    return leftMotor ? 1 : 0;
}
constexpr bool FirearmSecondary(EquipKind left, EquipKind right)
{
    if (IsFirearm(left) && IsFirearm(right))
        return true; // secondary: independent fire or sniper zoom
    return (left==EquipKind::Gatling && right==EquipKind::Empty) ||
        (right==EquipKind::Gatling && left==EquipKind::Empty) ||
        (left==EquipKind::Sniper && right==EquipKind::Empty) ||
        (right==EquipKind::Sniper && left==EquipKind::Empty);
}
} // namespace devilution::two_fronts
