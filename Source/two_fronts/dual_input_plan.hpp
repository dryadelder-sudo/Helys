#pragma once

#include "two_fronts/equip_policy.hpp"

namespace devilution::two_fronts {

// Staged talent predicates; native equipment/save activation must explicitly
// call these once its attributes, item identities and pair rules are bound.
constexpr bool MarineDualTalent(EquipClass cls, EquipKind left, EquipKind right,
    int64_t strength, int64_t dexterity, int64_t magic)
{
	if (cls != EquipClass::Marine || left != right)
		return false;
	switch (left) {
	case EquipKind::Pistol: return strength >= 50;
	case EquipKind::Sniper: return strength >= 100 && dexterity >= 100;
	case EquipKind::Gatling: return strength >= 200 && magic >= 200;
	default: return false;
	}
}

// Logical intent only, not a shot. The caller must enforce legal equipped
// hands and advance independent FirearmClocks on the simulation tick.
// Primary follows the left hand for dual pistols, secondary the right.
// Shared sniper/gatling triggers request each hand without alternating.
// Mixed Godlike routing needs native input parity, so is not guessed here.
struct DualTriggerIntent {
	bool leftFire = false;
	bool rightFire = false;
	bool leftSpin = false;
	bool rightSpin = false;
};

constexpr DualTriggerIntent SameFamilyDualIntent(EquipKind left, EquipKind right,
    bool legalPair, bool primaryHeld, bool secondaryHeld, bool spinHeld, bool blocked)
{
	if (!legalPair || blocked || left != right)
		return {};
	switch (left) {
	case EquipKind::Pistol: return { primaryHeld, secondaryHeld, false, false };
	case EquipKind::Sniper: return { primaryHeld, primaryHeld, false, false };
	case EquipKind::Gatling: return { primaryHeld, primaryHeld, spinHeld || primaryHeld, spinHeld || primaryHeld };
	default: return {};
	}
}

} // namespace devilution::two_fronts
