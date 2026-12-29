# HELYS FPS combat parity — staged follow-up (2026-12-29)

Reference: original archived Engine WIP source c2629aa50e88d46371ce7100d70b7fd86b7f8ee1 and recovered 0.9.20 policies; active KAYO-based HELYS remains authoritative.

## Implemented source change / verification pending
- KAYO's ApplyMovement previously returned for every mode other than PM_STAND. Restore local, living, single-player dungeon FPS movement during native ranged attacks (currently bows); keep PM_RATTACK, attack animation, direction and target position.temp intact.
- Use current KAYO camera movement and collision, native tile occupancy, old/last/future coordinates, light/vision, transparency neighborhood and autopickup. No old FirstPersonArchitecture*, old camera, bridge, Vulkan or world transforms. Add a bounds guard for native transparency's 3x3 accesses, and native PosOkPlayer on ranged transitions.
- No new motion permission while melee, casting, hit, block, death, level change, UI/automap/pause, multiplayer or town. No ISO/2D changes; the preexisting standing behavior is unchanged.
- Current native UsesRangedWeapon recognizes bows; extend it at the native firearm integration boundary. No Helys weapon or class activation with this change.
- Host gate/dual intent test checks 512 gate combinations, talent boundaries, independent pistol trigger clocks and mana, shared sniper and Gatling pre-spin intent. Existing recovered dual-clock test also covers independent mixed-family cadences. Host tests do not establish device input, native compilation or in-game correctness.

## Dual wield and remaining FPS parity (M2–M4 dependency)
- Psionic Marine: same-family pistols STR 50, sniper STR 100 + DEX 100, Gatling STR 200 + MAG 200. Heavy firearm plus shield DEX 200 + VIT 200. Preserve approved Godlike pair rules and suppress sniper zoom in mixed-family dual gun builds. These talent predicates are staged in dual_input_plan.hpp, not applied to HelysPairPolicy until native item/class IDs and gameplay hooks are ready.
- Dual pistols independent left/right trigger, both can be held, release one does not release the other. Dual snipers shared fire request, each uses its own clock; no forced alternation. Gatling shared fire and separate manual spin request, independent per-hand rotor, spin, cadence, costs. Mixed Godlike control routing must be checked against archived control code before enabling; no inferred mixed bindings.
- Preserve single gun + shield blocking, native class/equipment rules, correct hand identity, independent cadence, ammunition equivalent (mana), durability, damage, affix bonuses, projectiles, Gravity splash and impact/visual feedback. Use simulation time, never render-frame time for shot clocks; no duplicate charging on blocked or rejected shots. Keep original hold-to-fire in FPS and ISO/2D; only FPS permits free ranged movement.
- Current KAYO repeat action is target/action based. Audit held trigger with crosshair moving to empty ground, new monster and obstruction; retain NPC interaction and native animation boundaries. Native touch currently has a shared ControllerActionHeld; map actual independent contact ownership per button for two fire requests plus joystick/look, release/cancel/focus/menus without stuck commands. Also map KBM/controller, do not overwrite existing aim or joystick.
- Align aim and occlusion with current KAYO projection and picking; test walls, door apertures and target changes. Do not recover the old standalone FirstPersonFirearmAim geometry. Recoil visual only; don't move camera aim. Restore zoom, per-hand HUD/weapon model transforms and audio as present in original permitted assets.
- Tests on Android first: moving and shooting against walls and diagonals, correct target while strafing, repeat on empty/monster/obstruction, bow and all gun families, independent dual-pistol down/up, shared dual-sniper and spin/Gatling, menu/automap/focus/pause/town/MP restrictions, ISO/2D hold and native motion restrictions. Windows secondary. No build dispatch or new accepted checkpoint in this pass.

## Equipment parity confirmed from original engine (2026-12-29)

Archived Engine pin `c2629aa50e88d46371ce7100d70b7fd86b7f8ee1`, paths `overlay/Source/two_fronts/equip_policy.hpp`, `overlay/Source/player.h`, `overlay/Source/items.cpp`, `overlay/Source/tables/itemdat.{h,cpp}`, `overlay/assets/txtdata/items/two_fronts_sono.tsv` and original equip/affix test. Current staged equip_policy.hpp is byte-for-byte identical to the archived policy. Its rules are retained, not redesigned:

| Class | Ordinary, enchanted and Tamed firearms | Ordinary/Tamed Horizon |
| --- | --- | --- |
| Warrior | Pistol | yes |
| Rogue | Sniper | no |
| Sorcerer | Gatling | no |
| Barbarian | Pistol, Gatling | no |
| Monk | Sniper, Gatling | no |
| Bard | Pistol, Sniper | no |
| Psionic Marine | Pistol, Sniper, Gatling | yes |

- All seven classes may equip any Godlike firearm or Godlike Helys Event Horizon, regardless of class/talent. Every pair of two Godlike firearms is allowed, mirrored hand order included: all same-family and mixed-family pairings. Non-Godlike + Godlike firearm is not a two-Godlike bypass; ordinary Marine dual talents are separately staged, not implemented in the legacy pair override. Mixed-family pair with sniper disables zoom. A legal firearm + shield pair gets the hand exception if either is Godlike; class checks still apply to the non-Godlike item. Godlike gun with normal native shield, regular class-allowed gun with Godlike Horizon, and Godlike gun with Godlike Horizon are all allowed. No firearm/native melee dual pairing in legacy native HelysHandPair. Event Horizon retains Barbarian damage-bonus exception, not blanket immunity to native shield AC penalties.
- All 15 base firearm entries (5 each pistol/sniper/Gatling) are class Weapon, itemType Firearm, independently of Bow; their 30 unique variants inherit the same type via uniqueBaseItem mapping. Horizon is still class Armor/itemType Shield, including the Godlike variant. Legacy Godlike mapping uses actual unique identity (SuperRare), not any unique or enchanted item; two-handed Godlike guns gain one-hand equip location only through the targeted native override. Retain the distinct Firearm item type and AffixItemType flag (append safely without changing native serialized IDs), TSV parser/serializer, dedicated affix pool with legacy eligibility, save identification/powers and weapon-held lookup; no substitute Bow type. The original engine reused native ranged animation but not Bow affix pool. Both base game and Hellfire tables need the original firearm affix eligibility regression. Runtime player hand/clock, inv, items, save and ranged checks must use actual native identities and legal pairs. Preserve independent shot clocks for all pairs. Do not copy renderer.
- Native Helys 1.6-dev itemdat.h currently does not yet have Firearm enum. Thus catalog and policy recovery are verified, but native registration and execution are still M2–M4 (no claims of runtime equipment support). Portable firearm-catalog and original equip-policy tests pass before activation. No new build requested.
