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
    static_assert(HorizonTierTint(HorizonVariant::Ordinary,1)==HorizonTint::White);
    static_assert(HorizonTierTint(HorizonVariant::Ordinary,2)==HorizonTint::Pink);
    static_assert(HorizonTierTint(HorizonVariant::Ordinary,3)==HorizonTint::Blue);
    static_assert(HorizonTierTint(HorizonVariant::Event,1)==HorizonTint::Green);
    static_assert(HorizonTierTint(HorizonVariant::Event,2)==HorizonTint::Red);
    static_assert(HorizonTierTint(HorizonVariant::Event,3)==HorizonTint::Gold);
    constexpr HorizonRGB alloy{100,110,115}, energy{20,180,200};
    for (unsigned i=0;i<static_cast<unsigned>(HorizonTint::Count);++i)
        assert(HorizonTintEnergy(alloy,static_cast<HorizonTint>(i))==alloy);
    constexpr auto white=HorizonTintEnergy(energy,HorizonTint::White);
    constexpr auto pink=HorizonTintEnergy(energy,HorizonTint::Pink);
    constexpr auto blue=HorizonTintEnergy(energy,HorizonTint::Blue);
    constexpr auto green=HorizonTintEnergy(energy,HorizonTint::Green);
    constexpr auto red=HorizonTintEnergy(energy,HorizonTint::Red);
    constexpr auto gold=HorizonTintEnergy(energy,HorizonTint::Gold);
    static_assert(white[0]==200 && white[1]==200 && white[2]==200);
    static_assert(pink[0]>pink[2] && pink[2]>pink[1]);
    static_assert(blue[2]>blue[1] && blue[1]>blue[0]);
    static_assert(green[1]>green[0] && green[1]>green[2]);
    static_assert(red[0]>red[1] && red[0]>red[2]);
    static_assert(gold[0]>gold[1] && gold[1]>gold[2]);
    static_assert(HorizonFieldColorDistance(pink,{190,72,152})<HorizonFieldColorDistance(pink,{190,72,72}));
    static_assert(HorizonFieldFrame(HorizonVisualState::Standby) == 0 && HorizonFieldFrame(HorizonVisualState::Block) == 1);
    for (unsigned direction = 0; direction < 8; ++direction) {
        assert(HorizonDirectionalFrame(HorizonVisualState::Standby, direction) == direction * 2);
        assert(HorizonDirectionalFrame(HorizonVisualState::Block, direction) == direction * 2 + 1);
    }
    static_assert(HorizonActorAnchor(HorizonVisualState::Standby, 0).x == -13);
    static_assert(HorizonActorAnchor(HorizonVisualState::Standby, 0, true).x == 14);
    static_assert(!HorizonActorAnchor(HorizonVisualState::Standby, 6).behind);
    static_assert(HorizonActorAnchor(HorizonVisualState::Standby, 2).behind);
    static_assert(HorizonActorAnchor(HorizonVisualState::Standby, 0).y == -25);
    static_assert(HorizonActorAnchor(HorizonVisualState::Standby, 2).x == -15);
    static_assert(HorizonActorAnchor(HorizonVisualState::Standby, 6).x == 15);
    constexpr auto empty = HorizonPoseCorrection(10, 10, [](int, int) { return false; });
    constexpr auto first = HorizonPoseCorrection(10, 10, [](int x, int y) { return x == 8 && y == 9; });
    constexpr auto second = HorizonPoseCorrection(10, 10, [](int x, int y) { return x == 11 && y == 12; });
    constexpr auto bounded = HorizonPoseCorrection(10, 10, [](int x, int y) { return x == 17 && y == 3; });
    static_assert(empty.x == 0 && empty.y == 0);
    static_assert(first.x == -2 && first.y == -1 && second.x == 1 && second.y == 2);
    static_assert(bounded.x == 4 && bounded.y == -4);
    static_assert(HorizonActorAnchor(HorizonVisualState::Block, 4).behind);
    static_assert(!HorizonActorAnchor(HorizonVisualState::Block, 0).behind);
    static_assert(HorizonActorAnchor(HorizonVisualState::Block, 0).y > HorizonActorAnchor(HorizonVisualState::Standby, 0).y);
    static_assert(HorizonActorRenderHeight(HorizonVisualState::Standby, 42) == 34);
    static_assert(HorizonActorRenderHeight(HorizonVisualState::Block, 144) == 90);
    constexpr auto fpIdle = HorizonViewAnchor(HorizonVisualState::Standby, 640, 352);
    constexpr auto fpBlock = HorizonViewAnchor(HorizonVisualState::Block, 640, 352);
    constexpr auto fpOther = HorizonViewAnchor(HorizonVisualState::Standby, 640, 352, true);
    static_assert(fpIdle.centerX < 320 && fpOther.centerX > 320 && fpIdle.centerX + fpOther.centerX == 640);
    static_assert(fpBlock.centerX > fpIdle.centerX && fpBlock.centerX < 320);
    static_assert(fpBlock.height > fpIdle.height && fpBlock.bottomY - fpBlock.height < fpIdle.bottomY - fpIdle.height);
    static_assert(HorizonColorDistance(30, 200, 210, 60, 110, 125) < HorizonColorDistance(30, 200, 210, 160, 160, 160));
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
