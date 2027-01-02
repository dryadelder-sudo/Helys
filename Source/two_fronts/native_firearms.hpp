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

// Every fire request is addressed to its physical inventory hand.
// Manual motors only request spin, never a shot or another hand.
constexpr DualTriggerIntent FirearmIntent(EquipKind left, EquipKind right,
    bool legal, bool leftTrigger, bool rightTrigger, std::array<bool,2> manual = {})
{
    if (!legal) return {};
    const bool l = IsFirearm(left) && leftTrigger;
    const bool r = IsFirearm(right) && rightTrigger;
    return {l,r,left==EquipKind::Gatling && (l || manual[0]),
        right==EquipKind::Gatling && (r || manual[1])};
}
// Native melee/bow uses the existing single engine action. Address it by the
// actual equipped weapon slot, not a hard-coded trigger. With two native
// weapons retain legacy right-primary combined combat; unarmed uses a free hand.
enum class NativeAttackSlot { Empty, Weapon, Blocked };
constexpr int NativeAttackHand(NativeAttackSlot left, NativeAttackSlot right)
{
    if (right == NativeAttackSlot::Weapon) return 1;
    if (left == NativeAttackSlot::Weapon) return 0;
    if (right == NativeAttackSlot::Empty) return 1;
    if (left == NativeAttackSlot::Empty) return 0;
    return -1;
}
constexpr bool TouchFirearmControls(EquipKind left, EquipKind right, bool legal)
{
    return legal && (IsFirearm(left) || IsFirearm(right));
}
} // namespace devilution::two_fronts
