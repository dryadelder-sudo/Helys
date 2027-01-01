#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace devilution::two_fronts {

// Native class ID 6; existing class IDs 0–5 stay unchanged. The Marine is
// a single-player class; multiplayer retains the original six classes.
enum class ClassId : uint8_t {
	PsionicMarine = 6,
};

enum class InnateSkill : uint8_t {
	Repair,
	Healing,
	ManaShield,
	Teleport,
	Telekinesis,
	TownPortal,
	TrapDisarm,
	StaffRecharge,
	Identify,
	UltimateSacrifice,
};

struct InnateDefinition {
	InnateSkill skill;
	uint8_t effectiveSpellLevel; // zero denotes a non-leveled utility skill
};

// Utilities shared by every class in the Helys ruleset, including Diablo mode.
inline constexpr std::array<InnateDefinition, 5> SharedHelysInnates { {
	{ InnateSkill::Identify, 0 },
	{ InnateSkill::Teleport, 15 },
	{ InnateSkill::Telekinesis, 15 },
	{ InnateSkill::TownPortal, 15 },
	{ InnateSkill::UltimateSacrifice, 0 },
} };

struct ClassDefinition {
	ClassId id;
	std::string_view name;
	std::array<InnateDefinition, 8> innates;
};

// Automatic base progression avoids overflowing the native packed unspent field.

inline constexpr uint8_t MarineStartAttribute = 30;
inline constexpr uint8_t MarineMaxAttribute = 250;
inline constexpr uint8_t MarineLevel50Attribute = 200;
inline constexpr uint8_t MarineMaxLevel = 50;
inline constexpr uint8_t MarineMaxUnspent = 255;
inline constexpr uint8_t MarineBlockBonus = 30; // native Warrior block bonus
inline constexpr bool MarineInnateFastRecovery = false;

constexpr int MarineLevelAttribute(int level)
{
    return MarineStartAttribute + (MarineLevel50Attribute - MarineStartAttribute)
        * (level <= 1 ? 0 : level >= MarineMaxLevel ? MarineMaxLevel - 1 : level - 1)
        / (MarineMaxLevel - 1);
}

constexpr int MarineAttributeGain(int level, int base)
{
    // Catch up older saves without removing earned stats or elixir bonuses.
    const int delta = MarineLevelAttribute(level) - MarineLevelAttribute(level - 1);
    const int floorGain = MarineLevelAttribute(level) - base;
    return floorGain > delta ? floorGain : delta;
}

// Manual spending preserves the former four-stat progression budget, without
// retroactively granting points for already completed levels.
constexpr int64_t MarineFreeStatGain(uint32_t oldLevel, uint32_t newLevel)
{
    if (newLevel <= oldLevel) return 0;
    const auto oldEarly = oldLevel < MarineMaxLevel ? oldLevel : MarineMaxLevel;
    const auto newEarly = newLevel < MarineMaxLevel ? newLevel : MarineMaxLevel;
    return 4LL * (MarineLevelAttribute(newEarly) - MarineLevelAttribute(oldEarly))
        + 10LL * (int64_t(newLevel - newEarly) - int64_t(oldLevel - oldEarly));
}

constexpr bool MarineHeavyShieldTalent(int64_t dexterity, int64_t vitality)
{
    return dexterity >= 200 && vitality >= 200;
}

inline constexpr std::array<ClassDefinition, 1> Classes { {
	{ ClassId::PsionicMarine, "Psionic Marine", { {
		{ InnateSkill::Repair, 0 },
		{ InnateSkill::ManaShield, 15 },
		{ InnateSkill::Teleport, 15 },
		{ InnateSkill::Telekinesis, 15 },
		{ InnateSkill::TownPortal, 15 },
		{ InnateSkill::StaffRecharge, 0 },
		{ InnateSkill::Identify, 0 },
		{ InnateSkill::UltimateSacrifice, 0 },
	} } },
} };

constexpr const ClassDefinition *FindClass(uint8_t serializedId)
{
	for (const auto &definition : Classes) {
		if (static_cast<uint8_t>(definition.id) == serializedId)
			return &definition;
	}
	return nullptr;
}

constexpr const InnateDefinition *FindInnate(uint8_t serializedId, InnateSkill skill)
{
	const auto *definition = FindClass(serializedId);
	if (definition == nullptr)
		return nullptr;
	for (const auto &innate : definition->innates) {
		if (innate.skill == skill)
			return &innate;
	}
	return nullptr;
}

template <typename SpellId>
constexpr SpellId NativeSpell(InnateSkill skill)
{
	switch (skill) {
	case InnateSkill::Repair:
		return SpellId::ItemRepair;
	case InnateSkill::Healing:
		return SpellId::Healing;
	case InnateSkill::ManaShield:
		return SpellId::ManaShield;
	case InnateSkill::Teleport:
		return SpellId::Teleport;
	case InnateSkill::Telekinesis:
		return SpellId::Telekinesis;
	case InnateSkill::TownPortal:
		return SpellId::TownPortal;
	case InnateSkill::TrapDisarm:
		return SpellId::TrapDisarm;
	case InnateSkill::StaffRecharge:
		return SpellId::StaffRecharge;
	case InnateSkill::Identify:
		return SpellId::Identify;
	case InnateSkill::UltimateSacrifice:
		return SpellId::UltimateSacrifice;
	}
	return SpellId::Null;
}

template <typename SpellId>
constexpr const InnateDefinition *FindSharedHelysInnate(SpellId spell)
{
	for (const auto &innate : SharedHelysInnates)
		if (NativeSpell<SpellId>(innate.skill) == spell)
			return &innate;
	return nullptr;
}

template <typename SpellId>
constexpr int NativeInnateLevel(uint8_t classId, SpellId spell)
{
    const auto *definition = FindClass(classId);
    if (definition != nullptr)
        for (const auto &innate : definition->innates)
            if (NativeSpell<SpellId>(innate.skill) == spell)
                return innate.effectiveSpellLevel;
    return 0;
}

} // namespace devilution::two_fronts
