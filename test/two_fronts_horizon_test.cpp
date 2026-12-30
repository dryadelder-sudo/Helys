#include "two_fronts/horizon.hpp"
#include <cassert>
#include <climits>
using namespace devilution::two_fronts;
int main()
{
    constexpr auto ordinary = HorizonProfile(HorizonVariant::Ordinary);
    constexpr auto guardian = HorizonProfile(HorizonVariant::Guardian);
    constexpr auto event = HorizonProfile(HorizonVariant::Event);
    static_assert(ordinary.name == "Horizon" && !ordinary.indestructible && ordinary.energyConversionPercent == 0);
    static_assert(guardian.name == "Helys Guardian Horizon" && guardian.armorPercent == 100 && guardian.flatArmor == 30 && guardian.blockBonusPercent == 25 && guardian.allAttributes == 100 && guardian.allResistPercent == 50 && guardian.flatAbsorption == 30);
    static_assert(guardian.indestructible && guardian.fastestHitRecovery && guardian.fastestBlock && guardian.omnidirectionalBlock && !guardian.absoluteBlock);
    static_assert(event.name == "Helys Event Horizon" && event.armorPercent == 500 && event.flatArmor == 200 && event.blockBonusPercent == 100 && event.allAttributes == 100 && event.allResistPercent == 100 && event.flatAbsorption == 200 && event.absoluteBlock);
    static_assert(HorizonFieldFrame(HorizonVisualState::Standby) == 0 && HorizonFieldFrame(HorizonVisualState::Block) == 1);
    for (unsigned direction = 0; direction < 8; ++direction) {
        assert(HorizonDirectionalFrame(HorizonVisualState::Standby, direction) == direction * 2);
        assert(HorizonDirectionalFrame(HorizonVisualState::Block, direction) == direction * 2 + 1);
    }
    static_assert(HorizonActorAnchor(HorizonVisualState::Standby, 0).x == 18);
    static_assert(HorizonActorAnchor(HorizonVisualState::Standby, 0, true).x == -18);
    static_assert(HorizonActorAnchor(HorizonVisualState::Standby, 6).behind);
    static_assert(!HorizonActorAnchor(HorizonVisualState::Standby, 2).behind);
    static_assert(HorizonActorAnchor(HorizonVisualState::Block, 4).behind);
    static_assert(!HorizonActorAnchor(HorizonVisualState::Block, 0).behind);
    static_assert(HorizonActorAnchor(HorizonVisualState::Block, 0).y > HorizonActorAnchor(HorizonVisualState::Standby, 0).y);
    static_assert(HorizonManaCredit(HorizonVariant::Guardian, 100, 100) == 25);
    static_assert(HorizonManaCredit(HorizonVariant::Event, 100, 100) == 100);
    static_assert(HorizonManaCredit(HorizonVariant::Guardian, INT_MAX, 5) == 5);
    static_assert(HorizonManaCredit(HorizonVariant::Event, INT_MAX, INT_MAX) == INT_MAX);
    static_assert(HorizonManaCredit(HorizonVariant::Ordinary, 100, 100) == 0);
    static_assert(HorizonManaCredit(HorizonVariant::Guardian, 0, 100) == 0);
    static_assert(HorizonManaCredit(HorizonVariant::Guardian, 100, 0) == 0);
    static_assert(HorizonManaCredit(HorizonVariant::Guardian, -1, 100) == 0);
    assert(HorizonInventoryArt == "two_fronts/event_horizon/inventory.clx");
}
