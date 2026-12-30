# Current HELYS state — 2026-12-29

Baseline: Kayo-b v1.2 source `dff4f0c735e0af02a150afdf913ea5605876a7b7`; supplied ZIP SHA-256 `a70e79d7746688131bedb5e8caa1ee510738ddda2ec7804b52436514db845b58`. Imported authorized assets including all seven original FP binaries and independently licensed SevBox BTSX sky; removed external Daggerfall weapon loader and setup. No Vulkan integration or old-engine gameplay changes yet. Parent import commit `3bf6984c1e7ed6b788213cc0d94a50e4ffd59189`. First candidate version 0.0: exact source is the commit containing this record; run metadata identifies immutable build SHA. Signing environment/secret names provisioned; actual key compatibility must be verified by CI. Host preflight: three synthetic APK contract tests passed; all seven FP SHA-256 checks passed; public certificate digest matched; Python syntax, shell syntax and Android dry-run passed. Full native/Java test suites cannot run locally without the required Android/CMake/JDK compiler setup and external game fixtures; existing tests are not disabled. No signed APK, native compile, independent relink or handset verification yet. Drive writes paused; not a verified checkpoint.

Dispatch confirmed: [Android run #1](https://github.com/dryadelder-sudo/Helys/actions/runs/52514620216), manually requested on main 2026-12-29, source `11f2eec8b760fdf1ef3730cbf12a456b818f3888`, initially queued. Version 0.0, versionCode 1001. No polling and no further dispatch. On maintainer request inspect first CI failure or verify APK/recipient kit and deliver signed standalone APK. Compare device functionality against existing v1.2 before Vulkan. Windows remains unbuilt.

## CI result — HELYS 0.0

Run #1 [52514620216](https://github.com/dryadelder-sudo/Helys/actions/runs/52514620216), source `11f2eec8b760fdf1ef3730cbf12a456b818f3888`, job `162468621180`: completed SUCCESS. Native ARM64 compilation, source/notices, independent LGPL relink (both library markers verified), permanent signer and unchanged payload/alignment verified in job log. Package `org.dryadelder.helys`, version 0.0/code 1001. APK artifact `18141433825` (archive SHA256 `ab1e7c87377b78bfa14a3a286a274c961b5076a58bb7c797cbf619cc0b36c8e1`), recipient kit `18142247165` (archive SHA256 `621c9d609637ccc29096c6040a976b9c2717fa1a6d14a77afa5b6e0492149e8a`). These are CI artifact archive hashes, not independently verified standalone APK bytes. Node 20/action deprecation warnings nonblocking; update pinned actions in next authorized build, not a standalone rebuild. No real handset or update test yet, no accepted checkpoint; Drive pause remains. Historical next action at CI completion: maintainer tests APK against v1.2 baseline. Superseded by current functionality-first priority below.

## Maintainer device feedback — 2026-12-29

Maintainer reports 0.0 runs and looks/functionally behaves like installed v1.2 in tested use, and Android package ID is distinct and correct. Visible launcher/installer name wrongly displayed DevilutionX on Czech device: localized app_name overrides default Helys. Remove all 21 locale overrides, use single default Helys; debug label Helys (Dev). Add host brand regression tests; all five Android CI contract tests passed locally after the change. No package ID, certificate, save paths, icon or gameplay changes. No new build requested; fix awaits next authorized build/device update test. Maintainer mentions an existing upstream Android bug; nature not yet specified. Drive pause remains.

## Current priority and Android look defect — 2026-12-29

Maintainer confirms joystick moves but cannot rotate the FPS camera, inherited from upstream v1.2. Source inspection: native touch handler routes free touches to cursor/panel interaction; simulated touch mouse events are filtered in FetchMessage_Real; FPS HandleEvent only accumulates mouse relative motion, while FINGERMOTION never reaches it. Add independent normalized, single-contact camera look after virtual gamepad refusal, before cursor/panel processing; keep HUD and joystick ownership unchanged. Consume camera events before game controller dispatch; reset/suspend camera gesture on deactivation, focus loss or modal/map/ISO. Portable C++ touch gesture test (horizontal/vertical deltas, concurrent joystick contact, lift, HUD, UI suspension, focus reset) and all six Android CI contract tests PASS; seven FP asset SHA-256 checks PASS. Full native compile and handset test pending. No new build requested. Maintainer explicitly prioritizes functional mod first using existing rendering; Vulkan deferred until playable checkpoint. Current 0.0 APK unchanged; next authorized candidate contains Android label and camera fixes. Drive writes remain paused.

## Source audit and backup resumption — 2026-12-29

Maintainer confirms stable DevilutionX reference 1.5; latest official stable 1.5 patch verified as 1.5.5 (`7223eeac9e8274fbf665b4de86fda26d3b22c52f`). Kayo-b 1.2 and HELYS use 1.6.0-dev engine snapshot, no merge/downgrade. See [INHERITED_MOD_AUDIT.md](INHERITED_MOD_AUDIT.md) for exact tree comparison, inherited modules and mod API/data paths, renderer/control contracts, full evaluation of 0.0 vs WIP and QA roadmap. Downloaded original CI archives, verified archive and APK SHA256, all seven packaged FP assets, certificate and 1543/1543 exact Git source blobs. Pre-audit WIP 1547/1547 exact. Maintainer explicitly resumes owner-only Drive backups: user-verified baseline 0.0 (known limitations) and WIP separate, no new build. Backup verification/receipts will be recorded once available.

## Verified Drive recovery receipt — 2026-12-29

- 0.0 baseline [owner-only folder](https://drive.google.com/drive/folders/1BaluTPGcYhi29hdW0GF6NTLx7ZdyhgqX), exact source `11f2eec8b760fdf1ef3730cbf12a456b818f3888`, run #1, standalone signed APK SHA256 `4ef7f94014e609f7dd369a09c43d343f0b186f32d0eb464ee0cc02c7a70e25eb`, LGPL source-kit ZIP SHA256 `621c9d609637ccc29096c6040a976b9c2717fa1a6d14a77afa5b6e0492149e8a`, full history bundle SHA256 `39fe45311a219303cd20f1aa2e9f669ed3a3bfe25a28243aca89981aeaab6c3e`, exact Git-tree manifest and checksum list. User confirmed baseline behavior; known two Android bugs remain; complete handset QA pending.
- WIP [owner-only folder](https://drive.google.com/drive/folders/1oUNc1I5Pnv2-CtbG0881_M9Hjln6HpBm), exact audit main `a974a9a4af31545257844138bb3636808b113c40`, archive SHA256 `eccec5193517f54c2b0f5cd1962854ea9bc6a623524898f0d476e7f2ac32fa55` (35,349,326 bytes). Contains exact 1548-file source, full 10-commit Git history and audit, no APK. Restored source against Git blob manifest, restored both bundles in fresh clones and `git fsck --full` passed. All eight uploaded Drive files have matching SHA256/MD5 and exactly one owner permission; folders private. Signing recovery remains separately stored. Complete historic baseline and WIP preserved; this receipt-only commit is not a new source checkpoint or CI pin. No new build.

## Legacy Vulkan preparation — 2026-12-29

Read-only source/interface audit of archived Android `33bbba1d7406d0711524e200b9f7a58177716614` and Windows `bde27f9d1f3500268f6afc95a91d771c8e37cad1` (Windows packaging uses pinned base/overlay, not a separate renderer). See [VULKAN_SALVAGE_AUDIT.md](VULKAN_SALVAGE_AUDIT.md) for reuse inventory, dependencies, exact Kayo seam, candidate extraction and validation gates. Legacy backend is graphics-shader/SceneFrame based; Kayo raycast GPU port requires new work. No legacy world, Clay or bridge. No runtime source, asset, CI, version, signing or checkpoint change. No compilation or device test; functionality-first remains current priority.

## Vulkan infrastructure salvage — 2026-12-29

Maintainer authorized isolated extraction. Added `Source/vulkan/` with loader, device dispatch/context, Android/Win32 swapchain candidate, memory selection/allocation/upload, dirty range and timestamp helpers, direct presentation/alpha contracts; source attribution retained. Two explicit C++17 host tests passed with strict warnings and UBSan (loader symbol present; SDK fake memory dispatch). Linux syntax and Android swapchain syntax checked using temporary official Vulkan-Headers v1.1.130 plus native-window declaration stub; SDK headers not committed. No real GPU device, NDK/Win32 compilation or game run. No active renderer integration, shader/material/pipeline cache import, CMake, workflow, game, assets, version, package ID or signing changes. No build dispatch. Existing 0.0/WIP archives untouched; this staged extraction is not a verified game checkpoint. See `Source/vulkan/README.md` and `VULKAN_SALVAGE_AUDIT.md`.

## Original content migration M0 — 2026-12-29

Maintainer recalled the grouped class selector, now adapted into HELYS new-character flow (Diablo 0–2, Hellfire 3–5, Helys 6). Helys group visible but no Marine creation until full assets/data/save/combat activation; Hellfire mode and existing hidden-class availability gates preserved. Recovered original standalone policies and 14 staged TSVs from verified historical source `4ba8a81d52df9dc96640c352087b10c37b67ef72` without importing legacy engine/renderer or active asset tables. Nine strict C++17 host contracts PASS. GCC sanitizer constexpr issue in original registry tests; non-sanitized suite passed. No native compile, no real device UI verification, no new Android/Windows build, no accepted checkpoint. See HELYS_CONTENT_PORT.md and Source/two_fronts/NOTICE.md. Next: verify current native class and item bindings and original art availability, then enable complete Marine class only when safe.

## Original content migration M1 — 2026-12-29

Restored 201 original assets (4,688,946 bytes) from 0.9.20 source 4ba8a81; all source/destination Git blob hashes identical, complete CMake package inventory and asset manifest. Retained model and audio notices/licenses. Recovered independent Marine motion/scale, palette helpers and diagnostic source; original native mapping header reference and pure native-binding plan. Current data counts checked: 168 base items, 90/110 native uniques, six classes. Original 24 base/42 unique mappings fit current capacities; custom flags and full/packed save and combat hooks still need native integration. Three additional strict C++17 tests and Python native-capacity test PASS; full asset-file test supplied for native checkout, remotely verified exact Git blobs. No native class activation, full native/NDK compilation, device validation, renderer or Vulkan changes, new APK/EXE or accepted checkpoint. See HELYS_CONTENT_PORT.md M1; next M2 native registry/save/equip mapping.

## FPS combat parity follow-up — 2026-12-29

KAYO source ranged movement gate restored for local dungeon FPS native bow attacks, preserving native attack animation/target and current camera/occupancy/collision. Staged Marine dual talent thresholds and same-family trigger intent; no native dual-gun activation. New host test and recovered independent firearm clock test PASS; full native compile, Android/Windows device QA and new build not performed. See FPS_COMBAT_PORT.md. Continue M2–M4 native registry/save/equipment/combat, not Vulkan; verified 0.0 checkpoint unchanged.

## Original equipment matrix reverified — 2026-12-29

Compared original archived c2629aa policy and native hand/item hooks against current HELYS. Pure equip policy unchanged byte-for-byte; all seven classes' ordinary/Tamed restrictions, all Godlike dual-gun pairs, Godlike Horizon exception, mixed-family sniper zoom guard and Barbarian exception preserved. Catalog 15 Firearm bases / 30 unique variants, Horizon remains Shield. New portable staged catalog test plus original equip matrix test PASS. Native Firearm enum/affix/parser/registry and native hand integration still M2–M4; no native compile, device QA, builder dispatch, Vulkan changes or accepted checkpoint. See FPS_COMBAT_PORT.md equipment parity.

## Sono beam direction — 2026-12-29

Maintainer deferred Sono projectiles in favor of a future beam ray generator. Recorded design direction only; native firearm work remains first. Conventional/native ranged mechanics unchanged, Gravity details pending. No runtime source, GPU, build or checkpoint changes.

## Stat range audit — 2026-12-29

Read current source: resistance 75 (signed 8-bit), HP/mana 2,000 (fixed-point), derived attributes 750, packed base/points uint8, 50 levels configured, XP uint32, item affix resource overflow risks. See STAT_RANGE_AUDIT.md for boundaries, save compatibility and proposed migration. No target caps approved, no runtime changes/build/native verification.

Maintainer confirmed future elemental immunity at raw resistance >=200%, evaluated before penetration: ordinary resistance can be penetrated, true immunity cannot. Recorded in STAT_RANGE_AUDIT.md; remaining mitigation details pending, runtime unchanged.

Maintainer approved wide 64-bit RPG stat architecture (uint64 XP, uint32 character level), adaptive compact formatting with precise detail views, and dropping legacy save compatibility while requiring correct new-format save/load. STAT_RANGE_AUDIT.md updated; implementation and build pending.

Maintainer approved separate shield-block overflow: >100% raw block provides physical blocked-damage restoration (HP first, then mana) or elemental reflection; actual block chance stays <=100%, elemental resistance/immunity unchanged. STAT_RANGE_AUDIT.md updated; runtime pending.

Correction superseding earlier shield reflect draft: no shield + elemental resistance >200% reflects; >=200% is immune. Shield equipped + valid block above 100%: physical overflow heals HP, elemental overflow restores mana, no reflection from this mechanic. Restoration routing clarified: physical HP first then mana; elemental mana first then HP. Exact reflect scaling remains open. STAT_RANGE_AUDIT.md updated, runtime unchanged.

New Infinite Bottle item concept: surplus after both HP and mana full goes into stored reserve; manual use fills exact deficits only. See STAT_RANGE_AUDIT.md; acquisition and insufficient reserve priority pending. No runtime/build.

Approved Infinite Bottle starter item (one slot), auto-deposit purchased restorative potions, Full Healing/Mana cap 10,000 each, Full Rejuvenation cap 20,000 (independent HP/mana caps). No artificial cap on combat overflow besides technical storage. STAT_RANGE_AUDIT.md updated; runtime pending.

Passive regen retained; Infinite Bottle passive-only generation threshold = maxHP*HPRegen% + maxMana*ManaRegen%, each divided by 100. Combat/purchase deposits independent; no deletion above threshold. Base regen rate pending. Documentation only.

Approved 1% base HP/mana regen per second plus class-specific VIT/MAG coefficients, multiplied by equipment bonuses. Passive regen and its bottle overflow disabled in combat; separate recovery mechanics unchanged. Combat-exit grace and precise reserve rating mapping pending. STAT_RANGE_AUDIT.md updated, no build.

Approved Life Steal/Mana Steal routing directly to Infinite Bottle reserve rather than instant HP/mana healing. Manual use required; battle-generated reserve may exceed passive threshold. Shield/regen independent. Documentation only.

Approved uncapped steal percentage applied to actual target HP loss after mitigation, excluding overkill; 150% of 4 HP actually lost is 6 energy even if hit damage is 400. Bottle only. Documentation, no runtime/build.

Approved shieldless elemental reflection = max(0, raw resistance - 200 - penetration) percent of incoming eligible damage; uncapped reflect multiplier, penetration cannot negate immunity. Shield block recovery unchanged. Documentation only.

Emergency Phase Shift concept approved for 2D/ISO anti-blocklock: 10 rapid blocks with learned Teleport >=3 and DEX/MAG >50, safe local tile then return stairs, previous floor or opposite safe corner fallback; no forward stairs/new area. Timing/implementation pending. See FPS_COMBAT_PORT.md; no runtime/build.

Emergency Phase Shift clarification: the far/opposite-corner fallback is restricted to safe tiles the player has personally traversed before on the current floor, not merely revealed or unknown map areas. Design only.

Phase Through escape clarified by maintainer: move through monsters but remain vulnerable, cannot attack while phased, keep static collisions. Duration and relation to existing teleport fallback pending. Documented only, no runtime/build.

Maintainer cancelled emergency teleport entirely. Phase Through only: interpreted gate Fastest Hit Recovery + Fastest Block + >=100% Block Chance; vulnerable, able to block, cannot attack; block overflow deposits directly to bottle while active. Exact prerequisite interpretation/duration/trigger timing pending. No runtime/build.

## Current development architecture — headless CPU-first (2026-12-29)

**PLANNED**: [docs/HEADLESS.md](docs/HEADLESS.md) canonical P0–P3 and backlog. Source inspected at `df423c4a4b9406787bfa08ced2e90c10242e09a9`. Existing Kayo DEBUG autotest/offscreen SDL script and PPM capture, Lua seed/camera/map/toggle/interaction tools and sweep scripts source-verified; no execution test, exact simulation ticks/full PNG/3D ISO/Horizon scenario not yet validated. Existing HeadlessMode is unit/no-UI flag, not capture route. Workshop read-only preflight Linux x86_64 has g++, Python/Pillow/FFmpeg; CMake/Ninja/cache/Vulkan utilities and SDL/Lua pkg-config not found, no candidate binary/game MPQ in limited search. P0 run BLOCKED until toolchain, authorized data and isolated fixture verified; Linux QA runner alternative planned, no workflow changes. Existing signed Android run #1 only, SUCCESS, source 11f2eec; 0.0 and WIP Drive archive previously verified, unchanged. No source, asset, version, renderer, save, signing, build, archive or checkpoint modification in this documentation commit. Next authorized step: prerequisite verification and inherited offscreen smoke; no release dispatch. Historical statuses remain evidence, HEADLESS and current rules supersede stale priorities.

## RPG mechanics R0 — 2026-12-29

Base source: 3dd7898039c8d6d7ccb429ead8aab4a5be64de9e. Maintainer requested implementing approved stats/mechanics; Town Portal rank 3 (not Teleport) is the Phase Through prerequisite. [STAT_RANGE_AUDIT.md](STAT_RANGE_AUDIT.md) is canonical. New portable rules plus standalone host C++20/UBSan regression passed (100,000 independent full-width arithmetic oracle comparisons included). Native block enchant and speed path updated in source; full game compilation/device testing not performed. No live widened RPG, new bottle, passive regen, actual leech/resistance/overflow/Phase Through, native saves or adaptive UI yet; those require native integration and headless QA. No release build dispatch, no accepted checkpoint or Drive replacement. Next: headless preflight, versioned wide stat/save path and coherent native rule bindings. Drive quota UI verified 2026-12-29: 10.2 GB free of 15 GB; proposed 5 GB budget feasible. Existing baseline and WIP preserved.

## Marine M2a — 2026-12-29

Base 6cf144ae95917ef8f7f34f8f65c7b503ad737e34. Corrected stale starter: Conventional Pistol (mapping 20003), native Buckler (2), new reserved Infinite Bottle (20024). Native class ID6 and Firearm item/affix symbols and parser routes introduced; no active class/item registry rows loaded. Central readiness and native hero/create/full-save/network guards prevent unsupported class alias or overwrite. Strict host tests PASS: two_fronts_sono_laser_test, two_fronts_native_binding_plan_test, two_fronts_class_menu_test. Real native compile/QA pending. Marine not yet playable; remaining M2/M3/M4 gates and P0 headless remain in HELYS_CONTENT_PORT.md. No Android/Windows release build or Drive checkpoint change.


Marine M3a: gated native class/innate/progression/motion and starter pistol/buckler source wiring now exists; see [HELYS_CONTENT_PORT.md](HELYS_CONTENT_PORT.md). **Not playable yet**: gate remains closed pending Bottle, combat, wide saves and native/headless QA. No release build.


**Combat M4a (2026-12-29):** native gun and dual-hand source wired above KAYO, including CPU projection sniper zoom, input ownership and sound. Four portable combat/regression tests PASS; Linux native compilation subsequently VERIFIED (QA #1); in-game QA not yet run. Marine readiness remains closed, no build/checkpoint. See FPS_COMBAT_PORT.md for exact controls and remaining advanced mechanics.

Linux CPU QA #1 manually dispatched: https://github.com/dryadelder-sudo/Helys/actions/runs/52617275762 — exact source 1bce1739b0f4f7a120a9543221c4076708bb7860, branch main, native-cpu job 162822451289, completed SUCCESS (verified 2026-12-30): all steps green, including native contracts, CPU configuration and full native CPU compilation. This is development compilation/contract verification, not an APK/EXE release or accepted checkpoint. No automatic retries or monitoring.

Android ARM64 QA candidate #2 (2026-12-30), manually authorized by maintainer: https://github.com/dryadelder-sudo/Helys/actions/runs/52672439619 — exact source e4b0325702d9710a5434e741dd73bae8c52a1279, branch main, single Build + LGPL Relink + Sign job 163006701292, IN PROGRESS at dispatch verification. Expected Helys.apk, versionName 0.0, versionCode 1002, same application ID org.dryadelder.helys and existing signing certificate. Preflight confirmed the seven inherited FP binary assets, checksum manifest and signing public certificate unchanged from baseline. Linux native QA #1 already passed; Marine readiness remains closed, new firearms not playable; device testing pending. Regression candidate only, not a verified or accepted checkpoint. No Windows, Vulkan, Drive change, automatic retry or polling.

## M4b — playable base Marine (2026-12-30)
Maintainer explicitly requested the base Marine become playable now, without waiting for the new Bottle, wide RPG or headless QA. The native source-stage gate now exposes the class in non-vanilla single-player (Diablo or Hellfire); release readiness remains false. Fifteen original base firearm rows are registered at stable IDs 20000–20014, starter Conventional Pistol 20003 + native Buckler 2. Bottle remains reserved, absent, and no longer blocks creation. Original firearm inventory and floor CLX assets wired to cursor, half-size/stash display, drop animation and sound tables. Packed hero items now use stable firearm mappings, not remapped native table indices; existing full-game item mapping is retained. Multiplayer, spawn and vanilla cannot use these items/class. Six strict portable C++17 contracts PASS (class menu, native binding, equip, dual fire, trace, native firearms). Added native packed item roundtrip test for all 15 mappings in Diablo and Hellfire with authorized data; not run in Workshop. No new Android release dispatch. Full native compile and real gameplay/save roundtrip/headless still need verification on this revision. Future unique powers, Horizon, Bottle, wide stats, full 3D equipment and beam visuals remain separate work; do not gate base development activation on them. Current Android #2 predates this change.

## Permanent implementation workflow — 2026-12-30
Maintainer approved analyze-once, prepare/test, immediately integrate in the same authorized implementation pass, then verify the actual changed game via CPU headless where possible, fix and regress. Canonical rule in AGENTS.md; DEVELOPMENT, HEADLESS and continuation cross-link it. Unchanged evidence must be reused, not repeated; unrelated future features and release gates must not block base development playability. Current implementation pin M4b `e6f9b3fc10bcc7d5c675b2cfdfa5e98eae6bd183`; this is documentation only, no runtime, build or checkpoint changes.


## R1 checkpoint — 2026-12-30 (source WIP, no release)

Maintainer required full native 64-bit RPG and Infinite Bottle before CPU headless. Candidate source commit `17638cea33e1b0fc760e5d840e25043bb70a7531` on branch `wip/rpg64-infinite-bottle`; [exact evidence and continuation](https://github.com/dryadelder-sudo/Helys/blob/17638cea33e1b0fc760e5d840e25043bb70a7531/docs/RPG_NATIVE_CHECKPOINT.md). Native source partial integration, portable RPG and save/XP tests PASS; CMake configuration blocked and native compile not verified. Do not mark complete or run headless. Main playable baseline unchanged, no release or Drive backup replacement.


## R2 checkpoint — 2026-12-30 (source WIP, no release)

Candidate `519f7671b4982bc48570f99f0903c092f4bfda67` on WIP branch. [Exact continuation](https://github.com/dryadelder-sudo/Helys/blob/519f7671b4982bc48570f99f0903c092f4bfda67/docs/RPG_RESOURCE_CHECKPOINT.md). R1 QA #2 failed during native compilation on duplicate ItemType::Firearm case despite passing configuration and contract tests; corrected in R2. Eight native int64 HP/mana fields, wide recovery/potion cost, versioned resource record, signed gauge, compact flask HUD and widened Lua callbacks are in source. Portable resource codec, rules and firearm contract tests PASS. New [native CPU QA #3](https://github.com/dryadelder-sudo/Helys/actions/runs/52697097729) dispatched on exact R2 commit, IN PROGRESS at verification (job 163087416938); no native executable or actual save/load claimed. Old gameplay cap preserved; remaining damage, stats, level, item/monster storage and advanced Bottle effects unfinished. Main source unchanged. No headless, release, MPQ access, or Drive backup replacement.


## R2.1 — compiler correction and deferred design

**Aktualizace R2.1 / pořadí:** CPU QA #3 skončila chybou charpanel.cpp:113 (string + string_view); opraveno v WIP `a343c3016c0031afb9dcd1f14f6c56a6d2b0d2d6`, bez nové CI. Schválený [Overcharge design](https://github.com/dryadelder-sudo/Helys/blob/a343c3016c0031afb9dcd1f14f6c56a6d2b0d2d6/docs/OVERCHARGE_DESIGN.md) je odložený, není v runtime zdroji. Priorita zůstává dokončení nativního 64bit RPG a Infinite Bottle, pak headless; žádné odvádění práce k Overcharge. Při pokračování použít přesný nový WIP a [R2 checkpoint](https://github.com/dryadelder-sudo/Helys/blob/a343c3016c0031afb9dcd1f14f6c56a6d2b0d2d6/docs/RPG_RESOURCE_CHECKPOINT.md). Main source unchanged.
