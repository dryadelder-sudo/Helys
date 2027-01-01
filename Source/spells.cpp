/**
 * @file spells.cpp
 *
 * Implementation of functionality for casting player spells.
 */
#include "spells.h"

#include "control/control.hpp"
#include "cursor.h"
#ifdef _DEBUG
#include "debug.h"
#endif
#include "engine/backbuffer_state.hpp"
#include "engine/point.hpp"
#include "engine/random.hpp"
#include "engine/world_tile.hpp"
#include "game_mode.hpp"
#include "gamemenu.h"
#include "inv.h"
#include "missiles.h"

namespace devilution {

namespace {

/**
 * @brief Gets a value indicating whether the player's current readied spell is a valid spell. Readied spells can be
 * invalidaded in a few scenarios where the spell comes from items, for example (like dropping the only scroll that
 * provided the spell).
 * @param player The player whose readied spell is to be checked.
 * @return 'true' when the readied spell is currently valid, and 'false' otherwise.
 */
bool IsReadiedSpellValid(const Player &player)
{
	switch (player._pRSplType) {
	case SpellType::Skill:
	case SpellType::Spell:
	case SpellType::Invalid:
		return true;

	case SpellType::Charges:
		return (player._pISpells & GetSpellBitmask(player._pRSpell)) != 0;

	case SpellType::Scroll:
		return (player._pScrlSpells & GetSpellBitmask(player._pRSpell)) != 0;

	default:
		return false;
	}
}

/**
 * @brief Clears the current player's readied spell selection.
 * @note Will force a UI redraw in case the values actually change, so that the new spell reflects on the bottom panel.
 * @param player The player whose readied spell is to be cleared.
 */
void ClearReadiedSpell(Player &player)
{
	if (player._pRSpell != SpellID::Invalid) {
		player._pRSpell = SpellID::Invalid;
		RedrawEverything();
	}

	if (player._pRSplType != SpellType::Invalid) {
		player._pRSplType = SpellType::Invalid;
		RedrawEverything();
	}
}

} // namespace

bool IsValidSpell(SpellID spl)
{
	if (spl == SpellID::UltimateSacrifice)
		return HelysRpgMode() && static_cast<size_t>(spl) < SpellsData.size();
	if (!gbIsHellfire && spl > SpellID::LastDiablo)
		return false;
	return spl > SpellID::Null && static_cast<size_t>(spl) < SpellsData.size();
}

bool IsValidSpellFrom(int spellFrom)
{
	if (spellFrom == 0)
		return true;
	if (spellFrom >= INVITEM_INV_FIRST && spellFrom <= INVITEM_INV_LAST)
		return true;
	if (spellFrom >= INVITEM_BELT_FIRST && spellFrom <= INVITEM_BELT_LAST)
		return true;
	return false;
}

bool IsWallSpell(SpellID spl)
{
	return spl == SpellID::FireWall || spl == SpellID::LightningWall;
}

bool TargetsMonster(SpellID id)
{
	return id == SpellID::Fireball
	    || id == SpellID::FireWall
	    || id == SpellID::Inferno
	    || id == SpellID::Lightning
	    || id == SpellID::StoneCurse
	    || id == SpellID::FlameWave;
}

static two_fronts::rpg::Stat GetBaseManaAmount(const Player &player, SpellID sn)
{
	two_fronts::rpg::Stat ma; // mana amount

	// mana adjust
	int adj = 0;

	// spell level
	const int sl = std::max(player.GetSpellLevel(sn) - 1, 0);

	if (sl > 0) {
		adj = sl * GetSpellData(sn).sManaAdj;
	}
	if (sn == SpellID::Firebolt) {
		adj /= 2;
	}
	if (sn == SpellID::Resurrect && sl > 0) {
		adj = sl * (GetSpellData(SpellID::Resurrect).sManaCost / 8);
	}

	if (sn == SpellID::Healing || sn == SpellID::HealOther) {
		ma = (static_cast<int64_t>(GetSpellData(SpellID::Healing).sManaCost) + 2LL * player.getCharacterLevel() - adj);
	} else if (GetSpellData(sn).sManaCost == 255) {
		ma = (player._pMaxManaBase >> 6) - adj;
	} else {
		ma = (GetSpellData(sn).sManaCost - adj);
	}

	const ClassAttributes &classAttributes = GetClassAttributes(player._pClass);
	ma = two_fronts::rpg::Multiply(ma, classAttributes.manaCost);

	if (GetSpellData(sn).sMinMana > ma >> 6) {
		ma = GetSpellData(sn).sMinMana << 6;
	}

	return ma;
}

// Direct damage and sustained damaging spell emitters. Utility, summons
// and random-effect Jester are not amplified or charged extra.
bool IsOverchargeSpell(SpellID sn)
{
    switch (sn) {
    case SpellID::Firebolt:
    case SpellID::Lightning:
    case SpellID::Flash:
    case SpellID::FireWall:
    case SpellID::Fireball:
    case SpellID::Guardian:
    case SpellID::ChainLightning:
    case SpellID::FlameWave:
    case SpellID::Nova:
    case SpellID::Inferno:
    case SpellID::Apocalypse:
    case SpellID::Elemental:
    case SpellID::ChargedBolt:
    case SpellID::HolyBolt:
    case SpellID::BloodStar:
    case SpellID::BoneSpirit:
    case SpellID::LightningWall:
    case SpellID::Immolation:
    case SpellID::RingOfFire:
    case SpellID::RuneOfFire:
    case SpellID::RuneOfLight:
    case SpellID::RuneOfNova:
    case SpellID::RuneOfImmolation:
        return true;
    default:
        return false;
    }
}

two_fronts::rpg::Stat GetSpellActionMana(const Player &player, SpellID sn, SpellType type, int step)
{
    using namespace two_fronts::overcharge;
    const auto appliedStep = IsOverchargeSpell(sn) ? Clamp(step) : MinStep;
    if (type != SpellType::Spell && appliedStep == MinStep) return 0;
    const auto base = GetBaseManaAmount(player, sn);
    if (type == SpellType::Spell) return ManaAttackCost(base, appliedStep);
    // Scroll/staff/skill retain their normal cost; charging is optional mana
    // paid in addition to the item/skill resource.
    return FreeAttackCost(base, appliedStep);
}

two_fronts::rpg::Stat GetManaAmount(const Player &player, SpellID sn)
{
    return GetSpellActionMana(player, sn, SpellType::Spell, player.GetOverchargeStep());
}

void ConsumeSpell(Player &player, SpellID sn)
{
	switch (player.executedSpell.spellType) {
	case SpellType::Skill:
	case SpellType::Invalid:
		break;
	case SpellType::Scroll:
		ConsumeScroll(player);
		break;
	case SpellType::Charges:
		ConsumeStaffCharge(player);
		break;
	case SpellType::Spell:
        break;
    }

	if (sn == SpellID::BloodStar) {
		ApplyPlrDamage(DamageType::Physical, player, 5);
	}
	if (sn == SpellID::BoneSpirit) {
		ApplyPlrDamage(DamageType::Physical, player, 6);
	}
}

void EnsureValidReadiedSpell(Player &player)
{
	if (!IsReadiedSpellValid(player)) {
		ClearReadiedSpell(player);
	}
}

namespace {
two_fronts::rpg::SacrificeResult GetUltimateSacrificeTrade(const Player &player)
{
    using namespace two_fronts::rpg;
    const Stat space = player.HasInfiniteBottle() ? MaxStat - Positive(player.infiniteBottleEnergy) : 0;
    return UltimateSacrifice(player._pHitPoints, player._pMaxHP, player._pMana, player._pMaxMana, space);
}

bool CanUltimateSacrifice(const Player &player, SpellType type)
{
    return HelysRpgMode() && type == SpellType::Skill
        && (player._pAblSpells & GetSpellBitmask(SpellID::UltimateSacrifice)) != 0
        && !player.hasNoLife() && HasNoneOf(player._pIFlags, ItemSpecialEffect::NoMana)
        && GetUltimateSacrificeTrade(player).hpCost != 0;
}
}

SpellCheckResult CheckSpell(const Player &player, SpellID sn, SpellType st, bool manaonly)
{
    if (sn == SpellID::UltimateSacrifice && !CanUltimateSacrifice(player, st))
        return SpellCheckResult::Fail_Busy;
#ifdef _DEBUG
	if (DebugGodMode)
		return SpellCheckResult::Success;
#endif

	if (!manaonly && pcurs != CURSOR_HAND) {
		return SpellCheckResult::Fail_Busy;
	}

    if (st == SpellType::Spell && player.GetSpellLevel(sn) <= 0)
        return SpellCheckResult::Fail_Level0;
    const auto price = GetSpellActionMana(player, sn, st, player.GetOverchargeStep());
    if (!player.CanPayOvercharge(price) || (st == SpellType::Spell && HasAnyOf(player._pIFlags, ItemSpecialEffect::NoMana)))
        return SpellCheckResult::Fail_NoMana;

	return SpellCheckResult::Success;
}

void CastSpell(Player &player, SpellID spl, WorldTilePosition src, WorldTilePosition dst, int spllvl)
{
    const auto type = player.executedSpell.spellType;
    if (spl == SpellID::UltimateSacrifice) {
        if (!CanUltimateSacrifice(player, type)) return;
        using namespace two_fronts::rpg;
        const auto trade = GetUltimateSacrificeTrade(player);
        if (trade.hpCost == 0) return;
        if (trade.bottleGain != 0 && !player.DepositInfiniteBottle(trade.bottleGain)) return;
        SetPlayerHitPoints(player, player._pHitPoints - trade.hpCost);
        player._pMana = std::min(player._pMaxMana, SignedAdd(player._pMana, trade.manaGain));
        player._pManaBase = SignedAdd(player._pMana, SignedSub(player._pMaxManaBase, player._pMaxMana));
        if (&player == MyPlayer) RedrawComponent(PanelDrawComponent::Mana);
        return;
    }
    const int step = IsOverchargeSpell(spl) ? player.spellOverchargeStep : two_fronts::overcharge::MinStep;
    const auto cost = GetSpellActionMana(player, spl, type, step);
    if (type == SpellType::Scroll && !CanUseScroll(player, spl)) return;
    if (type == SpellType::Charges && !CanUseStaff(player, spl)) return;
    bool charged = false;
#ifdef _DEBUG
    if (!DebugGodMode)
#endif
    {
        if (type == SpellType::Spell && HasAnyOf(player._pIFlags, ItemSpecialEffect::NoMana)) return;
        if (!player.PayOvercharge(cost)) return;
        charged = cost != 0;
    }
    Direction dir = IsWallSpell(spl) ? player.tempDirection : player._pdir;

    // Snapshot once. Successful parts of a multi-missile cast cannot receive
    // paid amplification without consumption if another part fizzles.
    bool emitted = false;
    const HelysMissileOverchargeScope chargeScope(player.getId(), step);
    const SpellData &spellData = GetSpellData(spl);
    for (size_t i = 0; i < sizeof(spellData.sMissiles) / sizeof(spellData.sMissiles[0]) && spellData.sMissiles[i] != MissileID::Null; i++) {
        emitted |= AddMissile(src, dst, dir, spellData.sMissiles[i], TARGET_MONSTERS, player, 0, spllvl) != nullptr;
    }
    if (spl == SpellID::ChargedBolt) {
        for (int i = (spllvl / 2) + 3; i > 0; i--)
            emitted |= AddMissile(src, dst, dir, MissileID::ChargedBolt, TARGET_MONSTERS, player, 0, spllvl) != nullptr;
    }
    if (emitted) {
        ConsumeSpell(player, spl);
    } else if (charged) {
        player._pMana = two_fronts::rpg::SignedAdd(player._pMana, cost);
        player._pManaBase = two_fronts::rpg::SignedAdd(player._pManaBase, cost);
        if (&player == MyPlayer) RedrawComponent(PanelDrawComponent::Mana);
    }
}

void SpawnResurrectBeam(Player &caster, Player &target)
{
	AddMissile(
	    target.position.tile,
	    target.position.tile,
	    Direction::South,
	    MissileID::ResurrectBeam,
	    TARGET_MONSTERS,
	    caster.getId(),
	    0,
	    0);
}

void ApplyResurrect(Player &target)
{
	if (&target == MyPlayer) {
		MyPlayerIsDead = false;
		gamemenu_off();
		RedrawComponent(PanelDrawComponent::Health);
		RedrawComponent(PanelDrawComponent::Mana);
	}

	ClrPlrPath(target);
	target.destAction = ACTION_NONE;
	target._pInvincible = false;
	SyncInitPlrPos(target);

	two_fronts::rpg::Stat hp = 10 << 6;
	if (target._pMaxHPBase < (10 << 6)) {
		hp = target._pMaxHPBase;
	}
	SetPlayerHitPoints(target, hp);

	target._pHPBase = two_fronts::rpg::SignedAdd(target._pHitPoints, two_fronts::rpg::SignedSub(target._pMaxHPBase, target._pMaxHP)); // CODEFIX: does the same stuff as SetPlayerHitPoints above, can be removed
	target._pMana = 0;
	target._pManaBase = two_fronts::rpg::SignedAdd(target._pMana, two_fronts::rpg::SignedSub(target._pMaxManaBase, target._pMaxMana));

	target._pmode = PM_STAND;

	CalcPlrInv(target, true);

	if (target.isOnActiveLevel()) {
		StartStand(target, target._pdir);
	}
}

void DoHealOther(const Player &caster, Player &target)
{
	if (target.hasNoLife()) {
		return;
	}

	int hp = (GenerateRnd(10) + 1) << 6;
	for (unsigned i = 0; i < caster.getCharacterLevel(); i++) {
		hp += (GenerateRnd(4) + 1) << 6;
	}
	for (int i = 0; i < caster.GetSpellLevel(SpellID::HealOther); i++) {
		hp += (GenerateRnd(6) + 1) << 6;
	}
	const ClassAttributes &classAttributes = GetClassAttributes(caster._pClass);
	hp = hp * classAttributes.healOtherRestoreLife >> 6;

	target._pHitPoints = std::min(two_fronts::rpg::SignedAdd(target._pHitPoints, hp), target._pMaxHP);
	target._pHPBase = std::min(two_fronts::rpg::SignedAdd(target._pHPBase, hp), target._pMaxHPBase);

	if (&target == MyPlayer) {
		RedrawComponent(PanelDrawComponent::Health);
	}
}

int GetSpellBookLevel(SpellID s)
{
	if (gbIsSpawn) {
		switch (s) {
		case SpellID::StoneCurse:
		case SpellID::Guardian:
		case SpellID::Golem:
		case SpellID::Elemental:
		case SpellID::BloodStar:
		case SpellID::BoneSpirit:
			return -1;
		default:
			break;
		}
	}

	if (static_cast<uint8_t>(s) >= SpellsData.size()) {
		return -1;
	}

	return GetSpellData(s).sBookLvl;
}

int GetSpellStaffLevel(SpellID s)
{
	if (gbIsSpawn) {
		switch (s) {
		case SpellID::StoneCurse:
		case SpellID::Guardian:
		case SpellID::Golem:
		case SpellID::Apocalypse:
		case SpellID::Elemental:
		case SpellID::BloodStar:
		case SpellID::BoneSpirit:
			return -1;
		default:
			break;
		}
	}

	if (static_cast<uint8_t>(s) >= SpellsData.size()) {
		return -1;
	}

	return GetSpellData(s).sStaffLvl;
}

} // namespace devilution
