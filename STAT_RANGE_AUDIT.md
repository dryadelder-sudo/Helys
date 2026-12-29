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
