/**
 * @file player.h
 *
 * Interface of player functionality, leveling, actions, creation, loading, etc.
 */
#pragma once
#include "two_fronts/overcharge.hpp"

#include <cstdint>
#include <vector>

#include <algorithm>
#include <array>
#include <string_view>

#include "diablo.h"
#include "engine/actor_position.hpp"
#include "engine/animationinfo.h"
#include "engine/clx_sprite.hpp"
#include "engine/displacement.hpp"
#include "engine/path.h"
#include "engine/point.hpp"
#include "engine/render/scrollrt.h"
#include "game_mode.hpp"
#include "interfac.h"
#include "items.h"
#include "items/validation.h"
#include "levels/dun_tile.hpp"
#include "levels/gendung.h"
#include "multi.h"
#include "tables/playerdat.hpp"
#include "tables/spelldat.h"
#include "two_fronts/class_registry.hpp"
#include "two_fronts/mk1_motion.hpp"
#include "two_fronts/native_firearms.hpp"
#include "two_fronts/rpg_save.hpp"
#include "utils/attributes.h"
#include "utils/enum_traits.h"
#include "utils/is_of.hpp"

namespace devilution {

struct Monster;

constexpr int InventoryGridCells = 40;
constexpr int MaxBeltItems = 8;
constexpr int MaxResistance = 75;
constexpr uint8_t MaxSpellLevel = 15;
constexpr int PlayerNameLength = 32;

constexpr size_t NumHotkeys = 12;

/** Walking directions */
enum {
	// clang-format off
	WALK_NE   =  1,
	WALK_NW   =  2,
	WALK_SE   =  3,
	WALK_SW   =  4,
	WALK_N    =  5,
	WALK_E    =  6,
	WALK_S    =  7,
	WALK_W    =  8,
	WALK_NONE = -1,
	// clang-format on
};

enum class CharacterAttribute : uint8_t {
	Strength,
	Magic,
	Dexterity,
	Vitality,

	FIRST = Strength,
	LAST = Vitality
};

// Logical equipment locations
enum inv_body_loc : uint8_t {
	INVLOC_HEAD,
	INVLOC_RING_LEFT,
	INVLOC_RING_RIGHT,
	INVLOC_AMULET,
	INVLOC_HAND_LEFT,
	INVLOC_HAND_RIGHT,
	INVLOC_CHEST,
	NUM_INVLOC,
};

enum class player_graphic : uint8_t {
	Stand,
	Walk,
	Attack,
	Hit,
	Lightning,
	Fire,
	Magic,
	Death,
	Block,

	LAST = Block
};

enum class PlayerWeaponGraphic : uint8_t {
	Unarmed,
	UnarmedShield,
	Sword,
	SwordShield,
	Bow,
	Axe,
	Mace,
	MaceShield,
	Staff,
};

enum PLR_MODE : uint8_t {
	PM_STAND,
	PM_WALK_NORTHWARDS,
	PM_WALK_SOUTHWARDS,
	PM_WALK_SIDEWAYS,
	PM_ATTACK,
	PM_RATTACK,
	PM_BLOCK,
	PM_GOTHIT,
	PM_DEATH,
	PM_SPELL,
	PM_NEWLVL,
	PM_QUIT,
};

enum action_id : int8_t {
	// clang-format off
	ACTION_WALK        = -2, // Automatic walk when using gamepad
	ACTION_NONE        = -1,
	ACTION_ATTACK      = 9,
	ACTION_RATTACK     = 10,
	ACTION_SPELL       = 12,
	ACTION_OPERATE     = 13,
	ACTION_DISARM      = 14,
	ACTION_PICKUPITEM  = 15, // put item in hand (inventory screen open)
	ACTION_PICKUPAITEM = 16, // put item in inventory
	ACTION_TALK        = 17,
	ACTION_OPERATETK   = 18, // operate via telekinesis
	ACTION_ATTACKMON   = 20,
	ACTION_ATTACKPLR   = 21,
	ACTION_RATTACKMON  = 22,
	ACTION_RATTACKPLR  = 23,
	ACTION_SPELLMON    = 24,
	ACTION_SPELLPLR    = 25,
	ACTION_SPELLWALL   = 26,
	// clang-format on
};

enum class SpellFlag : uint8_t {
	// clang-format off
	None         = 0,
	Etherealize  = 1 << 0,
	RageActive   = 1 << 1,
	RageCooldown = 1 << 2,
	// bits 3-7 are unused
	// clang-format on
};
use_enum_as_flags(SpellFlag);

/* @brief When the player dies, what is the reason/source why? */
enum class DeathReason {
	/* @brief Monster or Trap (dungeon) */
	MonsterOrTrap,
	/* @brief Other player or selfkill (for example firewall) */
	Player,
	/* @brief HP is zero but we don't know when or where this happened */
	Unknown,
};

/** Maps from armor animation to letter used in graphic files. */
constexpr std::array<char, 3> ArmourChar = {
	'l', // light
	'm', // medium
	'h', // heavy
};
/** Maps from weapon animation to letter used in graphic files. */
constexpr std::array<char, 9> WepChar = {
	'n', // unarmed
	'u', // no weapon + shield
	's', // sword + no shield
	'd', // sword + shield
	'b', // bow
	'a', // axe
	'm', // blunt + no shield
	'h', // blunt + shield
	't', // staff
};

/**
 * @brief Contains Data (CelSprites) for a player graphic (player_graphic)
 */
struct PlayerAnimationData {
	/**
	 * @brief Sprite lists for each of the 8 directions.
	 */
	OptionalOwnedClxSpriteSheet sprites;

	[[nodiscard]] ClxSpriteList spritesForDirection(Direction direction) const
	{
		return (*sprites)[static_cast<size_t>(direction)];
	}
};

struct SpellCastInfo {
	SpellID spellId;
	SpellType spellType;
	/* @brief Inventory location for scrolls */
	int8_t spellFrom;
	/* @brief Used for spell level */
	int spellLevel;
};

struct Player {
	Player() = default;
	Player(Player &&) noexcept = default;
	Player &operator=(Player &&) noexcept = default;

	char _pName[PlayerNameLength];
	Item InvBody[NUM_INVLOC];
	Item InvList[InventoryGridCells];
	Item SpdList[MaxBeltItems];
	Item HoldItem;

	int lightId;

	int _pNumInv;
	two_fronts::rpg::Stat _pStrength;
	two_fronts::rpg::Stat _pBaseStr;
	two_fronts::rpg::Stat _pMagic;
	two_fronts::rpg::Stat _pBaseMag;
	two_fronts::rpg::Stat _pDexterity;
	two_fronts::rpg::Stat _pBaseDex;
	two_fronts::rpg::Stat _pVitality;
	two_fronts::rpg::Stat _pBaseVit;
	two_fronts::rpg::Stat _pStatPts;
	two_fronts::rpg::Stat _pDamageMod;
	two_fronts::rpg::Stat _pHPBase;
	two_fronts::rpg::Stat _pMaxHPBase;
	two_fronts::rpg::Stat _pHitPoints;
	two_fronts::rpg::Stat _pMaxHP;
	int _pHPPer;
	two_fronts::rpg::Stat _pManaBase;
	two_fronts::rpg::Stat _pMaxManaBase;
	two_fronts::rpg::Stat _pMana;
	two_fronts::rpg::Stat _pMaxMana;
	int _pManaPer;
    two_fronts::rpg::ResourceValues GetResourceValues() const
    {
        return { _pHPBase, _pMaxHPBase, _pHitPoints, _pMaxHP, _pManaBase, _pMaxManaBase, _pMana, _pMaxMana };
    }
    void SetResourceValues(const two_fronts::rpg::ResourceValues &v)
    {
        _pHPBase = v[0];
        _pMaxHPBase = v[1];
        _pHitPoints = v[2];
        _pMaxHP = v[3];
        _pManaBase = v[4];
        _pMaxManaBase = v[5];
        _pMana = v[6];
        _pMaxMana = v[7];
    }

	two_fronts::rpg::Stat _pIMinDam;
	two_fronts::rpg::Stat _pIMaxDam;
	two_fronts::rpg::Stat _pIAC;
	two_fronts::rpg::Stat _pIBonusDam;
	two_fronts::rpg::Stat _pIBonusToHit;
	two_fronts::rpg::Stat _pIBonusAC;
	two_fronts::rpg::Stat _pIBonusDamMod;
	two_fronts::rpg::Stat _pIGetHit;
	two_fronts::rpg::Stat _pIEnAc;
	two_fronts::rpg::Stat _pIFMinDam;
	two_fronts::rpg::Stat _pIFMaxDam;
	two_fronts::rpg::Stat _pILMinDam;
	two_fronts::rpg::Stat _pILMaxDam;
	 two_fronts::rpg::PlayerStatValues GetPlayerStatValues() const
	{
		return { getCharacterLevel(), { _pStrength, _pBaseStr, _pMagic, _pBaseMag, _pDexterity, _pBaseDex, _pVitality, _pBaseVit, _pStatPts, _pDamageMod, _pIMinDam, _pIMaxDam, _pIAC, _pIBonusDam, _pIBonusToHit, _pIBonusAC, _pIBonusDamMod, _pIGetHit, _pIEnAc, _pIFMinDam, _pIFMaxDam, _pILMinDam, _pILMaxDam, _pMagResist, _pFireResist, _pLghtResist } };
	}
	void SetPlayerStatValues(const two_fronts::rpg::PlayerStatValues &v)
	{
		setCharacterLevel(v.level);
		_pStrength = v.stats[0];
		_pBaseStr = v.stats[1];
		_pMagic = v.stats[2];
		_pBaseMag = v.stats[3];
		_pDexterity = v.stats[4];
		_pBaseDex = v.stats[5];
		_pVitality = v.stats[6];
		_pBaseVit = v.stats[7];
		_pStatPts = v.stats[8];
		_pDamageMod = v.stats[9];
		_pIMinDam = v.stats[10];
		_pIMaxDam = v.stats[11];
		_pIAC = v.stats[12];
		_pIBonusDam = v.stats[13];
		_pIBonusToHit = v.stats[14];
		_pIBonusAC = v.stats[15];
		_pIBonusDamMod = v.stats[16];
		_pIGetHit = v.stats[17];
		_pIEnAc = v.stats[18];
		_pIFMinDam = v.stats[19];
		_pIFMaxDam = v.stats[20];
		_pILMinDam = v.stats[21];
		_pILMaxDam = v.stats[22];
		_pMagResist = v.stats[23];
		_pFireResist = v.stats[24];
		_pLghtResist = v.stats[25];
	}
	two_fronts::rpg::Experience _pExperience;
	two_fronts::rpg::Stat infiniteBottleEnergy = 0;
	bool HasInfiniteBottle() const;
	bool DepositInfiniteBottle(two_fronts::rpg::Stat energy);
	bool TryDepositPotion(item_misc_id potion, bool persistItem = true);
	void UseInfiniteBottle(two_fronts::rpg::DamageKind priority = two_fronts::rpg::DamageKind::Physical);
	void HelysLeech(two_fronts::rpg::Stat before, two_fronts::rpg::Stat after, ItemSpecialEffect flags, const Item *firingHand = nullptr, bool spell = false);
    unsigned HelysResonanceCount() const;
    bool HelysAbsoluteBlock() const;
    two_fronts::rpg::Stat HelysBlockBonus() const;
    two_fronts::rpg::Stat HelysPenetration(bool elemental, const Item *firingHand = nullptr) const;
	void HelysBlockRecovery(two_fronts::rpg::Stat damage, two_fronts::rpg::Stat rawBlock, bool elemental);
	void TickHelysRegen();
	bool HelysPhaseActive() const;
	bool HelysPhaseCanEnter(Point tile) const;
	two_fronts::rpg::PhaseTracker helysPhase {};
	uint64_t helysSimulationTick = 0;
	two_fronts::rpg::RegenCarry helysRegenCarry {};
	unsigned helysCombatTicks = 0;
    two_fronts::DefenseState helysDefense {};
    void RefreshHelysDefense();
    two_fronts::rpg::Stat HelysAdaptiveArmor(two_fronts::rpg::Stat base) const;
	two_fronts::rpg::Stat RollPartialLife() const;
	two_fronts::rpg::Stat RollPartialMana() const;
	PLR_MODE _pmode;
	int8_t walkpath[MaxPathLengthPlayer];
	bool plractive;
	action_id destAction;
	int destParam1;
	int destParam2;
	int destParam3;
	int destParam4;
	int64_t _pGold;

	/**
	 * @brief Contains Information for current Animation
	 */
	AnimationInfo AnimInfo;
	/**
	 * @brief Contains a optional preview ClxSprite that is displayed until the current command is handled by the game logic
	 */
	OptionalClxSprite previewCelSprite;
	/**
	 * @brief Contains the progress to next game tick when previewCelSprite was set
	 */
	int8_t progressToNextGameTickWhenPreviewWasSet;
	/** @brief Bitmask using item_special_effect */
	ItemSpecialEffect _pIFlags;
	/**
	 * @brief Contains Data (Sprites) for the different Animations
	 */
	std::array<PlayerAnimationData, enum_size<player_graphic>::value> AnimationData;
	std::array<OptionalOwnedClxSpriteSheet, 2> PartyInfoSprites;
	std::array<std::string, 2> PartyInfoSpriteLocations;
	int8_t _pNFrames;
	int8_t _pWFrames;
	int8_t _pAFrames;
	int8_t _pAFNum;
	int8_t _pSFrames;
	int8_t _pSFNum;
	int8_t _pHFrames;
	int8_t _pDFrames;
	int8_t _pBFrames;
	int8_t InvGrid[InventoryGridCells];

	uint8_t plrlevel;
	bool plrIsOnSetLevel;
	ActorPosition position;
	Direction _pdir; // Direction faced by player (direction enum)
	HeroClass _pClass;
	// Derived from equipped items, never serialized.
	two_fronts::MarineVisual marineVisual = two_fronts::MarineVisual::Unarmed;
	// Transient simulation state; never persisted or shared between players.
	two_fronts::FirearmInput firearmInput;
	std::array<two_fronts::FirearmClock, 2> firearmClocks;
	std::array<two_fronts::FirearmShotTrace, 2> firearmTraces;
	bool firearmAnimation = false;
    int GetOverchargeStep() const;
    bool CanPayOvercharge(two_fronts::rpg::Stat cost) const;
    bool PayOvercharge(two_fronts::rpg::Stat cost);
    int attackOverchargeStep = two_fronts::overcharge::MinStep;
    int spellOverchargeStep = two_fronts::overcharge::MinStep;
    int bowVolleyOvercharge = 0;
    bool meleeChargePaid = false;
    bool bowFollowupEmitted = false;
    bool spellCastResolved = false;
	two_fronts::EquipClass HelysEquipClass() const;
	two_fronts::EquipItem HelysEquipItem(const Item &item) const;
	bool HasEquippedHorizon() const;
	two_fronts::StarterItem EquippedFirearm(inv_body_loc hand) const;
	two_fronts::PairPolicy HelysHandPair(const Item &left, const Item &right) const;
	bool HasFirearm() const;
	bool CanHelysOneHand(const Item &item) const;


private:
	two_fronts::rpg::Level _pLevel = 1; // Use get/setCharacterLevel to ensure this attribute stays within the accepted range

public:
	uint8_t _pgfxnum; // Bitmask indicating what variant of the sprite the player is using. The 3 lower bits define weapon (PlayerWeaponGraphic) and the higher bits define armour (starting with PlayerArmorGraphic)
	int8_t _pISplLvlAdd;
	/** @brief Specifies whether players are in non-PvP mode. */
	bool friendlyMode = true;

	/** @brief The next queued spell */
	SpellCastInfo queuedSpell;
	/** @brief The spell that is currently being cast */
	SpellCastInfo executedSpell;
	/* @brief Which spell should be executed with CURSOR_TELEPORT */
	SpellID inventorySpell;
	/* @brief Inventory location for scrolls with CURSOR_TELEPORT */
	int8_t spellFrom;
	SpellID _pRSpell;
	SpellType _pRSplType;
	SpellID _pSBkSpell;
	uint8_t _pSplLvl[64];
	/** @brief Bitmask of staff spell */
	uint64_t _pISpells;
	/** @brief Bitmask of learned spells */
	uint64_t _pMemSpells;
	/** @brief Bitmask of abilities */
	uint64_t _pAblSpells;
	/** @brief Bitmask of spells available via scrolls */
	uint64_t _pScrlSpells;
	SpellFlag _pSpellFlags;
	SpellID _pSplHotKey[NumHotkeys];
	SpellType _pSplTHotKey[NumHotkeys];
	bool _pBlockFlag;
	bool _pInvincible;
	int8_t _pLightRad;
	/** @brief True when the player is transitioning between levels */
	bool _pLvlChanging;

	int8_t _pArmorClass;
	two_fronts::rpg::Stat _pMagResist;
	two_fronts::rpg::Stat _pFireResist;
	two_fronts::rpg::Stat _pLghtResist;
	bool _pInfraFlag;
	/** Player's direction when ending movement. Also used for casting direction of SpellID::FireWall. */
	Direction tempDirection;

	bool _pLvlVisited[NUMLEVELS];
	bool _pSLvlVisited[NUMLEVELS]; // only 10 used

	item_misc_id _pOilType;
	uint8_t pTownWarps;
	uint8_t pDungMsgs;
	uint8_t pLvlLoad;
	bool pManaShield;
	uint8_t pDungMsgs2;
	bool pOriginalCathedral;
	uint8_t pDiabloKillLevel;
	uint16_t wReflections;
	ItemSpecialEffectHf pDamAcFlags;

	[[nodiscard]] std::string_view name() const
	{
		return _pName;
	}

	/**
	 * @brief Convenience function to get the base stats/bonuses for this player's class
	 */
	[[nodiscard]] const ClassAttributes &getClassAttributes() const
	{
		return GetClassAttributes(_pClass);
	}

	[[nodiscard]] const PlayerCombatData &getPlayerCombatData() const
	{
		return GetPlayerCombatDataForClass(_pClass);
	}

	[[nodiscard]] const PlayerData &getPlayerData() const
	{
		return GetPlayerDataForClass(_pClass);
	}

	/**
	 * @brief Gets the translated name for the character's class
	 */
	[[nodiscard]] std::string_view getClassName() const
	{
		return _(getPlayerData().className);
	}

	[[nodiscard]] int getBaseToBlock() const
	{
		return getPlayerCombatData().baseToBlock;
	}

	void CalcScrolls();

	bool CanUseItem(const Item &item) const;

	bool CanCleave()
	{
		switch (_pClass) {
		case HeroClass::Warrior:
		case HeroClass::Rogue:
		case HeroClass::Sorcerer:
			return false;
		case HeroClass::Monk:
			return isEquipped(ItemType::Staff);
		case HeroClass::Bard:
			return InvBody[INVLOC_HAND_LEFT]._itype == ItemType::Sword && InvBody[INVLOC_HAND_RIGHT]._itype == ItemType::Sword;
		case HeroClass::Barbarian:
			return isEquipped(ItemType::Axe) || (!isEquipped(ItemType::Shield) && (isEquipped(ItemType::Mace, true) || isEquipped(ItemType::Sword, true)));
		default:
			return false;
		}
	}

	bool isEquipped(ItemType itemType, bool isTwoHanded = false)
	{
		switch (itemType) {
		case ItemType::Sword:
		case ItemType::Axe:
		case ItemType::Bow:
		case ItemType::Mace:
		case ItemType::Shield:
		case ItemType::Staff:
			return (InvBody[INVLOC_HAND_LEFT]._itype == itemType && (!isTwoHanded || InvBody[INVLOC_HAND_LEFT]._iLoc == ILOC_TWOHAND))
			    || (InvBody[INVLOC_HAND_RIGHT]._itype == itemType && (!isTwoHanded || InvBody[INVLOC_HAND_LEFT]._iLoc == ILOC_TWOHAND));
		case ItemType::LightArmor:
		case ItemType::MediumArmor:
		case ItemType::HeavyArmor:
			return InvBody[INVLOC_CHEST]._itype == itemType;
		case ItemType::Helm:
			return InvBody[INVLOC_HEAD]._itype == itemType;
		case ItemType::Ring:
			return InvBody[INVLOC_RING_LEFT]._itype == itemType || InvBody[INVLOC_RING_RIGHT]._itype == itemType;
		case ItemType::Amulet:
			return InvBody[INVLOC_AMULET]._itype == itemType;
		default:
			return false;
		}
	}

	/**
	 * @brief Remove an item from player inventory
	 * @param iv invList index of item to be removed
	 * @param calcScrolls If true, CalcScrolls() gets called after removing item
	 */
	void RemoveInvItem(int iv, bool calcScrolls = true);

	/**
	 * @brief Returns the network identifier for this player
	 */
	[[nodiscard]] uint8_t getId() const;

	void RemoveSpdBarItem(int iv);

	/**
	 * @brief Gets the most valuable item out of all the player's items that match the given predicate.
	 * @param itemPredicate The predicate used to match the items.
	 * @return The most valuable item out of all the player's items that match the given predicate, or 'nullptr' in case no
	 * matching items were found.
	 */
	template <typename TPredicate>
	const Item *GetMostValuableItem(const TPredicate &itemPredicate) const
	{
		const auto getMostValuableItem = [&itemPredicate](const Item *begin, const Item *end, const Item *mostValuableItem = nullptr) {
			for (const auto *item = begin; item < end; item++) {
				if (item->isEmpty() || !itemPredicate(*item)) {
					continue;
				}

				if (mostValuableItem == nullptr || item->_iIvalue > mostValuableItem->_iIvalue) {
					mostValuableItem = item;
				}
			}

			return mostValuableItem;
		};

		const Item *mostValuableItem = getMostValuableItem(SpdList, SpdList + MaxBeltItems);
		mostValuableItem = getMostValuableItem(InvBody, InvBody + inv_body_loc::NUM_INVLOC, mostValuableItem);
		mostValuableItem = getMostValuableItem(InvList, InvList + _pNumInv, mostValuableItem);

		return mostValuableItem;
	}

	/**
	 * @brief Gets the base value of the player's specified attribute.
	 * @param attribute The attribute to retrieve the base value for
	 * @return The base value for the requested attribute.
	 */
	two_fronts::rpg::Stat GetBaseAttributeValue(CharacterAttribute attribute) const;

	/**
	 * @brief Gets the current value of the player's specified attribute.
	 * @param attribute The attribute to retrieve the current value for
	 * @return The current value for the requested attribute.
	 */
	two_fronts::rpg::Stat GetCurrentAttributeValue(CharacterAttribute attribute) const;

	/**
	 * @brief Gets the maximum value of the player's specified attribute.
	 * @param attribute The attribute to retrieve the maximum value for
	 * @return The maximum value for the requested attribute.
	 */
	two_fronts::rpg::Stat GetMaximumAttributeValue(CharacterAttribute attribute) const;

	/**
	 * @brief Get the tile coordinates a player is moving to (if not moving, then it corresponds to current position).
	 */
	Point GetTargetPosition() const;

	/**
	 * @brief Returns the index of the given position in `walkpath`, or -1 if not found.
	 */
	int GetPositionPathIndex(Point position);

	/**
	 * @brief Says a speech line.
	 * @todo BUGFIX Prevent more than one speech to be played at a time (reject new requests).
	 */
	void Say(HeroSpeech speechId) const;
	/**
	 * @brief Says a speech line after a given delay.
	 * @param speechId The speech ID to say.
	 * @param delay Multiple of 50ms wait before starting the speech
	 */
	void Say(HeroSpeech speechId, int delay) const;
	/**
	 * @brief Says a speech line, without random variants.
	 */
	void SaySpecific(HeroSpeech speechId) const;

	/**
	 * @brief Attempts to stop the player from performing any queued up action. If the player is currently walking, his walking will
	 * stop as soon as he reaches the next tile. If any action was queued with the previous command (like targeting a monster,
	 * opening a chest, picking an item up, etc) this action will also be cancelled.
	 */
	void Stop();

	/**
	 * @brief Is the player currently walking?
	 */
	bool isWalking() const;

	/**
	 * @brief Returns item location taking into consideration barbarian's ability to hold two-handed maces and clubs in one hand.
	 */
	item_equip_type GetItemLocation(const Item &item) const
	{
		if (item._itype == ItemType::Firearm && CanHelysOneHand(item))
			return ILOC_ONEHAND;
		if (_pClass == HeroClass::Barbarian && item._iLoc == ILOC_TWOHAND && IsAnyOf(item._itype, ItemType::Sword, ItemType::Mace))
			return ILOC_ONEHAND;
		return item._iLoc;
	}

	/**
	 * @brief Return player's armor value
	 */
	two_fronts::rpg::Stat GetArmor() const
	{
		return HelysAdaptiveArmor(two_fronts::rpg::SignedAdd(two_fronts::rpg::SignedAdd(_pIBonusAC, _pIAC), _pDexterity / 5));
	}

	/**
	 * @brief Return player's melee to hit value
	 */
	two_fronts::rpg::Stat GetMeleeToHit() const
	{
		if (HelysRpgMode()) return 100;
		return two_fronts::rpg::SignedAdd(two_fronts::rpg::SignedAdd(_pDexterity / 2, _pIBonusToHit), static_cast<int64_t>(getCharacterLevel()) + getPlayerCombatData().baseMeleeToHit);
	}

	/**
	 * @brief Return player's melee to hit value, including armor piercing
	 */
	two_fronts::rpg::Stat GetMeleePiercingToHit() const
	{
		if (HelysRpgMode()) return 100;
		auto hper = GetMeleeToHit();
		// in hellfire armor piercing ignores % of enemy armor instead, no way to include it here
		if (!gbIsHellfire)
			hper = two_fronts::rpg::SignedAdd(hper, _pIEnAc);
		return hper;
	}

	/**
	 * @brief Return player's ranged to hit value
	 */
	two_fronts::rpg::Stat GetRangedToHit() const
	{
		if (HelysRpgMode()) return 100;
		return two_fronts::rpg::SignedAdd(two_fronts::rpg::SignedAdd(_pDexterity, _pIBonusToHit), static_cast<int64_t>(getCharacterLevel()) + getPlayerCombatData().baseRangedToHit);
	}

	two_fronts::rpg::Stat GetRangedPiercingToHit() const
	{
		if (HelysRpgMode()) return 100;
		auto hper = GetRangedToHit();
		// in hellfire armor piercing ignores % of enemy armor instead, no way to include it here
		if (!gbIsHellfire)
			hper = two_fronts::rpg::SignedAdd(hper, _pIEnAc);
		return hper;
	}

	/**
	 * @brief Return magic hit chance
	 */
	two_fronts::rpg::Stat GetMagicToHit() const
	{
		if (HelysRpgMode()) return 100;
		return two_fronts::rpg::SignedAdd(_pMagic, getPlayerCombatData().baseMagicToHit);
	}

	/**
	 * @brief Return block chance
	 * @param useLevel - indicate if player's level should be added to block chance (the only case where it isn't is blocking a trap)
	 */
	two_fronts::rpg::Stat GetBlockChance(bool useLevel = true) const
	{
		auto blkper = two_fronts::rpg::SignedAdd(two_fronts::rpg::SignedAdd(_pDexterity, getBaseToBlock()), HelysBlockBonus());
		if (useLevel && !HelysRpgMode())
			blkper = two_fronts::rpg::SignedAdd(blkper, static_cast<int64_t>(getCharacterLevel()) * 2);
		return blkper;
	}

	/**
	 * @brief Return reciprocal of the factor for calculating damage reduction due to Mana Shield.
	 *
	 * Valid only for players with Mana Shield spell level greater than zero.
	 */
	int GetManaShieldDamageReduction();

	/**
	 * @brief Gets the effective spell level for the player, considering item bonuses
	 * @param spell SpellID enum member identifying the spell
	 * @return effective spell level
	 */
	int GetSpellLevel(SpellID spell) const
	{
		if (spell == SpellID::Invalid || static_cast<std::size_t>(spell) >= sizeof(_pSplLvl)) {
			return 0;
		}

		return std::max<int>(_pISplLvlAdd + _pSplLvl[static_cast<std::size_t>(spell)], 0);
	}

	bool IsTwoFrontsMarine() const { return _pClass == HeroClass::PsionicMarine; }

	int GetInnateSpellLevel(SpellID spell) const
	{
		if (HelysRpgMode()) {
			if (const auto *innate = two_fronts::FindSharedHelysInnate(spell))
				return innate->effectiveSpellLevel;
		}
		return two_fronts::NativeInnateLevel(static_cast<uint8_t>(_pClass), spell);
	}

	int GetSpellLevel(SpellID spell, SpellType type) const
	{
		if (type == SpellType::Skill && HelysRpgMode()) {
			if (const auto *innate = two_fronts::FindSharedHelysInnate(spell))
				return innate->effectiveSpellLevel;
		}
		if (IsTwoFrontsMarine() && type == SpellType::Skill)
			return GetInnateSpellLevel(spell);
		return GetSpellLevel(spell);
	}

	/**
	 * @brief Return monster armor value after including player's armor piercing % (hellfire only)
	 * @param monsterArmor - monster armor before applying % armor pierce
	 * @param isMelee - indicates if it's melee or ranged combat
	 */
	two_fronts::rpg::Stat CalculateArmorPierce(two_fronts::rpg::Stat monsterArmor, bool isMelee, const Item *firingHand = nullptr) const
	{
		if (HelysRpgMode()) return two_fronts::rpg::Positive(monsterArmor);
		auto tmac = monsterArmor;
		if (_pIEnAc > 0) {
			if (gbIsHellfire) {
				const auto pIEnAc = _pIEnAc - 1;
				if (pIEnAc > 0)
					tmac = pIEnAc >= 63 ? 0 : tmac >> pIEnAc;
				else
					tmac -= tmac / 4;
			}
			if (isMelee && _pClass == HeroClass::Barbarian) {
				tmac -= monsterArmor / 8;
			}
		}
		if (tmac < 0)
			tmac = 0;

		return two_fronts::rpg::SignedScale(tmac, 100 - std::min<two_fronts::rpg::Stat>(100,HelysPenetration(false,firingHand)),100);
	}

	/**
	 * @brief Calculates the players current Hit Points as a percentage of their max HP and stores it for later reference
	 *
	 * The stored value is unused...
	 * @see _pHPPer
	 * @return The players current hit points as a percentage of their maximum (from 0 to 80%)
	 */
	int UpdateHitPointPercentage()
	{
		_pHPPer = two_fronts::rpg::Gauge(_pHitPoints, _pMaxHP, 81);

		return _pHPPer;
	}

	int UpdateManaPercentage()
	{
		_pManaPer = two_fronts::rpg::Gauge(_pMana, _pMaxMana, 81);

		return _pManaPer;
	}

	/**
	 * @brief Restores between 1/8 (inclusive) and 1/4 (exclusive) of the players max HP (further adjusted by class).
	 *
	 * This determines a random amount of non-fractional life points to restore then scales the value based on the
	 *  player class. Warriors/barbarians get between 1/4 and 1/2 life restored per potion, rogue/monk/bard get 3/16
	 *  to 3/8, and sorcerers get the base amount.
	 */
	void RestorePartialLife();

	/**
	 * @brief Resets hp to maxHp
	 */
	void RestoreFullLife()
	{
		_pHitPoints = _pMaxHP;
		_pHPBase = _pMaxHPBase;
	}

	/**
	 * @brief Restores between 1/8 (inclusive) and 1/4 (exclusive) of the players max Mana (further adjusted by class).
	 *
	 * This determines a random amount of non-fractional mana points to restore then scales the value based on the
	 *  player class. Sorcerers get between 1/4 and 1/2 mana restored per potion, rogue/monk/bard get 3/16 to 3/8,
	 *  and warrior/barbarian get the base amount. However if the player can't use magic due to an equipped item then
	 *  they get nothing.
	 */
	void RestorePartialMana();

	/**
	 * @brief Resets mana to maxMana (if the player can use magic)
	 */
	void RestoreFullMana()
	{
		if (HasNoneOf(_pIFlags, ItemSpecialEffect::NoMana)) {
			_pMana = _pMaxMana;
			_pManaBase = _pMaxManaBase;
		}
	}
	/**
	 * @brief Sets the readied spell to the spell in the specified equipment slot. Does nothing if the item does not have a valid spell.
	 * @param bodyLocation - the body location whose item will be checked for the spell.
	 * @param forceSpell - if true, always change active spell, if false, only when current spell slot is empty
	 */
	void ReadySpellFromEquipment(inv_body_loc bodyLocation, bool forceSpell);

	/**
	 * @brief Does the player currently have a ranged weapon equipped?
	 */
	bool UsesRangedWeapon() const
	{
		return HasFirearm() || static_cast<PlayerWeaponGraphic>(_pgfxnum & 0xF) == PlayerWeaponGraphic::Bow;
	}

	bool CanChangeAction()
	{
		if (_pmode == PM_STAND)
			return true;
		if (_pmode == PM_ATTACK && AnimInfo.currentFrame >= _pAFNum)
			return true;
		if (_pmode == PM_RATTACK && AnimInfo.currentFrame >= _pAFNum)
			return true;
		if (_pmode == PM_SPELL && AnimInfo.currentFrame >= _pSFNum)
			return true;
		if (isWalking() && AnimInfo.isLastFrame())
			return true;
		return false;
	}

	[[nodiscard]] player_graphic getGraphic() const;

	[[nodiscard]] uint16_t getSpriteWidth() const;

	void getAnimationFramesAndTicksPerFrame(player_graphic graphics, int8_t &numberOfFrames, int8_t &ticksPerFrame) const;

	[[nodiscard]] ClxSprite currentSprite() const
	{
		// The native block timings remain intact, but the Horizon has its own shield
		// art. Render a shield-free base pose rather than the baked-in buckler.
		if (!IsTwoFrontsMarine() && _pmode == PM_BLOCK && HasEquippedHorizon()) {
			const auto &stand = AnimationData[static_cast<size_t>(player_graphic::Stand)];
			if (stand.sprites)
				return stand.spritesForDirection(_pdir)[0];
		}
		return previewCelSprite ? *previewCelSprite : AnimInfo.currentSprite();
	}
	[[nodiscard]] Displacement getRenderingOffset(const ClxSprite sprite) const
	{
		Displacement offset = { -CalculateSpriteTileCenterX(sprite.width()), 0 };
		if (isWalking())
			offset += GetOffsetForWalking(AnimInfo, _pdir);
		return offset;
	}

	/**
	 * @brief Updates previewCelSprite according to new requested command
	 * @param cmdId What command is requested
	 * @param point Point for the command
	 * @param wParam1 First Parameter
	 * @param wParam2 Second Parameter
	 */
	void UpdatePreviewCelSprite(_cmd_id cmdId, Point point, uint16_t wParam1, uint16_t wParam2);

	[[nodiscard]] two_fronts::rpg::Level getCharacterLevel() const
	{
		return _pLevel;
	}

	/**
	 * @brief Sets the character level to the target level or nearest valid value.
	 * @param level New character level, will be clamped to the allowed range
	 */
	void setCharacterLevel(two_fronts::rpg::Level level);

	[[nodiscard]] two_fronts::rpg::Level getMaxCharacterLevel() const;

	[[nodiscard]] bool isMaxCharacterLevel() const
	{
		return getCharacterLevel() >= getMaxCharacterLevel();
	}

private:
	void _addExperience(uint64_t experience, int levelDelta);

public:
	/**
	 * @brief Adds experience to the local player based on the current game mode
	 * @param experience base value to add, this will be adjusted to prevent power leveling in multiplayer games
	 */
	void addExperience(uint64_t experience)
	{
		_addExperience(experience, 0);
	}

	/**
	 * @brief Adds experience to the local player based on the difference between the monster level
	 * and current level, then also applying the power level cap in multiplayer games.
	 * @param experience base value to add, will be scaled up/down by the difference between player and monster level
	 * @param monsterLevel level of the monster that has rewarded this experience
	 */
	void addExperience(uint64_t experience, int monsterLevel)
	{
		_addExperience(experience, static_cast<int>(std::clamp<int64_t>(static_cast<int64_t>(monsterLevel) - getCharacterLevel(), INT32_MIN, INT32_MAX)));
	}

	[[nodiscard]] uint64_t getNextExperienceThreshold() const;

	/** @brief Checks if the player is on the same level as the local player (MyPlayer). */
	bool isOnActiveLevel() const
	{
		if (setlevel)
			return isOnLevel(setlvlnum);
		return isOnLevel(currlevel);
	}

	/** @brief Checks if the player is on the corresponding level. */
	bool isOnLevel(uint8_t level) const
	{
		return !this->plrIsOnSetLevel && this->plrlevel == level;
	}
	/** @brief Checks if the player is on the corresponding level. */
	bool isOnLevel(_setlevels level) const
	{
		return this->plrIsOnSetLevel && this->plrlevel == static_cast<uint8_t>(level);
	}
	/** @brief Checks if the player is on a arena level. */
	bool isOnArenaLevel() const
	{
		return plrIsOnSetLevel && IsArenaLevel(static_cast<_setlevels>(plrlevel));
	}
	void setLevel(uint8_t level)
	{
		this->plrlevel = level;
		this->plrIsOnSetLevel = false;
	}
	void setLevel(_setlevels level)
	{
		this->plrlevel = static_cast<uint8_t>(level);
		this->plrIsOnSetLevel = true;
	}

	/** @brief Returns a character's life based on starting life, character level, and base vitality. */
	two_fronts::rpg::Stat calculateBaseLife() const;

	/** @brief Returns a character's mana based on starting mana, character level, and base magic. */
	two_fronts::rpg::Stat calculateBaseMana() const;

	/**
	 * @brief Sets a tile/dPlayer to be occupied by the player
	 * @param position tile to update
	 * @param isMoving specifies whether the player is moving or not (true/moving results in a negative index in dPlayer)
	 */
	void occupyTile(Point position, bool isMoving) const;

	/** @brief Checks if the player level is owned by local client. */
	bool isLevelOwnedByLocalClient() const;

	/** @brief Checks if the player is holding an item of the provided type, and is usable. */
	bool isHoldingItem(const ItemType type) const
	{
		const Item &leftHandItem = InvBody[INVLOC_HAND_LEFT];
		const Item &rightHandItem = InvBody[INVLOC_HAND_RIGHT];

		return (type == leftHandItem._itype && leftHandItem._iStatFlag) || (type == rightHandItem._itype && rightHandItem._iStatFlag);
	}

	bool hasNoLife() const
	{
		return leveltype == DTYPE_TOWN ? false : _pHitPoints >> 6 <= 0;
	}

	bool hasNoMana() const
	{
		return _pMana >> 6 <= 0;
	}
};

extern DVL_API_FOR_TEST uint8_t MyPlayerId;
extern DVL_API_FOR_TEST Player *MyPlayer;
extern DVL_API_FOR_TEST std::vector<Player> Players;
/** @brief What Player items and stats should be displayed? Normally this is identical to MyPlayer but can differ when /inspect was used. */
extern Player *InspectPlayer;
/** @brief Do we currently inspect a remote player (/inspect was used)? In this case the (remote) players items and stats can't be modified. */
inline bool IsInspectingPlayer()
{
	return MyPlayer != InspectPlayer;
}
extern bool MyPlayerIsDead;

Player *PlayerAtPosition(Point position, bool ignoreMovingPlayers = false);

/**
 * @brief Get the players current portrait sprite which is used for the party panel.
 * @param player
 */
ClxSprite GetPlayerPortraitSprite(Player &player);
bool IsPlayerUnarmed(Player &player);

void LoadPlrGFX(Player &player, player_graphic graphic);
void InitPlayerGFX(Player &player);
void ResetPlayerGFX(Player &player);

/**
 * @brief Sets the new Player Animation with all relevant information for rendering
 * @param player The player to set the animation for
 * @param graphic What player animation should be displayed
 * @param dir Direction of the animation
 * @param numberOfFrames Number of Frames in Animation
 * @param delayLen Delay after each Animation sequence
 * @param flags Specifies what special logics are applied to this Animation
 * @param numSkippedFrames Number of Frames that will be skipped (for example with modifier "faster attack")
 * @param distributeFramesBeforeFrame Distribute the numSkippedFrames only before this frame
 */
void NewPlrAnim(Player &player, player_graphic graphic, Direction dir, AnimationDistributionFlags flags = AnimationDistributionFlags::None, int8_t numSkippedFrames = 0, int8_t distributeFramesBeforeFrame = 0);
void SetPlrAnims(Player &player);
void CreatePlayer(Player &player, HeroClass c);
two_fronts::rpg::Stat CalcStatDiff(Player &player);
#ifdef _DEBUG
void NextPlrLevel(Player &player);
#endif
void AddPlrMonstExper(int lvl, uint64_t exp, char pmask);
void ApplyPlrDamage(DamageType damageType, Player &player, two_fronts::rpg::Stat dam, int minHP = 0, two_fronts::rpg::Stat frac = 0, DeathReason deathReason = DeathReason::MonsterOrTrap, Monster *source = nullptr, MissileID sourceMissile = MissileID::Arrow);
void InitPlayer(Player &player, bool FirstTime);
void InitMultiView();
void PlrClrTrans(Point position);
void PlrDoTrans(Point position);
void SetPlayerOld(Player &player);
void FixPlayerLocation(Player &player, Direction bDir);
void StartStand(Player &player, Direction dir);
void StartPlrBlock(Player &player, Direction dir);
void FixPlrWalkTags(const Player &player);
void StartPlrHit(Player &player, two_fronts::rpg::Stat dam, bool forcehit);
void StartPlayerKill(Player &player, DeathReason deathReason);
/**
 * @brief Strip the top off gold piles that are larger than MaxGold
 */
void StripTopGold(Player &player);
void SyncPlrKill(Player &player, DeathReason deathReason);
void RemovePlrMissiles(const Player &player);
void StartNewLvl(Player &player, interface_mode fom, int lvl);
void RestartTownLvl(Player &player);
void StartWarpLvl(Player &player, size_t pidx);
void ProcessPlayers();
// Returns true if the Helys firearm path owns this button event.
bool SetHelysFirearmButton(bool right, bool down);
bool SetHelysZoom(bool down);
void ClearHelysFirearmInput();
bool HelysSniperZoomActive();
bool HelysMotorAvailable(unsigned hand);
bool ToggleHelysMotor(unsigned hand);
bool SetHelysMotorKey(unsigned hand, bool down);
int HelysSingleGatlingHand();
bool HelysCanZoom();
bool HelysFirearmControlsActive();
bool HelysFirearmHandAvailable(unsigned hand);
enum class HelysTouchAction { None, LeftMotor, RightMotor, Zoom, Interact };
HelysTouchAction HelysTouchSlot(unsigned slot);
bool HelysMotorEnabled(unsigned hand);
bool HelysWorldZoomed();
void SyncHelysFirearmEquipment(Player &player);
void UpdateHelysFirearmContext();
void ClrPlrPath(Player &player);
bool PosOkPlayer(const Player &player, Point position);
void MakePlrPath(Player &player, Point targetPosition, bool endspace);
void CheckPlrSpell(bool isShiftHeld, SpellID spellID = MyPlayer->_pRSpell, SpellType spellType = MyPlayer->_pRSplType);
void SyncPlrAnim(Player &player);
void SyncInitPlrPos(Player &player);
void SyncInitPlr(Player &player);
void CheckStats(Player &player);
void ModifyPlrStr(Player &player, two_fronts::rpg::Stat l);
void ModifyPlrMag(Player &player, two_fronts::rpg::Stat l);
void ModifyPlrDex(Player &player, two_fronts::rpg::Stat l);
void ModifyPlrVit(Player &player, two_fronts::rpg::Stat l);
void SetPlayerHitPoints(Player &player, two_fronts::rpg::Stat val);
void SetPlrStr(Player &player, two_fronts::rpg::Stat v);
void SetPlrMag(Player &player, two_fronts::rpg::Stat v);
void SetPlrDex(Player &player, two_fronts::rpg::Stat v);
void SetPlrVit(Player &player, two_fronts::rpg::Stat v);
void InitDungMsgs(Player &player);
void PlayDungMsgs();

} // namespace devilution
