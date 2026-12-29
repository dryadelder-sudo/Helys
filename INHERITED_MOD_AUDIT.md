# HELYS — inherited mode audit and baseline contract (2026-12-29)

## Identity / versioning

- Stable reference, not a merge target: [DevilutionX 1.5.5](https://github.com/diasurgical/devilutionX/tree/1.5.5), commit `7223eeac9e8274fbf665b4de86fda26d3b22c52f` (latest 1.5 patch in the official release list checked on 2026-12-29). `VERSION` is 1.5.5.
- Active source family: supplied [Kayo-b 1.2](https://github.com/Kayo-b/DevilutionX1p/tree/1.2) snapshot `dff4f0c735e0af02a150afdf913ea5605876a7b7`; its `VERSION` is `1.6.0-dev`, not DevilutionX stable 1.5. Kayo release number and upstream engine number are distinct. HELYS follows this frozen snapshot, not Kayo master, with its own mod versioning. The exact upstream development ancestor has not been established; differences vs 1.5.5 cannot all be attributed to Kayo.
- Verified baseline HELYS 0.0, code 1001: commit `11f2eec8b760fdf1ef3730cbf12a456b818f3888`, [run #1](https://github.com/dryadelder-sudo/Helys/actions/runs/52514620216), job `162468621180`; signed `org.dryadelder.helys`. Maintainer reports installed and functionally like Kayo 1.2 for tested play, including inherited no-touch-rotation problem, joystick works. Not a complete QA pass.
- WIP source before this audit `ef94aaf16b9ce92e9513709dc146cfddd0154194`: launcher-name and touch-look fixes. No new APK or native CI result. Android primary, Windows secondary. Vulkan future only after functional mod; no new renderer, merge or build in this audit.

## Exact tree comparison

Compared recursive Git trees by path and blob SHA (regular files and symlinks; no directories). Stable 1.5.5: 1,100 files. Kayo 1.2: 1,576. HELYS 0.0: 1,543. WIP before audit: 1,547.

| Pair | Identical blob | New path | Removed path | Same path, different blob |
| --- | ---: | ---: | ---: | ---: |
| 1.5.5 → Kayo 1.2 | 382 | 651 | 175 | 543 |
| Kayo 1.2 → HELYS 0.0 | 706 | 25 | 58 | 812 |
| HELYS 0.0 → pre-audit WIP | 1,511 | 4 | 0 | 32 |

Second comparison checked the actual supplied ZIP and corresponding CI source archive, including symlink targets instead of dereferenced contents. Of the 812 differing blobs, 797 differ only by CRLF/LF line endings; only **15** existing files have content differences: .gitignore; Packaging/fp/{linux/README.txt,release-notes.md,windows/README.txt,windows/install.ps1}; README.md; Source/CMakeLists.txt; Source/fp/fp_view.cpp; Source/lua/modules/dev/fp.cpp; android-project/app/build.gradle; android-project/app/src/main/res/values/strings.xml; fp-tools/{README.md,run.sh,selftest/headless.sh}; install.sh. New files are HELYS docs, CI, licensing, public cert and wrapper. Removed paths are historical upstream CI workflows, two Daggerfall-loader source files, unsupported protected audio/level fixtures and a temporary signing key. All seven FP binaries byte-exact to supplied v1.2 and packaged APK. No changes to native level-generation, combat, AI, save, player/item or world geometry logic in 0.0. WIP changes are docs, localized Android labels, touch event routing, and portable gesture contract tests; no content/gameplay system migration.

1.5.5 vs Kayo is a broad version and fork comparison, not a causal diff: 214 added Source paths, 359 modified Source paths, 27 removed Source paths. Line-ending changes may affect raw blob counts. Do not copy entire stable files on top of current source. Use targeted, tested fixes after identifying the same code contract.

| Subsystem (file count) | stable 1.5.5 | Kayo 1.2 | HELYS WIP |
| --- | ---: | ---: | ---: |
| Source/fp | 0 | 29 | 28 |
| Source/lua | 0 | 61 | 61 |
| Source/mods | 0 | 2 | 2 |
| Source/data | 0 | 9 | 9 |
| assets/txtdata | 0 | 51 | 51 |
| assets/lua | 0 | 7 | 7 |
| mods | 0 | 25 | 25 |
| Source/qol | 14 | 16 | 16 |
| Source/controls/touch | 6 | 6 | 6 |
| test | 118 | 184 | 164 |

File counts are not feature or test-pass counts. Stable 1.5.5 lacks these specific data/Lua/mod directories; do not assume it has no related functionality elsewhere. Stable Android Gradle uses SDK/target 36, NDK 28.0.13004108, 4 ABIs; HELYS currently uses SDK/target 35, NDK 29.0.14206865, ARM64 only, app version independent. Do not change working toolchain merely to match stable. Both upstream Android CMake platform configs explicitly turn off native desktop-style BUILD_TESTING; inherited configuration, not a newly disabled test. HELYS CI runs its own portable regression checks; broader native suites/fixtures remain unverified.

## Engine / renderer inventory (code presence, not full runtime proof)

- Native world remains authoritative: `Source/levels/` generates and loads tiles, `player.cpp`, `monster.cpp`, `items.cpp`, `objects.cpp`, `missiles.cpp`, `quests.cpp`, `lighting.cpp`, `loadsave.cpp` retain native simulation and save semantics. FPS camera is an alternate presentation and control path tied to live world; neither imported Clay nor previous HELYS geometry exists. Keep one world, not a second map simulation.
- `Source/engine/render/scrollrt.cpp` branches to `fp::DrawFirstPersonView` when active, otherwise existing isometric renderer. Kayo provides FPS and native 2D ISO, not a separately verified 3D ISO camera. F4/pad binding and `startInFirstPerson` option exist. Native HUD panels remain.
- `Source/fp/fp_view.cpp` executes CPU indexed software passes: floor/ceiling + wall raycasting, alternate clean/hell paths, rasterized town buildings/structures, window glow, sky/fog, depth-tested entities/billboards, crosshair; projection and ray intersections shared with picking via `fp_raycast`, `fp_pick`. `FP_PHASE_TIMES` existing phase logs; no Vulkan-owned passes. Palette and lighting lookup refresh depend on native game lighting. `fp_controls` free position in tile units, collision radius, native tile transition, facing, click-to-walk takeover; yaw/pitch and right stick/mouse/keyboard. Preserve native interactions and collision; avoid adding graphics changes to input repair.
- Existing level-specific rendering: `fp_dungeon`, `fp_catacombs`, `fp_hell`, `fp_doors`, `fp_buildings`, `fp_textures`, `fp_world`, `fp_sky`. Town preprocessing background build and world object/entity sprite collection. It is not generic GPU mesh renderer; retain per-level specialized paths and geometry while functionality is stabilized. Actual exact dungeon layouts, stairs, doors, occlusion/light, cave/crypt/hive/hell QA still pending. No new level or art recreation is authorized by this audit.
- Seven `assets/fp` binaries: houses/housemesh/landmarks (town), dungeonkit/dungeontex (dungeon structures and materials), sky/hellsky (environment). Existing CMake inventory and source hashes; actual APK entries checked matching. Preserve existing credits and approved licenses. `fp-tools/export` original conversion scripts, `fp-tools/selftest` debug headless level/town sweeps, `fp_autotest` scripted debug runs; require local tooling and owned game data. Do not run these by consuming new Android CI builds; no commercial original game archives in HELYS backup.
- `Source/fp/fp_world` and `fp_view` render world actors/items as sprites and billboards, not actual animated meshes; native PC movement/camera sync and gameplay. External Daggerfall first-person weapon renderer intentionally removed. No original HELYS weapons, marine, Horizon, new armor, trysky, DEV item picker or 3D actor assets have been migrated. These are future original mod content, staged after playability.

## Mod layer (important opportunity compared with stable)

Engine snapshot already has data-driven TSV (`assets/txtdata`, `Source/data`, `Source/tables`) for classes/attributes/combat/start loadout/sprites/anims/sounds, items and unique/affix tables, spells, missiles and sprites, monsters, quests and towners. Native loaders include `LoadClassDatFromFile`, `LoadItemDatFromFile`, `LoadUniqueItemDatFromFile`, `LoadMonsterData`, `LoadSpellData`, `LoadMissileData`. Existing class/unique numeric limits and save mappings must be inspected before adding IDs; no claims of unlimited classes or mod compatibility. Lua modules (`Source/lua`, `assets/lua`), manifest and identity code (`Source/mods/mod_identity`, `Source/options`), Hellfire reference `mods/hf/manifest.ini`, `mods/hf/lua/mods/hf/init.lua` and `CMake/Mods.cmake` are the natural paths for original HELYS content. Use a staged, declarative catalog and narrow gameplay hooks, not a replacement engine; verify registration, equip, property caps, save/load, old characters, item IDs and singleplayer diagnostics. Keep native save authority; package name same forever. New mod packaging path and source/data override ordering require actual verification before migration. Android APK includes `libzt.so`; upstream describes FPS as singleplayer, networking code may be present but compatibility not tested or promised. Do not enable multiplayer experiments as part of stabilization.

## Android issues / quality gates

1. **0.0 visible label**: CI badging confirmed default Helys, Czech override DevilutionX. WIP removes all 21 locale overrides, debug label renamed Helys (Dev); sole stable app ID and permanent signing cert unchanged. Regression tests passed. Verify upgrade over installed 0.0 without uninstall, preserved config/save, and name on Czech mobile launcher/installer.
2. **Inherited FPS touch-look**: original event handler uses touch for virtual controls and cursor/panels; engine discards synthetic touch mouse events. Native FPS receives relative mouse motion/right stick, no free-touch camera path. Stable 1.5.5 has a similar touch filter (but no FPS renderer); do not remove filter globally. WIP `fp_touch_look.hpp` routes one unclaimed finger to yaw/pitch, after joystick/HUD first refusal; separate contact ownership, normalized deltas, cancel on focus/UI/map. Six local tests passed incl portable C++ gesture, source branding and APK contracts; seven asset hashes pass. Native SDL integration not yet compiled, actual swipe sensitivity chosen provisional (one screen-width = 360 degrees, pitch 2.5 screen-heights fraction gain). Test camera alone, simultaneous joystick+swipe, alternate fingers, press/release, crossing HUD, open/close panels, shop, pause/map, focus/app resume, FPS↔ISO, controller/right stick and keyboard. No claim mobile fix confirmed.
3. **0.0 CI verification:** one successful job build + LGPL relink + permanent sign. Downloaded exact artifacts and checked GitHub archive SHA256, extracted recipient kit SHA256SUMS + APK-SHA256, native ABI ARM64, package/metadata and public certificate digest (JAR certificate via keytool); CI verified APK v2 signature and alignment; no local Android apksigner available. APK SHA256 `4ef7f94014e609f7dd369a09c43d343f0b186f32d0eb464ee0cc02c7a70e25eb`. Verified 1543/1543 source Git blobs against commit including symlinks; pre-audit WIP 1547/1547. APK remains exact baseline, not WIP. Deprecated Actions Node20/setup-java v4 warnings nonblocking; update pins with next authorized build, not a standalone run. Existing upstream README install/rotating key references are historical (not HELYS instructions); maintain current README.HELYS/BUILD. No new Windows build yet.

## Roadmap / next decision

P0: fix verified Android regressions, test on mobile; check save/update, camera, inputs, interactions and transition through each level family. P1: functional mod atop existing renderer; build original content using data/Lua + narrow native hooks, diagnostic evidence, stable IDs; verify 3D ISO design and shared world as separate milestone. P2: Windows secondary packaging when authorized. P3: only after accepted playable checkpoint, evaluate direct Vulkan rendering passes (no old bridge or replacement), compare against stable CPU render/picking reference. No feature or CI changes in this audit. Preserve all prior checkpoints and exact permanent Android identity. Backup resumed by maintainer 2026-12-29; keep 0.0 and WIP separate, with original source, corresponding recipient kit and signed APK only in 0.0. WIP never labelled an accepted build.

**Later architecture decision:** this audit's P0/P1 priority labels are historical gameplay QA. Current development-infrastructure P0–P3 and CPU offscreen approach are canonical in [docs/HEADLESS.md](docs/HEADLESS.md). Native functionality and Android acceptance remain goals; no old-renderer replacement or Vulkan until CPU milestone.
