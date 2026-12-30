#pragma once

#include <cstdint>
#include <string_view>

namespace devilution::two_fronts {

// Design staging: no native item IDs, drop roll, or combat hooks are assigned here.
enum class HorizonVariant : uint8_t { Ordinary, Guardian, Event };
enum class HorizonVisualState : uint8_t { Standby, Block };

inline constexpr std::string_view HorizonBaseName = "Horizon";
inline constexpr std::string_view HorizonInventoryArt = "two_fronts/event_horizon/inventory.clx";
inline constexpr std::string_view HorizonFieldArt = "two_fronts/event_horizon/field.clx";
inline constexpr std::string_view HorizonDirectionalArt = "two_fronts/event_horizon/field_directions.clx";
inline constexpr std::string_view HorizonRgbaFieldArt = "two_fronts/event_horizon/field.png";
inline constexpr std::string_view HorizonPalette = "two_fronts/event_horizon/palette.rgb";

struct HorizonUniqueProfile {
    std::string_view name;
    int armorPercent, flatArmor, blockBonusPercent, allAttributes, allResistPercent, flatAbsorption;
    int energyConversionPercent;
    bool indestructible, fastestHitRecovery, fastestBlock, omnidirectionalBlock, absoluteBlock;
};

constexpr HorizonUniqueProfile HorizonProfile(HorizonVariant variant)
{
    switch (variant) {
    case HorizonVariant::Guardian:
        return { "Helys Guardian Horizon", 100, 30, 25, 100, 50, 30, 25, true, true, true, true, false };
    case HorizonVariant::Event:
        return { "Helys Event Horizon", 500, 200, 100, 100, 100, 200, 100, true, true, true, true, true };
    default:
        return { HorizonBaseName, 0, 0, 0, 0, 0, 0, 0, false, false, false, false, false };
    }
}

// One asset identity regardless of tier, affix, rarity or camera. Rendering
// selects the field frame from the authoritative native block animation.
constexpr unsigned HorizonFieldFrame(HorizonVisualState state)
{
    return state == HorizonVisualState::Block ? 1U : 0U;
}

// Eight native directions, with standby/block stored consecutively.
constexpr unsigned HorizonDirectionalFrame(HorizonVisualState state, unsigned direction)
{
    return (direction % 8U) * 2U + HorizonFieldFrame(state);
}

// Offsets are measured from the actual actor sprite's feet in native screen
// pixels. A compact shield follows the forearm, while expanded field protects
// the whole body. The shield is on the character's left in the normal slot.
struct HorizonActorPlacement {
    int x, y;
    bool behind;
};

constexpr HorizonActorPlacement HorizonActorAnchor(HorizonVisualState state, unsigned direction, bool oppositeHand = false)
{
    direction %= 8;
    if (state == HorizonVisualState::Block) {
        constexpr int ForwardX[8] = { 0, -6, -9, -6, 0, 6, 9, 6 };
        constexpr int ForwardY[8] = { 2, 1, 0, -2, -3, -2, 0, 1 };
        return { ForwardX[direction], ForwardY[direction], direction >= 3 && direction <= 5 };
    }
    const unsigned side = oppositeHand ? (direction + 4) % 8 : direction;
    constexpr int ArmX[8] = { 18, 14, 0, -14, -18, -14, 0, 14 };
    constexpr int ArmY[8] = { -23, -20, -18, -20, -23, -26, -28, -26 };
    return { ArmX[side], ArmY[side], side >= 5 };
}

// Pure conversion arithmetic only. Caller must supply actual eligible blocked
// damage once per accepted hit, all quantities in the same fixed-point units.
// This function does not decide eligibility, damage ordering or hit acceptance.
constexpr int HorizonManaCredit(HorizonVariant variant, int blockedDamage, int missingMana)
{
    if (blockedDamage <= 0 || missingMana <= 0)
        return 0;
    const auto credit = static_cast<int64_t>(blockedDamage) * HorizonProfile(variant).energyConversionPercent / 100;
    return credit < missingMana ? static_cast<int>(credit) : missingMana;
}

} // namespace devilution::two_fronts
