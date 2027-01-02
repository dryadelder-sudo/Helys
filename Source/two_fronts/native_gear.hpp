#pragma once
#include "items.h"
#include "tables/itemdat.h"
#include "two_fronts/defense.hpp"
#include "two_fronts/horizon.hpp"
#include "two_fronts/native_binding_plan.hpp"
#include "two_fronts/rpg_rules.hpp"

namespace devilution::two_fronts {
inline int IdentifiedUniqueMapping(const Item &item)
{
    if (item.isEmpty() || item._iMagical != ITEM_QUALITY_UNIQUE || !item._iIdentified ||
        static_cast<size_t>(item._iUid) >= UniqueItems.size()) return -1;
    return UniqueItems[item._iUid].mappingId;
}
inline HorizonVariant EquippedHorizonVariant(const Item &item)
{
    const int id = IdentifiedUniqueMapping(item);
    if (!item._iStatFlag || item._itype != ItemType::Shield) return HorizonVariant::Ordinary;
    if (id >= 21030 && id < 21033) return HorizonVariant::Event;
    if (id >= 21033 && id < 21036) return HorizonVariant::Guardian;
    return HorizonVariant::Ordinary;
}
inline HorizonTint EquippedHorizonTint(const Item &item)
{
    const int mapping=static_cast<size_t>(item.IDidx)<AllItemsList.size()?AllItemsList[item.IDidx].iMappingId:-1;
    const unsigned tier=mapping>=20015&&mapping<20018?unsigned(mapping-20015+1):0;
    return HorizonTierTint(EquippedHorizonVariant(item),tier);
}
inline DefenseKind EquippedDefenseKind(const Item &item)
{
    const int id = IdentifiedUniqueMapping(item);
    return item._iStatFlag && id >= 21037 && id < 21042 ? static_cast<DefenseKind>(id - 21037) : DefenseKind::None;
}
inline rpg::Stat ScaledAffix(rpg::Stat value, unsigned rings)
{
    return rpg::SignedScale(value, ResonanceFactor(rings), 100);
}
}
