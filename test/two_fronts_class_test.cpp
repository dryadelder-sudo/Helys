#include "two_fronts/class_registry.hpp"
#include "two_fronts/rpg_rules.hpp"

using namespace devilution::two_fronts;

enum class TestSpell {
	Null = 0, Identify = 26, ItemRepair = 27, Healing = 2, ManaShield = 12,
	Teleport = 24, Telekinesis = 34, TownPortal = 7, TrapDisarm = 29, StaffRecharge = 28, UltimateSacrifice = 52,
};

constexpr bool ValidateRegistry()
{
	for (unsigned id = 0; id <= 255; ++id) {
		const auto *definition = FindClass(static_cast<uint8_t>(id));
		if ((definition != nullptr) != (id == 6))
			return false;
	}
	const auto *definition = FindClass(6);
	if (definition->name != "Psionic Marine" || definition->innates.size() != 8)
		return false;
	for (unsigned i = 0; i < definition->innates.size(); ++i) {
		const auto &innate = definition->innates[i];
		if (FindInnate(6, innate.skill) != &innate)
			return false;
		const bool leveled = innate.skill == InnateSkill::ManaShield
		    || innate.skill == InnateSkill::Teleport || innate.skill == InnateSkill::Telekinesis
		    || innate.skill == InnateSkill::TownPortal;
		if (innate.effectiveSpellLevel != (leveled ? 15 : 0))
			return false;
		for (unsigned j = i + 1; j < definition->innates.size(); ++j)
			if (innate.skill == definition->innates[j].skill)
				return false;
	}
	return true;
}

static_assert(ValidateRegistry());
static_assert(MarineStartAttribute == 30 && MarineMaxAttribute == 250);
constexpr bool ValidateProgression()
{
    int base = MarineStartAttribute;
    for (int level = 2; level <= MarineMaxLevel; ++level) {
        const int gain = MarineAttributeGain(level, base);
        if (gain != 3 && gain != 4) return false;
        base += gain;
    }
    return base == 200;
}
static_assert(ValidateProgression());
static_assert(MarineAttributeGain(50, 30) == 170);
static_assert(MarineAttributeGain(50, 230) == 4);
static_assert(!MarineHeavyShieldTalent(199, 200));
static_assert(!MarineHeavyShieldTalent(200, 199));
static_assert(MarineHeavyShieldTalent(200, 200));
static_assert(MarineMaxUnspent == 255);
static_assert(MarineBlockBonus == 30 && !MarineInnateFastRecovery);
static_assert(FindInnate(0, InnateSkill::Repair) == nullptr);
static_assert(FindInnate(6, InnateSkill::Healing) == nullptr);
static_assert(FindInnate(6, InnateSkill::TrapDisarm) == nullptr);
static_assert(FindInnate(6, InnateSkill::Identify)->effectiveSpellLevel == 0);
static_assert(FindInnate(6, static_cast<InnateSkill>(255)) == nullptr);
static_assert(NativeSpell<TestSpell>(InnateSkill::Repair) == TestSpell::ItemRepair);
static_assert(NativeSpell<TestSpell>(InnateSkill::Healing) == TestSpell::Healing);
static_assert(NativeSpell<TestSpell>(InnateSkill::ManaShield) == TestSpell::ManaShield);
static_assert(NativeSpell<TestSpell>(InnateSkill::Teleport) == TestSpell::Teleport);
static_assert(NativeSpell<TestSpell>(InnateSkill::Telekinesis) == TestSpell::Telekinesis);
static_assert(NativeSpell<TestSpell>(InnateSkill::TownPortal) == TestSpell::TownPortal);
static_assert(NativeSpell<TestSpell>(InnateSkill::TrapDisarm) == TestSpell::TrapDisarm);
static_assert(NativeSpell<TestSpell>(InnateSkill::StaffRecharge) == TestSpell::StaffRecharge);
static_assert(NativeSpell<TestSpell>(InnateSkill::Identify) == TestSpell::Identify);
static_assert(NativeSpell<TestSpell>(static_cast<InnateSkill>(255)) == TestSpell::Null);

static_assert(SharedHelysInnates.size() == 5);
static_assert(FindSharedHelysInnate(TestSpell::Identify)->effectiveSpellLevel == 0);
static_assert(FindSharedHelysInnate(TestSpell::UltimateSacrifice)->effectiveSpellLevel == 0);
static_assert(FindInnate(6, InnateSkill::UltimateSacrifice)->effectiveSpellLevel == 0);
static_assert(FindSharedHelysInnate(TestSpell::Teleport)->effectiveSpellLevel == 15);
static_assert(FindSharedHelysInnate(TestSpell::Telekinesis)->effectiveSpellLevel == 15);
static_assert(FindSharedHelysInnate(TestSpell::TownPortal)->effectiveSpellLevel == 15);
static_assert(FindSharedHelysInnate(TestSpell::Healing) == nullptr);
static_assert(FindSharedHelysInnate(TestSpell::TrapDisarm) == nullptr);

static_assert(NativeInnateLevel(6, TestSpell::TownPortal) == 15);
static_assert(NativeInnateLevel(6, TestSpell::ManaShield) == 15);
static_assert(NativeInnateLevel(6, TestSpell::ItemRepair) == 0);
static_assert(NativeInnateLevel(0, TestSpell::TownPortal) == 0);
static_assert(NativeInnateLevel(6, TestSpell::Null) == 0);

int main()
{
	return ValidateRegistry() ? 0 : 1;
}

// Exact Sacrifice yield and overflow, including million-HP characters.
static_assert(rpg::UltimateSacrifice(500000 * 64LL, 1000000 * 64LL, 0, 1000000 * 64LL).manaGain == 999998 * 64LL);
static_assert(rpg::UltimateSacrifice(100 * 64, 100 * 64, 80 * 64, 100 * 64, rpg::MaxStat).manaGain == 20 * 64);
static_assert(rpg::UltimateSacrifice(100 * 64, 100 * 64, 80 * 64, 100 * 64, rpg::MaxStat).bottleGain == 45 * 64);
static_assert(rpg::UltimateSacrifice(100 * 64, 100 * 64, 100 * 64, 100 * 64, rpg::MaxStat).bottleGain == 45 * 64);
static_assert(rpg::UltimateSacrifice(100 * 64, 100 * 64, 100 * 64, 100 * 64).hpCost == 0);
static_assert(rpg::ScaleWideRatio(rpg::MaxStat, rpg::MaxStat - 1, rpg::MaxStat) == rpg::MaxStat - 1);
static_assert(rpg::UltimateSacrifice(100 * 64, 100 * 64, 49 * 64, 100 * 64, rpg::MaxStat).bottleGain == 45 * 64);
static_assert(rpg::UltimateSacrifice(100 * 64, 100 * 64, 50 * 64, 100 * 64, rpg::MaxStat).bottleGain == 45 * 64);
static_assert(rpg::UltimateSacrifice(100 * 64, 100 * 64, 51 * 64, 100 * 64, rpg::MaxStat).bottleGain == 45 * 64);
static_assert(rpg::UltimateSacrifice(100 * 64, 100 * 64, 50 * 64 + 1, 100 * 64, rpg::MaxStat).bottleGain == 45 * 64);
static_assert(rpg::UltimateSacrifice(100 * 64, 100 * 64, 40 * 64, 100 * 64, rpg::MaxStat).bottleGain == 40 * 64);
static_assert(rpg::UltimateSacrifice(100 * 64, 100 * 64, 20 * 64, 20 * 64, rpg::MaxStat).bottleGain == 10 * 64);
static_assert(rpg::UltimateSacrifice(100 * 64, 100 * 64, 200 * 64, 200 * 64, rpg::MaxStat).bottleGain == 45 * 64);
static_assert(rpg::UltimateSacrifice(100 * 64, 100 * 64, 0, 200 * 64, rpg::MaxStat).manaGain == 200 * 64);
static_assert(rpg::UltimateSacrifice(25 * 64, 100 * 64, 200 * 64, 200 * 64, rpg::MaxStat).bottleGain == 1382);
