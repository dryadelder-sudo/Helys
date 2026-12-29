// Original HELYS serialized mappings, recovered from 0.9.20 native_items.hpp.
// Pure plan only. No native item registration until load/save/combat gates pass.
#pragma once
#include <cstddef>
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
