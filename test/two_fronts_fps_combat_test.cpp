#include "fp/fp_combat_policy.hpp"
#include "two_fronts/dual_input_plan.hpp"
#include "two_fronts/sono_laser.hpp"

#include <cassert>

using namespace devilution::fp;
using namespace devilution::two_fronts;

int main()
{
	// Exercise all possible gate combinations and exactly one allowed state.
	for (unsigned bits = 0; bits < 512; ++bits) {
		const auto b = [bits](unsigned bit) { return (bits & (1U << bit)) != 0; };
		assert(FpsRangedMovementAllowed(b(0), b(1), b(2), b(3), b(4), b(5), b(6), b(7), b(8)) == (bits == 57));
	}
	using C = EquipClass;
	using K = EquipKind;
	static_assert(!MarineDualTalent(C::Warrior, K::Pistol, K::Pistol, 250, 250, 250));
	static_assert(!MarineDualTalent(C::Marine, K::Pistol, K::Pistol, 49, 250, 250));
	static_assert(MarineDualTalent(C::Marine, K::Pistol, K::Pistol, 50, 0, 0));
	static_assert(!MarineDualTalent(C::Marine, K::Sniper, K::Sniper, 100, 99, 250));
	static_assert(MarineDualTalent(C::Marine, K::Sniper, K::Sniper, 100, 100, 0));
	static_assert(!MarineDualTalent(C::Marine, K::Gatling, K::Gatling, 199, 250, 200));
	static_assert(MarineDualTalent(C::Marine, K::Gatling, K::Gatling, 200, 0, 200));
	static_assert(!MarineDualTalent(C::Marine, K::Pistol, K::Sniper, 250, 250, 250));
	constexpr auto left = SameFamilyDualIntent(K::Pistol, K::Pistol, true, true, false, false, false);
	constexpr auto right = SameFamilyDualIntent(K::Pistol, K::Pistol, true, false, true, false, false);
	static_assert(left.leftFire && !left.rightFire && !right.leftFire && right.rightFire);
	constexpr auto both = SameFamilyDualIntent(K::Sniper, K::Sniper, true, true, false, false, false);
	static_assert(both.leftFire && both.rightFire);
	constexpr auto spin = SameFamilyDualIntent(K::Gatling, K::Gatling, true, false, false, true, false);
	static_assert(spin.leftSpin && spin.rightSpin && !spin.leftFire && !spin.rightFire);
	constexpr auto blocked = SameFamilyDualIntent(K::Gatling, K::Gatling, true, true, true, true, true);
	static_assert(!blocked.leftSpin && !blocked.rightSpin && !blocked.leftFire && !blocked.rightFire);
	constexpr auto illegal = SameFamilyDualIntent(K::Pistol, K::Pistol, false, true, true, true, false);
	static_assert(!illegal.leftFire && !illegal.rightFire);
	FirearmClock l, r;
	int mana = 100 * ManaUnit;
	unsigned shots = 0;
	auto emit = [&](const auto &) { ++shots; return true; };
	assert(l.Tick(0, false, left.leftFire, StarterItem::Pistol, 1, true, mana, emit));
	assert(!r.Tick(0, false, left.rightFire, StarterItem::Pistol, 1, true, mana, emit));
	assert(r.Tick(0, false, right.rightFire, StarterItem::Pistol, 1, true, mana, emit));
	assert(!l.Ready() && !r.Ready() && shots == 2 && mana == 96 * ManaUnit);
}
