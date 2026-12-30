# Pokračuj — Helys

## Aktuální pokračování — R2 před headless (2026-12-30)

**Maintainer: nejdřív dokončit nativní 64bit RPG a Infinite Bottle, pak teprve P0 headless.** Zdroj WIP [wip/rpg64-infinite-bottle](https://github.com/dryadelder-sudo/Helys/tree/wip/rpg64-infinite-bottle), immutable commit `519f7671b4982bc48570f99f0903c092f4bfda67`. [Přesný R2 checkpoint a další kroky](https://github.com/dryadelder-sudo/Helys/blob/519f7671b4982bc48570f99f0903c092f4bfda67/docs/RPG_RESOURCE_CHECKPOINT.md). R1 native CPU QA #2 skončil chybou duplicitního Firearm case, opravenou v R2. R2: osmička nativních 64bit HP/mana polí, odstranění narrow Bottle, HRP v2 save + HRS record, gauge, compact HUD, Lua callback; portable rules/save/firearm tests PASS. [Native CPU QA #3](https://github.com/dryadelder-sudo/Helys/actions/runs/52697097729) spuštěna nad přesným R2 commitem, stav při dispatchi IN PROGRESS, výsledek zatím neověřen. **Další krok:** načti výsledek tohoto run, na případné chybě oprav skutečný první compiler error, pokračuj zbývajícími damage/item/monster/attribute/armor/level a efekty Bottle, ověř nativní save/load. Neopakovat R1 či R2 přípravu. Bez headless, APK/EXE, Vulkan; MPQ v owner-only Drive (mpqs.zip), nezveřejňovat. Main zdroj beze změny.

**Aktualizace R2.1 / pořadí:** CPU QA #3 skončila chybou charpanel.cpp:113 (string + string_view); opraveno v WIP `a343c3016c0031afb9dcd1f14f6c56a6d2b0d2d6`, bez nové CI. Schválený [Overcharge design](https://github.com/dryadelder-sudo/Helys/blob/a343c3016c0031afb9dcd1f14f6c56a6d2b0d2d6/docs/OVERCHARGE_DESIGN.md) je odložený, není v runtime zdroji. Priorita zůstává dokončení nativního 64bit RPG a Infinite Bottle, pak headless; žádné odvádění práce k Overcharge. Při pokračování použít přesný nový WIP a [R2 checkpoint](https://github.com/dryadelder-sudo/Helys/blob/a343c3016c0031afb9dcd1f14f6c56a6d2b0d2d6/docs/RPG_RESOURCE_CHECKPOINT.md). Main source unchanged.

## R3 — item resources and Bottle equipment (2026-12-30)

WIP source `3682c363589eae281c42d851371a6cde3515cf51` — [R3 precise continuation](https://github.com/dryadelder-sudo/Helys/blob/3682c363589eae281c42d851371a6cde3515cf51/docs/RPG_ITEM_BOTTLE_CHECKPOINT.md). Signed int64 item HP, mana and all resistances; versioned 80-byte HIR1 item resource/affix record, stash v1, native explicit equipment siphon/regen and mapped unique fallback, single credit for each firearm splash target. All 11 local portable contracts PASS including UBSan rules/save; existing 2000 HP/mana gameplay cap preserved until separate balance approval. [Native CPU QA #4](https://github.com/dryadelder-sudo/Helys/actions/runs/52716955364) dispatched on exact source, job 163152888546, IN PROGRESS at verification. No actual runtime/save roundtrip yet. **Next:** remaining primary attributes, item damage/armor bonuses, monster stats, uint32 character level and corresponding combat/save arithmetic; Phase Through and penetration; address real compiler failures. Do not start Overcharge or headless until native RPG + Bottle complete. No APK/EXE, Vulkan, MPQ access, merge or accepted checkpoint.

## Nejdřív načíst

- [AGENTS.md](AGENTS.md) — závazný workflow, licence, podpis, checkpointy.
- [PROJECT_STATE.md](PROJECT_STATE.md) — aktuální zdrojový stav, skutečné testy, CI a zálohy.
- [ROADMAP.md](ROADMAP.md), [BUILD.md](BUILD.md), [DEVELOPMENT.md](DEVELOPMENT.md), [LICENSE.md](LICENSE.md) a [Android CI](ci/android/README.md).
- Zkontroluj skutečný main HEAD a poslední Actions evidence; nespouštěj build bez výslovného schválení.

## Trvalý vývojový postup

[AGENTS.md — Analyze once, integrate immediately](AGENTS.md#permanent-implementation-loop--analyze-once-integrate-immediately): analýza → příprava → cílené ověření → okamžitá nativní implementace/aktivace → test skutečného Helys (primárně CPU headless) → oprava a regresní test. Neopakovat platnou přípravu bez nové skutečnosti; neodkládat funkční základ kvůli budoucím funkcím nebo release gate. Platí pro každé nové implementační zadání. Výslovné zákazy implementace a buildů nadále platí.

## Aktuální vývojová priorita: P0 Headless CPU

[**docs/HEADLESS.md — Helys Headless Development Architecture**](docs/HEADLESS.md) je hlavní externí paměť pro vývojové nástroje: CPU-first, offscreen skutečný render, Lua/CLI, deterministické scénáře, Horizon jako první komplexní referenční test, diagnostika a cache, budoucí Vulkan, 3D backlog a ukládání výstupů.

**PLANNED:** zděděné Kayo offscreen/PPM, Lua a sweep skripty existují ve zdroji, ale nový Helys headless runtime a tick-exact QA neověřeny. Nejbližší budoucí krok po autorizaci: ověř potřebné nástroje, oprávněně dostupná data, izolované testovací postavy a existující `fp-tools/selftest/headless.sh`; proveď skutečný CPU smoke bez APK/EXE. P0 není tvrzení, že funkční mód je hotový; aktuální dostupnost viz PROJECT_STATE.

## Aktuální M4b — hratelný základ Marine

[HELYS_CONTENT_PORT.md – M4b](HELYS_CONTENT_PORT.md#m4b--playable-base-marine-2026-12-30): základní Marine odemčen ve zdroji pro single-player non-vanilla, Conventional Pistol + Buckler, 15 základních zbraní, stabilní packed save mapping a originální inventory/floor CLX. Bottle, 64bit RPG a headless nejsou aktivační podmínky. Host testy PASS; plná kompilace, nové APK a herní ověření tohoto commitu ještě neprovedeny. Běh Android #2 je starší. Tento stav nahrazuje starší poznámky o zavřené bráně níže.

## Stav a odkazy podle úkolu

- Helys je samostatný mód nad Kayo-b v1.2 / DevX 1.6-dev; stabilní DevX 1.5.5 jen pro srovnání. [INHERITED_MOD_AUDIT.md](INHERITED_MOD_AUDIT.md). Zachovat stávající geometrii, CPU renderer a native herní logiku. Žádný starý Engine renderer/bridge.
- Jediný ověřený [Android 0.0 run #1](https://github.com/dryadelder-sudo/Helys/actions/runs/52514620216) SUCCESS včetně LGPL relinku a trvalého podpisu. Správce potvrdil omezenou baseline funkčnost, touch-look a český název byly vadné; opravy ve zdroji, bez device QA. Windows sekundární, neověřené. Drive ověřený 0.0 a oddělený WIP a974a9a: přesné hashe/odkazy v PROJECT_STATE; nové WIP nezaměňovat za checkpoint.
- [HELYS_CONTENT_PORT.md](HELYS_CONTENT_PORT.md) — M0/M1, 201 původních assetů, třídní nabídka a staged katalog/pravidla. M2a: ID6 a Firearm symboly/parsing, společná aktivační brána a ochrana načtení/založení savů, start Conventional Pistol (20003) + Buckler (2) + Infinite Bottle (rezervace 20024). Host testy PASS; Marine stále neaktivní. Pokračovat M2–M4 (skutečný registry/class/save/gear/combat) s headless ověřováním.
- [FPS_COMBAT_PORT.md](FPS_COMBAT_PORT.md) — nativní ranged pohyb ve zdroji, staged dualwield, original class/Godlike matrix, samostatný Firearm typ a affixy čekají na nativní port. Sono beam (ne staré letící projektily), Conventional hitscan, Gravity otevřené. Phase Through **Town Portal 3+, DEX/MAG >50, Fastest Hit Recovery, 50ms Fastest Block, efektivní Block Chance 100 %, 10 rychlých bloků**; bez teleportu, časování a nativní kolize dopracovat. Horizon viz HEADLESS jako referenční scénář.
- [STAT_RANGE_AUDIT.md](STAT_RANGE_AUDIT.md) — platná rozhodnutí: 64bit RPG, adaptivní UI, nové savy správně (staré nemusí být kompatibilní), resist 200+ imunita, schválený reflect a penetrace, shield absorption, Infinite Bottle, regen mimo boj, steal z reálně odebraného HP do lahve. R0: 64bitové izolované pravidlo a host testy PASS; tři rychlosti bloku napojené ve zdroji, bez kompilace hry. Široké nativní staty, Bottle, boj, savy/UI, Phase Through stále čekají. Poslední potvrzená pravidla a otevřené parametry jsou v dokumentu, nikoliv staré návrhy.
- [VULKAN_SALVAGE_AUDIT.md](VULKAN_SALVAGE_AUDIT.md) a [Source/vulkan/README.md](Source/vulkan/README.md) — izolovaná infrastruktura se dvěma host testy, není propojena do game rendereru. P3 pouze po ověřeném funkčním CPU checkpointu a schválení. CPU zachovat.

## Pravidlo předání

Android hlavní, Windows sekundární v jediném repozitáři. Jeden schválený Android job Build + LGPL Relink + Sign, tentýž permanentní klíč, po dispatch odkaz a nepollovat. Dokumentuj ověřené výsledky, jasné statusy a další krok; nehádej. Neupravuj historické archivy ani neprováděj zbytečné licenční audity. Upgrade, not overload.


**Marine M3a WIP:** [HELYS_CONTENT_PORT.md – native wiring](HELYS_CONTENT_PORT.md#m3a--native-marine-wiring-2026-12-29). Native source hooks exist but remain gated; Linux native CPU compile VERIFIED; next: complete Bottle/combat and versioned wide saves, then verify actual scene and enable together. Do not redo catalog or legacy renderer audit. No release build.


**M4a combat WIP:** [native firearm execution](FPS_COMBAT_PORT.md#native-firearm-execution-and-dual-input-2026-12-29). Do not reimplement recovered clocks, control routing, KAYO aim or pairing. Linux CPU QA [GREEN](https://github.com/dryadelder-sudo/Helys/actions/runs/52617275762) for 1bce173 (native contracts and entire CPU compilation). Next: native equipment/save/Bottle/beam and advanced unique effect integration, actual scene/device tests. No release build or accepted checkpoint.

## R4 — 64bit combat/stat source candidate (2026-12-30)

**LATEST continuation, supersedes R3:** WIP branch `wip/rpg64-infinite-bottle`, exact SHA `f8674bcf83d983b61618a03c5b9fd2414c6594e2`, [R4 source/next steps](https://github.com/dryadelder-sudo/Helys/blob/f8674bcf83d983b61618a03c5b9fd2414c6594e2/docs/RPG_WIDE_CHECKPOINT.md). R3 [native QA #4](https://github.com/dryadelder-sudo/Helys/actions/runs/52716955364) SUCCESS (complete native CPU compile and contracts). R4 changed 31 files, primary/player/item/monster combat stats, projectile damage and versioned save transport; all 11 local contracts PASS with UBSan for the RPG tests. [Native CPU QA #5](https://github.com/dryadelder-sudo/Helys/actions/runs/52720031424) dispatched on exact R4 SHA, job 163163221850, in progress when recorded. **First next action: read #5 result; fix actual compile errors, then finish native spell/penetration/leech/unique and Phase Through integration, not a new audit.** Current save compatibility and runtime not validated; legacy network unchanged, previous balance caps retained. Not finished, no merge. No Overcharge, Vulkan, MPQ access, headless or APK/EXE release.


## R5 — Phase Through, penetration, spell width and firearm uniques (2026-12-30)

**LATEST continuation, supersedes R4:** source branch `wip/rpg64-infinite-bottle`, exact SHA `cb5e7732e7d4ae8d8401bd45f49c499dc2792cef`, [R5 implementation and next steps](https://github.com/dryadelder-sudo/Helys/blob/cb5e7732e7d4ae8d8401bd45f49c499dc2792cef/docs/RPG_PHASE_PENETRATION_CHECKPOINT.md). R4 QA #5 failed native compile on malformed unique-monster HP expression; fixed in R5. R5 adds native Phase Through hooks (250 ms block window / 1 s duration provisional), item and monster penetration, explicit eligible spell siphon, wide item/spell arithmetic, HIR3 item saves + stash v3, 30 registered firearm uniques. All 11 local contracts PASS (including UBSan rules/save). R5 [native CPU QA #6](https://github.com/dryadelder-sudo/Helys/actions/runs/52721674282), job 163168760932, confirmed IN PROGRESS on exact R5 SHA. Compile gathers independent errors in one pass. **First next action:** read #6 logs and fix actual errors; finish native defensive/resonance/Horizon unique effects, gameplay and actual save roundtrip verification. Do not redo analysis or claim 100% complete. Provisional phase timing, siphon eligibility and staged unique roll still require gameplay validation. No main source merge, Vulkan, Overcharge, MPQ access, headless or APK/EXE release.
