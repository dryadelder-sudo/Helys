// Original HELYS serialized mappings, recovered from 0.9.20 native_items.hpp.
// Pure plan only. No native item registration until load/save/combat gates pass.
#pragma once
#include <array>
#include <cstddef>
#include "two_fronts/sono_laser.hpp"
#include "two_fronts/helys_unique.hpp"
#include <cstdint>
namespace devilution::two_fronts {
enum class NativeFamily : uint8_t { Firearm, Horizon, Resonance, Defense, Invalid };
inline constexpr int MarineNativeClassId=6;
inline constexpr int NativeBaselineItemCount=168;
inline constexpr int NativeBaselineDiabloUniques=90;
inline constexpr int NativeBaselineHellfireUniques=110;
inline constexpr int OriginalItemMappingBase=20000;
inline constexpr int OriginalUniqueMappingBase=21000;
inline constexpr int OriginalHelysItems=24;
inline constexpr int OriginalHelysUniques=42;
// Independent stable mapping after the 24 recovered original base mappings.
inline constexpr int InfiniteBottleMapping=OriginalItemMappingBase+OriginalHelysItems;
inline constexpr int NativeBucklerMapping=2; // IDI_WARRSHLD, native table
inline constexpr int MarinePistolMapping=OriginalItemMappingBase+static_cast<int>(MarineStartingInventory[0]);
enum class StarterSlot : uint8_t { MainHand, OffHand, BottleSlot };
struct StarterBinding { StarterSlot slot; int mapping; };
inline constexpr std::array<StarterBinding,3> MarineStarterBindings {{
    {StarterSlot::MainHand, MarinePistolMapping},
    {StarterSlot::OffHand, NativeBucklerMapping},
    {StarterSlot::BottleSlot, InfiniteBottleMapping},
}};
static_assert(MarinePistolMapping==20003 && InfiniteBottleMapping==20024);
static_assert(MarineStartingInventory[1]==StarterItem::WarriorBuckler);
// The bottle is a new non-firearm item shared by all characters; it is not
// part of the original 24-item catalog or the firearm enum/index space.
template<class Lookup>
constexpr bool MarineStarterBindingsPresent(Lookup lookup)
{
    for(const auto &item:MarineStarterBindings)
        if(!lookup(item.mapping)) return false;
    return true;
}
template<class Lookup>
constexpr bool MarineBaseStarterBindingsPresent(Lookup lookup)
{
    return lookup(MarinePistolMapping) && lookup(NativeBucklerMapping);
}
constexpr bool IsFirearmMapping(int mapping)
{
    return mapping >= OriginalItemMappingBase && mapping < OriginalItemMappingBase + static_cast<int>(WeaponCount);
}
constexpr bool IsHelysPackedMapping(int mapping)
{
    return mapping >= OriginalItemMappingBase && mapping <= InfiniteBottleMapping;
}
inline constexpr int FirearmCursorBase = 229;
constexpr int FirearmArtIndex(int cursor)
{
    return cursor >= FirearmCursorBase && cursor < FirearmCursorBase + static_cast<int>(WeaponCount) ? cursor - FirearmCursorBase : -1;
}
constexpr NativeFamily ItemFamily(int mapping)
{
    if(mapping>=20000&&mapping<20015)return NativeFamily::Firearm;
    if(mapping>=20015&&mapping<20018)return NativeFamily::Horizon;
    if(mapping==20018)return NativeFamily::Resonance;
    if(mapping>=20019&&mapping<20024)return NativeFamily::Defense;
    return NativeFamily::Invalid;
}
constexpr NativeFamily UniqueFamily(int mapping)
{
    if(mapping>=21000&&mapping<21030)return NativeFamily::Firearm;
    if(mapping>=21030&&mapping<21036)return NativeFamily::Horizon;
    if(mapping==21036)return NativeFamily::Resonance;
    if(mapping>=21037&&mapping<21042)return NativeFamily::Defense;
    return NativeFamily::Invalid;
}
// Shared seed-driven selection for all original Helys base items.
constexpr int SelectNativeUniqueMapping(int mapping, UniqueSeries series)
{
    if (series == UniqueSeries::None) return -1;
    switch (ItemFamily(mapping)) {
    case NativeFamily::Firearm: return HelysUniqueMapping(static_cast<StarterItem>(mapping-OriginalItemMappingBase),series);
    case NativeFamily::Horizon: return 21030 + mapping - 20015 + (series == UniqueSeries::Standard ? 3 : 0);
    case NativeFamily::Resonance: return series == UniqueSeries::Standard ? 21036 : -1;
    case NativeFamily::Defense: return series == (mapping == 20021 || mapping == 20023 ? UniqueSeries::SuperRare : UniqueSeries::Standard) ? 21037 + mapping - 20019 : -1;
    default: return -1;
    }
}
// Index is derived from the verified native table length, never persisted
// across table versions. High stable mapping IDs are the save identity.
constexpr int PlannedItemIndex(int mapping,int nativeItemCount)
{
    return nativeItemCount==NativeBaselineItemCount&&ItemFamily(mapping)!=NativeFamily::Invalid
        ? nativeItemCount+mapping-OriginalItemMappingBase:-1;
}
constexpr int PlannedUniqueIndex(int mapping,int nativeUniqueCount)
{
    return (nativeUniqueCount==NativeBaselineDiabloUniques||nativeUniqueCount==NativeBaselineHellfireUniques)
        &&UniqueFamily(mapping)!=NativeFamily::Invalid
        ? nativeUniqueCount+mapping-OriginalUniqueMappingBase:-1;
}
constexpr bool NativeCapacityValid(int classCount,int baseItems,int nativeUniques)
{
    return classCount==MarineNativeClassId && baseItems==NativeBaselineItemCount
        &&(nativeUniques==NativeBaselineDiabloUniques||nativeUniques==NativeBaselineHellfireUniques)
        && nativeUniques<=128 && nativeUniques+OriginalHelysUniques<=255
        && OriginalItemMappingBase+OriginalHelysItems-1<32767;
}
} // namespace devilution::two_fronts
