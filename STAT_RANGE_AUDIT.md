# HELYS stat range audit — 2026-12-29

Read-only audit of current main `0c7a5c73e389aedd5bdefe136394f035eb9d33ec` (KAYO / DevilutionX 1.6-dev). Maintainer asked whether limits can accept original HELYS overpowered gear. No balance target is approved yet; no live limits changed.

## Verified caps and storage

| Field | Current behavior | Storage / hazard |
| --- | --- | --- |
| Magic, fire, lightning resistance | 0–75 in CalcPlrResists, MaxResistance=75 | Player and missile temporary resistance signed 8-bit (-128..127); full save signed 8-bit; panel formatter int8_t; item tooltips display 75 MAX for any higher item bonus. Item affix values int16_t. |
| HP / mana capacity | 2,000 each after CalcPlrLifeMana; HP minimum 1 | runtime int and full/packed save int32_t, six fractional bits (int32 positive representable whole max 33,554,431). HP/mana UI ratio multiplies by 81 using int; widening intermediates required before larger caps. Individual item _iPLHP/_iPLMana signed 16-bit fixed point, positive max ~511.98. |
| STR/MAG/DEX/VIT | computed 0–750; base max class-specific | player runtime int, full save int32_t; class attributes table and PlayerPack/PlayerNetPack base attributes uint8_t (255). Staged Marine has 250 base each. |
| Unspent stat points | runtime int, bounded by remaining base attribute room | PlayerPack and PlayerNetPack uint8_t (255); greater values would truncate. |
| Character level | 50 thresholds in Experience.tsv | TSV reader and player level/setter/getter uint8_t, max 255; PlayerPack uint8_t, PlayerNetPack int8_t (127 positive), player-level network messages/hero UI need review. Dungeon level is unrelated. |
| XP | last current threshold 1,583,495,809, 32-bit unsigned max 4,294,967,295 | ExperienceData vector<uint32_t>, parser, runtime _pExperience, getter, packed/network and full saves use uint32_t. _addExperience clamps gain and total, has unsigned subtraction if current exceeds cap. XP panel and formatting take uint32_t; XP bar uses uint64 intermediates but remaining paths need widening. |
| Hit / block | native final rolls 5–95% hit, 0–100% block in player/missile paths | keep rating/roll distinct; do not make RNG probability >100 on cap lift. |
| Individual weapon base damage | item/base item table min/max damage uint8_t (255); final player damage int | review affix/unique damage multiplication, fixed-point damage, actual missile/monster/hit and network interfaces. |
| Spell level | MaxSpellLevel=15 in player.h | separate spell scaling/serialisation audit before changing; not same as character level. |

## Proposed implementation, not chosen balance

- Raw accumulated resistances store wider (int32_t), show the true stat and real item bonuses; apply a separately bounded effective mitigation after any approved penetration (75 legacy, optionally up to 100 for HELYS design). Resistances above 100 must not turn incoming damage negative/heal; decide whether overcap buffers penetration or another mechanic. Current missiles.cpp subtracts damage * resistance / 100 and needs checked 64-bit intermediates and a nonnegative result. Preserve native defaults unless maintainer chooses new rules.
- Wider stat arithmetic (int64_t intermediate and checked narrowing), item-local HP/mana affix storage, damage, regen, leech, block, armor, CDR and nested resonance multipliers. Keep meaningful caps rule-specific; no blanket uint64 conversion or unlimited percentages. Flasks/UI must work at e.g. 100,000 or more HP/mana without overflow; values are QA examples, not balance targets. Preserve class/Marine talent progression unless expressly changed.
- Level >255 requires changing class-level types, getters/setters, experience table parser, level-based spell/stat/damage/drops/monster formulas and UI. Level >127 already incompatible with current signed network level. Level >50 even below byte cap requires new monotonic XP thresholds and deliberate progression; avoid huge unchecked tables and out-of-range lookup (getThresholdForLevel currently bounds index with getMaxLevel, not getMaxLevel-1). XP use uint64 arithmetic/storage with a deliberate upper bound, check addition and all scaling before narrowing; audit Lua/formatting and shrine XP changes. Design XP curve independently of base-stat allocation and level-based damage/monster scaling.
- Save strategy: native .sv character data uses PlayerPack and full-game loadsave independently. Do not silently widen packed structs or change legacy offsets, as that breaks older saves; use versioned HELYS-specific state extension (exact design pending), migration and validation before activation. Derived fields like resistances may be recalculated from equipped items after load rather than persisted widened if authoritative calculations guarantee equivalence; hero-only and full-game reload paths both need tests. Keep compatibility baseline and existing Android identity; do not advertise multiplayer compatibility for new extended stats until protocol version/roundtrip/validation is independently established. No save truncation to fit old format.
- QA: boundaries 75/100/127/128/500 resist, 2,000/2,001/100,000 HP/mana, 255/256/750/751 base/total/points, lvl 49/50/51/127/128/255/256, XP around 2^32, no overflow/negative damage, save/reload hero/full game, old 0.0 save migration and failure-safe handling, UI actual vs effective, death/leech/regeneration/damage, unique stacking, existing Diablo/Hellfire regression. Host arithmetic test first, native compilation and device validation afterward; no build until approved.

## Source anchors
- Source/player.h lines 40, 226–258, 307, 344–347, 684–701, 804–817.
- Source/items.cpp 2530–2533, 2630–2652, 3910–3930; Source/items.h 212–241; Source/tables/itemdat.h min/max damage.
- Source/missiles.cpp 371–430, 1122–1180; Source/player.cpp 1985–2009, 2386–2468.
- Source/tables/playerdat.hpp ClassAttributes; Source/tables/playerdat.cpp ExperienceData and ReloadExperienceData; assets/txtdata/Experience.tsv.
- Source/pack.h PlayerPack, PlayerNetPack and Source/pack.cpp pack/unpack validation; Source/loadsave.cpp 494–523, 1350–1380; Source/pfile.cpp hero/game persistence; Source/panels/charpanel.cpp 109, 136–197; Source/qol/xpbar.cpp; Source/utils/format_int.hpp.

## Maintainer resistance rule — 2026-12-29

Confirmed target: each raw elemental resistance above 199% (i.e. 200% or more for integer ratings) grants true immunity against that damage type. Evaluate that immunity from the defender's current raw rating before attacker penetration; penetration reduces ordinary nonimmune resistance only and cannot cancel true immunity. If the defender's own effective equipment/stat state drops below 200 raw (e.g. removing gear), re-evaluate immunity. Use an explicit immunity flag/result and zero incoming damage for the corresponding element; never allow negative damage or healing through resistance. Ordinary resistance mitigation must be bounded at or below 100%, with exact pre-immunity effective cap and penetration units to be finalized; raw rating and immunity should both appear in UI. This supersedes the earlier open immunity decision. No code change/build in this pass.

## Maintainer approvals — wide RPG stats and adaptive UI (2026-12-29)

Confirmed design: use signed 64-bit RPG numeric statistics (HP/mana with fixed-point scale reviewed, damage, armor, primary attributes, resistances, allocatable points, item bonuses), unsigned 64-bit XP, and uint32_t character level. Do not blanket-widen world coordinates, IDs, rendering, animation or network identifiers. Use checked/widened arithmetic, especially multiply/divide and fixed-point scaling; probabilities remain bounded. Old saves need not remain compatible (maintainer is not playing the current development builds), but new HELYS save/load must roundtrip all values and reject incompatible formats safely. Actual gameplay caps and level/XP curve remain decisions, not the representable maxima.

Confirmed adaptive UI formatting: compact large values (K/M/B/T and appropriate higher suffixes), exact numbers in detailed views, proper localization and sign handling; ensure HP/mana and XP gauge ratios stay correct for large values. Resist UI shows raw rating and explicit immunity at 200%+, per the prior rule. Apply across character panel, item tooltips, combat damage and other relevant HUD views. Confirmation is not implementation; no build dispatched.

## Earlier shield-block overflow draft — superseded by correction below (2026-12-29)

Separate from elemental resistance/immunity. Actual probability of blocking a blockable attack cannot exceed 100%; raw shield block rating can exceed 100%. On successful valid shield block, raw block overflow above 100% produces a secondary benefit proportional to the blocked damage: physical damage overflow restores HP first, then unused restoration fills mana; elemental damage overflow reflects to its attacker instead. Example design agreed in conversation: 150% block, 1,000 blocked physical damage -> 500 restoration; elemental equivalent -> 500 reflected damage. No shield benefit for an unblocked attack; a reflected event must not recursively trigger reflection. Exact eligible damage types, event ordering, reflect mitigation and source-less traps remain implementation details to validate. No automatic healing from elemental resistance or immunity. No runtime change or build.

## Corrected maintainer routing: equipped shield versus no shield (2026-12-29)

This decision supersedes the earlier shield reflection draft. Without an equipped shield, raw elemental resistance >=200% grants immunity independent of penetration, and strictly above 200% the elemental resistance generates reflection of that element. At exactly 200% immunity only. With an equipped shield, no reflection from this mechanic; successful eligible shield block over 100% routes physical damage overflow to HP healing and elemental damage overflow to mana restoration. Actual block probability remains capped at 100%; determine raw rating before cap. Do not equate shield-block overflow with elemental resistance. Maintainer clarified restoration overflow: physical shield benefits restore HP first and any surplus to mana; elemental shield benefits restore mana first and any surplus to HP. If both are full, the new Infinite Bottle receives the unused restoration as stored energy (see below). Reflect multiplier confirmed below. Prevent reflection recursion, negative damage, and excess resource caps. No gameplay change or build.

## New original item: Infinite Bottle (maintainer concept)

When a valid shield-block restoration fills its priority pool and its secondary pool, any remaining restoration is transferred to an available Infinite Bottle rather than wasted. Physical priority HP -> mana -> bottle; elemental priority mana -> HP -> bottle. Manual click/use restores the exact HP/mana deficits from the stored reserve, never creates free energy or consumes excess reserve. Capacity intended as effectively unlimited in normal play; use checked 64-bit resource units consistent with actual HP/mana scaling. It is an energy accumulator, not an infinite source. Show actual stored energy in adaptive UI, persist it in the new HELYS save format and ensure deposit/withdrawal cannot duplicate energy. Item acquisition/eligibility (belt/inventory), insufficient-reserve allocation order and multiple-bottle behavior are not specified; proposed HP-first when clicking with insufficient reserve, pending approval. No implementation/build.

### Infinite Bottle starter and potion economy — approved

Give one Infinite Bottle to every newly created character; occupies one slot (exact belt/inventory layout pending). Purchased restorative potions automatically deposit energy into the bottle after a successful purchase, not on preview; normal healing/mana potions contribute their respective actual restorative values. Full potion deposit is calculated at purchase/pour time: Full Healing = min(max HP, 10,000), Full Mana = min(max mana, 10,000), Full Rejuvenation = min(max HP, 10,000) + min(max mana, 10,000), maximum 20,000 total. Each constituent capped independently, so unused HP allowance cannot increase mana allowance. The caps apply to purchased Full potions, not to battle-generated shield overflow, nor to the bottle's shared energy reserve (checked 64-bit capacity). No extra energy from an unsuccessful transaction, duplicate item creation or subsequent stat increase. Looted potion handling and insufficient-reserve click priority remain unspecified. No code change/build.

### Passive regeneration / Infinite Bottle reserve threshold

Retain passive HP and mana regeneration. Regenerate the respective resource first; excess may enter the shared Infinite Bottle only while its current total stored energy is below the passive-generation threshold. Proposed and clarified formula: floor(maxHP * HPRegenPercent / 100) + floor(maxMana * ManaRegenPercent / 100), using the 64-bit resource unit and checked intermediates. At 10,000 HP and 10,000 mana, regen 25% each yields 5,000 reserve, 100% each yields 20,000, 500% each yields 100,000. The sum of the two percentages is relative to each separate maximum, not a percent of combined HP+mana. Battle overflow and purchased deposits can exceed this passive threshold; never truncate stored energy if it is above the threshold or if equipment changes. No passive AFK generation above it. Percentages also scale their respective regen rates; see approved class coefficients and out-of-combat gate below. Potion transaction caps of 1,000/1,000/2,000 discussed but not yet confirmed over the earlier 10,000/10,000/20,000 approval. No implementation/build.

### Approved class-dependent regeneration and out-of-combat gate

All classes start with base 1% of their corresponding maximum HP/mana per second. VIT (HP) and MAG (mana) add percentage points per attribute point, then the equipment regen bonus multiplies the resulting base: rate = (1 + attribute * classCoefficient) * (1 + equipmentBonusPercent / 100) percent of maximum resource per second. Coefficients approved:

| Class | HP coefficient per VIT | Mana coefficient per MAG |
| --- | ---: | ---: |
| Warrior | 0.10 | 0.025 |
| Rogue | 0.075 | 0.050 |
| Sorcerer | 0.025 | 0.10 |
| Barbarian | 0.125 | 0.025 |
| Monk | 0.075 | 0.075 |
| Bard | 0.050 | 0.075 |
| Psionic Marine | 0.10 | 0.10 |

Example Warrior 100 VIT -> 11% HP/s baseline, +500% equipment -> 66%/s. Use precise fixed-point arithmetic and bounded actual restoration; no frame-dependent ticks. Passive regeneration (including its bottle deposits) is disabled during combat across all modes, and resumes only when out of combat; precise combat-state transitions and exit grace duration remain to be selected/tested. Attack attempts/receiving attacks and active hostile engagement are candidate signals; do not allow AFK regeneration during active fights. Shield absorption, leech, manual bottle use and other distinct recovery mechanics not disabled by this regen gate. Prior special Marine regen formulas must be reconciled with this new approved baseline rather than accidentally double-applied. The previous reserve rule remains separately enforced; final interpretation of baseline + bonus regen rating for reserve is to be made explicit during implementation. No runtime changes or build.

### Confirmed leech routing

Life Steal and Mana Steal generate energy from eligible actual damage according to their respective gameplay rules, but deposit it directly into the shared Infinite Bottle reserve instead of immediately restoring HP or mana, in or out of combat. Player must manually use the bottle to heal/refill; leech is battle-generated reserve energy and can exceed the passive-regeneration threshold. Preserve legal damage/hand eligibility and do not duplicate or trigger from recursive reflected events. Exact no-bottle behavior and native affix/skill scope need validation before implementation. This supersedes any direct restoration assumption for these mechanics, but does not change shield block restoration or passive regeneration rules. No runtime change or build.

### Confirmed steal calculation: actual HP lost, never overkill

For an eligible resolved hit, base both life and mana steal on actual target HP removed (after defense/mitigation, capped at remaining HP immediately before the hit). Then apply the respective uncapped steal rating in percent, using checked wide intermediates and fixed-point units. At 150% steal: applied damage 400 against target with 400 HP remaining -> 600 energy; against 600 HP remaining -> 600 energy; against 4 HP remaining -> 6 energy. A blocked or immune hit removing zero HP generates zero energy. The percentage is allowed to exceed 100% (extra energy is intentional); the damage base excludes overkill. Route each eligible result to the bottle, not instant HP/mana. Resolve sequential multi-hit/dual-wield against current HP, not pre-volley HP; no duplicate credit for a dead target or reflected recursion. No gameplay/build changes.

### Approved elemental reflection formula

Only without an equipped shield: when raw resistance is >=200%, target is immune to the corresponding damage type regardless of penetration. Reflection percentage = max(0, rawResistancePercent - 200 - attackerPenetrationPercentagePoints). Reflected same-element damage = incoming eligible damage * reflectionPercent / 100, excluding recursive reflect events. No artificial 100% reflect cap; penetration reduces reflection only, not the true immunity. E.g. 1,000 incoming: 250 resistance/no penetration -> 500 reflect; 500 resistance/no penetration -> 3,000; 500 resistance/200 penetration -> 1,000; 500 resistance/400 penetration -> zero, still immune. With shield equipped, use the previously approved shield block HP/mana overflow rules, no reflection from this mechanic. Fixed-point, safe widened arithmetic, valid attacker and actual eligible hit needed; verify reflected-event mitigation and no recursive loops in native integration. No runtime change or build.

Anti-blocklock talent in 2D/ISO: see Emergency Phase Shift in FPS_COMBAT_PORT.md (10 rapid blocks, Teleport rank 3+, DEX/MAG >50, local safe escape then backward stair/previous floor or far opposite safe tile). It does not change shield resource-routing or immunity rules.

Phase Through exception (supersedes emergency teleport proposal): while phased, a successful shield-block's otherwise-restorative overflow goes straight into Infinite Bottle, not immediate HP/mana. Still vulnerable and able to block, unable to attack. Outside phase shield overflow routing unchanged. See FPS_COMBAT_PORT.md current rule. No teleport, no prior-floor fallback.
