# Helys — Headless Development Architecture

**Status: PLANNED (architecture approved by maintainer; no new implementation).**  
Source evidence checked on 2026-12-29 against Helys main `df423c4a4b9406787bfa08ced2e90c10242e09a9`.  
Principle: **Upgrade, not overload.** Reuse the inherited working CPU paths and development tools; reduce repeated work, token use, blind release builds and dependence on maintainer device testing.

Canonical entry points: [continuation](../pokračuj.md), [roadmap](../ROADMAP.md), [project state](../PROJECT_STATE.md), [rules](../AGENTS.md). Gameplay decisions remain in [content port](../HELYS_CONTENT_PORT.md), [FPS combat](../FPS_COMBAT_PORT.md) and [stat ranges](../STAT_RANGE_AUDIT.md). This document owns the headless workflow, not a second gameplay roadmap.

## 1. Evidence and status

Status vocabulary: **IMPLEMENTED** = source exists and is integrated as described; **VERIFIED** = evidence from the named test/inspection (not automatically device verified); **PLANNED** = approved design not yet delivered; **BACKLOG** = deferred; **REJECTED** = not to implement; **BLOCKED** = current prerequisite missing.

| Capability | Status / evidence |
| --- | --- |
| Native 2D and Kayo FPS CPU software paths | IMPLEMENTED in inherited source; VERIFIED limited Android 0.0 smoke by maintainer, known touch-look and Czech label defects. WIP source fixes not device-tested. 3D ISO is a planned mode, not proven by inherited 2D isometric output. |
| Signed Android 0.0 | VERIFIED CI run [#1](https://github.com/dryadelder-sudo/Helys/actions/runs/52514620216), source `11f2eec8b760fdf1ef3730cbf12a456b818f3888`, build, LGPL relink and signer; maintainer reports baseline behaves like v1.2 in tested use. Only run in repository at audit. Windows secondary, unverified. |
| Existing offscreen launch and scripted capture | IMPLEMENTED inherited debug code/scripts: [fp-tools/selftest/headless.sh](../fp-tools/selftest/headless.sh), [fp_autotest.cpp](../Source/fp/fp_autotest.cpp). Source VERIFIED, execution on present Helys WIP not verified. |
| Actual PNG/GIF/MP4 sequence and tick-exact instrumentation | PLANNED. Inherited screenshots are PPM; helper scripts use Pillow to make PNG sheets. Current `wait:N` counts frames, not deterministic simulation ticks. |
| Lua camera, map, seed, warp, interactions, render toggles | IMPLEMENTED debug APIs, source VERIFIED. See section 3; not a complete deterministic scenario API. |
| Current AI Workshop host smoke | BLOCKED for execution until toolchain, game binary, authorized data and isolated fixture are provisioned/verified. No build/run performed in this documentation task. |
| Helys Horizon/Marine/weapon content | Recovered 201 original assets and staged rules/catalog, VERIFIED blob hashes and portable contracts per PROJECT_STATE; base Marine and 15 firearms IMPLEMENTED and development-active in M4b (`e6f9b3f`); native CPU compile and gameplay verification on that revision pending. Horizon and advanced equipment still PLANNED. No in-game Horizon capture in this tree yet. |
| Vulkan infrastructure | Implemented isolated salvage sources under [Source/vulkan](../Source/vulkan/README.md), two host tests historically VERIFIED; not wired into game or CMake, no Vulkan renderer/device proof. Integration P3 only. |
| Full asset cache, headless CI, general 3D equipment, screenshots/regression archive | PLANNED or BACKLOG below. No new folders, workflows or executable tools created by this documentation change. |

## 2. CPU-first; one world, two backends

- Stabilize the actual Helys CPU software renderer first. Preserve native 2D, intended 3D ISO and FPS, one authoritative game simulation, native collision, targeting, geometry, objects and camera. Keep simulation/state independent of render backend; a read-only render snapshot/interchange of existing scene data may be introduced incrementally where needed, not a second world or simulation.
- Share meshes, texture/material IDs, palette/coverage, RGBA alpha/emissive, UVs, lights, actor poses and animation state. CPU resource preparation is not CPU rendering a frame for GPU presentation.
- Preserve Kayo-native specialized rendering passes. Existing seams: `Source/engine/render/scrollrt.cpp::DrawView`, `Source/fp/fp_view.cpp::DrawFirstPersonView`, `fp_raycast`, `fp_pick`, `fp_world`, `fp_buildings`, dungeon/door/lighting modules. Plan and test narrow changes rather than replace them.
- CPU remains reference/diagnostic path after Vulkan. Future GPU path consumes shared scene data and executes native GPU passes. REJECTED: legacy SceneFrame/world, Clay/bridge, per-frame CPU image as ordinary GPU input, two independent render/game systems. GPU readback only for intentional diagnostic captures.
- Android is primary product, Windows secondary, one repository. A Linux local DEV/QA executable or compatible Linux runner is a diagnostic tool, **not** a new release platform or accepted APK/EXE checkpoint.

## 3. P0 — reuse actual headless tools, close gaps

The permanent [implementation loop](../AGENTS.md#permanent-implementation-loop--analyze-once-integrate-immediately) makes this the post-integration runtime verification stage, not a reason to repeat an already passed preparatory contract or leave a safe base feature inactive. Verify the actual integrated native code with real captures plus functional assertions; if a scenario fails, fix the root cause and rerun the same scenario. Development activation and release acceptance remain distinct.

Read the inherited [fp-tools guide](../fp-tools/README.md) especially sections 2 and 4; original [Kayo-b reference](https://github.com/Kayo-b/DevilutionX1p/blob/master/fp-tools/README.md) (master mutable; local pinned guide/source authoritative). No upstream merge or re-audit of approved licenses without a concrete reason.

| Existing source/tool | What it does / limitation |
| --- | --- |
| `fp-tools/selftest/headless.sh` | `SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy`, selects GAME, FP_DATA_DIR, FP_SELFTEST_OUT, copies optional save.orig/config.orig, timeout, log. It prints exit status; caller must explicitly validate failure and outputs, not infer pass from shell exit. Never use REAL_SAVES=1 or real player data. |
| `Source/fp/fp_autotest.cpp` | DEBUG only, FP_TEST_STEPS, FP_TEST_MENU_KEYS; menu helper thread sends Return; warmup and frame steps/waits, Lua lines, shot/frame/viewstate/bench/quit. `shot:` calls actual DrawFirstPersonView for a viewport PPM; `frame:` copies the full previous framebuffer including HUD; `iso:` is rejected in FPS-only gameplay. No full PNG capture, exact tick scheduler, all-mode capture contract or deterministic input timing yet. |
| `Source/headless_mode.*` | Older no-UI unit-test flag; DrawAndBlit and screen paths early-return with HeadlessMode. Do not equate it with offscreen rendering; use a rendering-capable offscreen path, not discard output. |
| `Source/lua/modules/dev/fp.cpp` | DEBUG dev.fp.view, teleport, walkto, where, pick, operate, on (FPS/native view), map/tilemap/cleanmap, dumpgrid, dumpfaces/pieces/iso/floormap, props; toggles buildings, model textures, sky, recesses, windowlight, etc. Actual scene, not generated illustration. No proven complete 3D ISO/equipment/attack/block command contract. |
| `Source/lua/modules/dev/level.cpp` and dev level/quest/player modules | Existing seed/reset/warp and developer state controls to reuse; inspect each supported command at implementation. Quests/set pieces affect seed reproducibility; use explicit fixed quest state. |
| `fp-tools/selftest/{town_sweep,dsweep,dungeon_cmp,levelsweep}.sh` | Existing 4-yaw/position checks and comparison/contact sheets, selected level/seed, Hellfire data handling, Pillow PNG sheets; extend rather than duplicate. Full 360-degree arbitrary samples and actor eight directions still planned. |
| `fp-tools/run.sh` | Incremental dev build/launch helper. Upstream paths/options may require adaptation; do not invoke now. |
| `fp-tools/export`, `fp-tools/d1cli` | Offline asset preparation and native-data tile PNG extraction; d1cli depends on external tool source/Qt. Not a substitute for in-game render; do not import new assets merely to run tests. |

P0 acceptance: one local/runner CPU executable in DEV/QA with SDL offscreen and dummy audio, real framebuffer exported losslessly to PNG (PPM-to-PNG conversion acceptable if pixel-for-pixel verified), reproducible Tristram + dungeon scenario, scriptable game lifecycle with isolated fixtures and controlled tick/camera/input, capture mode and frame/tick metadata. Actual 2D/ISO/FPS support must be verified independently as each mode is available. Horizon is first comprehensive equipment case once native item/equip hooks exist; no claim that its full scenario can run before that dependency.

### Environment preflight (read-only audit, not a build)

Observed Workshop host: Linux x86_64; g++, Python 3, Pillow 13.0.0 and FFmpeg found. CMake, Ninja, clang++, ccache/sccache and vulkaninfo not found on PATH; pkg-config did not find SDL2/SDL3/Lua5.4. No local candidate game executable or MPQ filename in the limited workspace and /mnt/data search. This only describes this session; it does not prove dependencies unavailable elsewhere, or entitlement to game data. No archive contents opened, installation, compilation, rendering, artifact upload or build dispatch.

Next, when implementation authorized:
1. Check actual checkout SHA, compiler/toolchain requirements, CMake/Ninja, SDK/system or bundled SDL and Lua dependencies, image libraries, optional FFmpeg/Pillow, storage limits and writable isolated output paths. Reuse existing CMake options and toolchain (debug scripts require DEBUG); don't disable existing tests. No Vulkan loader/physical GPU prerequisite for CPU.
2. Locate permitted local game data or user-provided fixtures via approved private storage; validate exact required filenames/hash and access. Do not fetch original protected game archives or bundle them into public CI/cache/artifacts. Prefer minimal authorized fixtures when sufficient. Provision scratch hero/save/config and minimal deterministic scene.
3. Confirm local offscreen SDL backend works without DISPLAY or physical GPU (SDL software surfaces). If local environment cannot be prepared, use explicitly approved compatible Linux QA runner in GitHub Actions, with permission-controlled data; unavailable data blocks only affected runtime tests. Do not auto-trigger or change Android signing workflow. No separate Windows release run.
4. Only then compile a local incremental DEV/QA target and run one inherited smoke capture. Verify exit code, timeout, log, nonempty valid image dimensions and evidence that actual game rendered. Fix missing prerequisites before adding tools.

## 4. Programmatic control and deterministic simulation

Prefer existing CLI/Lua developer/debug interface, one small scenario schema and adapter, not parallel scripting engine. Needed (PLANNED wherever inherited source lacks complete coverage): load scene and scratch hero; set position, orientation and camera yaw/pitch; select 2D/3D ISO/FPS and backend; equip legal items; send native movement, attack, fire, block, object interaction events; set seed, quest state, time, step simulation by N ticks; capture selected frames; collect structured diagnostics. Do not use invincibility, kill-all or debug teleport as proof of normal combat/collision; they are fixture-only commands and state changes must be recorded.

Reproduction schema should include:
- Stable scenario ID/schema/version, exact source SHA/build ID, platform/renderer/toolchain, configuration and game-data/asset identities (hashes, no secret paths).
- Seed(s), level/family, quest state, map/state hash, test class/hero, inventory/equipment/item identity, attributes, HP/mana and relevant game state.
- Player and camera position/orientation, view mode/resolution, palette/light state, animation/action phase and tick index, controlled input event sequence, expected assertions/capture tick list.
- Fixed simulation step/time; do not depend on wall-clock sleep, frame rate or real touch input for deterministic tests. Render is observational, no gameplay side effects. Hash reproducible state, not only screenshots; use same seeds/saves/config for comparisons. Separate setup, simulation tick, render and capture phases.

Test isolated saves/config with temporary copies; guard path ownership and never edit actual player progression. Old development saves do not need backward compatibility (see STAT_RANGE_AUDIT), new Helys save/load roundtrip still required. Each scenario must time out, report failures and exit nonzero when contract fails. Do not claim script frame waits equal simulation tick steps.

## 5. P1 — automated visual / functional diagnostics

Plan eight actor facings, full 360-degree camera sweep (explicit yaw/pitch sampling), animation frame/tick capture, geometrical and collision grid export, source/processed permitted texture images, UV layouts, alpha + emissive masks, untextured mesh, depth buffer/occlusion and appropriate intermediates. Diagnostic toggles isolate geometry, textures, alpha blending, dynamic lighting, shadows, emissive materials, particles, character sprites, weapon models, collision, depth testing, back-face culling. Disabling drawing is not disabling authoritative gameplay collisions. Treat unsupported buffer modes as NOT AVAILABLE, not zero-success.

Use actual rendered image output from Helys. Save PNG exact captures; WebP review, GIF short animation, MP4 longer sequences created from real ordered frames (metadata FPS/tick schedule attached). Compose contact sheets and diffs from captures, never AI-generated replacement. Record source state/hash, renderer, seed, camera/tick/asset config. Compare exact state first, then image dimensions, masked regions and suitable thresholds/visual checks. Keep golden baselines only for accepted results and permitted assets; baseline refresh requires review, not auto-accepting regressions.

Report JSON schema version, scenario, result (pass/fail/blocked), reason, first failed assertion, expected/observed, source version, timing/stage counters, configuration/hash and artifact paths/checksum. Include reproducible command, minimal failed images plus reference/diff; do not upload all successful runs by default. Function tests include collisions, interactions, native motion, damage outcomes, animation synchronization; no replacing or disabling existing tests. Run fixed seeds, repeat capture, verify frame/tick consistency before declaring reproducible.

## 6. Horizon — first comprehensive equipment reference

PLANNED. Start after P0 smoke and least required native shield registry/equip/animation hooks; existing recovered asset blobs alone are not runtime support. Use original buckler reference, Horizon T1/T2/T3 and Helys Event Horizon (plus applicable Tamed variant). Compare every mode as supported:
- Idle position/pivot/orientation, deployment on actual block, active block, return/retraction, per-hand identity and timing against native block state.
- Material alpha, correct transparent background, cyan/blue emissive for ordinary Horizon and golden Event Horizon, visibility from eight directions and full camera sweep, close/far/depth occlusion. Preserve original sprite character and approved existing assets; no new proprietary asset reconstruction.
- Verify blocking and energy mechanics with current rules in STAT_RANGE_AUDIT and FPS_COMBAT_PORT, including no Phase Through teleport, no duplicate damage/energy and visual state consistent with simulation. Use only supported mechanics during each test; unsupported parts marked BLOCKED/PLANNED.
- Capture real PNGs and animations, compare against verified baseline after approval, retain reusable scenario and assertions. Horizon is proof of concept for future equipment render/attachment path, not permission to redesign world/renderer.

Follow-up references: eight-angle thrusters; pistol/sniper/Gatling and dual hands; native attacks/projectiles and Conventional hitscan; future Sono beam ray (NOT old flying Sono projectiles), Gravity behavior open; stairs/height transitions, door apertures and interactions, collision, location transitions, new-format save/load. Test existing 2D and FPS baseline first; 3D ISO and other planned features only when implemented. Native level/asset authority stays Kayo.

## 7. P2 — asset preparation and development efficiency

CPU asset preprocessing independent of renderer: permitted texture decoding, indexed palette/coverage and RGBA alpha as distinct contracts, emissive mask, UVs, geometry, materials and animation. Preserve provenance/licenses and original input hash. Use shared content-addressed cache key: input hashes + generator/schema version + actual settings + relevant palette/static/dynamic or target format identifiers. Invalidate only changed/missing/incompatible output, verify output hashes, write atomically, distinguish cache hit/miss and cache invalidation reason. Don't cache secrets or protected game-data exports in public cache; do not replace runtime data with baked scene screenshots. Separate generated asset cache and reference captures; regenerate reproducibly when inputs legally available.

Only after measured need: background asset/geometric preparation with thread-safe immutable inputs, bounded queues/memory and cancellation on level/mode change; no duplicated simulation or stale geometry. Use incremental compilation and build cache, separate DEV (debug tools), QA (repeatable test targets), Release (no debug control or secrets), profiling and machine-readable regression reports. Existing native tools/paths first. No additional CI workflow or build in this documentation task. Release gate requires relevant host/QA tests, source, licensing and signing checks and maintainer authorization per BUILD/AGENTS. Headless doesn't replace real device input, performance or acceptance.

## 8. P3 — future Vulkan (after accepted CPU functionality, explicit authorization)

Reuse isolated [Vulkan salvage](../VULKAN_SALVAGE_AUDIT.md) and [Source/vulkan/README.md](../Source/vulkan/README.md) as reference infrastructure, not an already active backend. Adapt to Kayo passes, existing shared geometry/material/animation/camera, light and native gameplay. Same authoritative simulation/picking/scene. CPU data prep then GPU upload; no legacy scene or CPU framebuffer bridge.

GPU offscreen backend and hardware renderer must share shaders, resource contracts, passes and scene data. Mesa Lavapipe is an optional future Linux software Vulkan ICD for headless tests (not required for present CPU renderer). Confirm SDK, loader, ICD and supported features; use offscreen target/readback for deliberate tests, not physical surface requirement. Test same scene/seed/tick/camera/asset hashes/config CPU vs Vulkan, compare tolerances and visual differences; pixel-identical GPU outputs not assumed. Check actual GPU performance, drivers, memory, focus/touch/presentation on ARM64 Android and later Windows x64. No implementation until CPU acceptance.

## 9. BACKLOG — 3D equipment and characters

Approved sequence for future 3D equipment work (retain current sprites now; Horizon P0 is a functional/diagnostic reference, not a full modeling program):
1. Separate 3D melee weapon models (swords, axes and others).
2. Shields.
3. Bows and firearms.
4. Animated weapon mechanisms.
5. Fully animated original humanoid base, skeleton, rigging and skinning.
6. Helmets and attachable equipment.
7. Modular armor and individual skins.

Separate skeleton, meshes, UV/textures/materials, effects, animation, item stats/identity. Reuse compatible animation/rig and skin changes; Tamed/Godlike can share meshes with different material, texture/emissive effects. Aim for original individual equipment appearance while using only permitted user-provided/authorized assets. Full armor depends on functional base rig. Procedural reconstruction of 3D armor from original inventory images is deferred: images lack hidden surfaces and complete spatial info; original procedural templates would be necessary and any future authorized asset work must respect known licensing. Do not recreate protected game artwork or characters from incomplete images. No new assets or model generation now.

## 10. Artifacts, custody and retention

| Destination | Content and policy |
| --- | --- |
| GitHub | Source, scripts, reproducible scene definitions, docs, small selected licensed/authorized references only; not all generated frames/video. Ignore run outputs. Current ignore entries already cover `artifacts/`, `/helys-artifacts/`, `fp-tools/selftest/out/`. Do not change ignore or directories now. |
| Workshop | Ephemeral diagnostics, e.g. `/mnt/data/helys/screenshots/`, `animations/`, `diagnostics/`, `comparisons/`; may also use existing fp-tools output or an explicit isolated path. No durable storage guarantee. Never share protected data dumps publicly. |
| GitHub Actions | In future authorized QA workflow, artifacts for failed/selected captures and compact reports with bounded retention (suggest 7–14 days for ordinary QA, longer only important results; not configured). Never include signing keys, player saves or unauthorized assets. Private-safe handling; public repo artifacts only permitted content. |
| Google Drive | Owner-only long-term archive of important screenshots, approved animations, meaningful checkpoints/builds, backup source/manifest and evidence. Existing baseline 0.0 and separate WIP verified in PROJECT_STATE, preserve. Shared Google capacity estimated 15 GB; Helys preferred budget ~5 GB only if real free space permits. Confirm quota and permissions before upload; no current storage check or upload. Do not delete good backups automatically. |

PNG precise visual diagnostic; WebP lightweight previews; GIF short sequences; MP4 longer; JSON metadata/report. Retain compact scenario and hashes, prune only reproducible working artifacts according to approved rules. `.gitignore` doesn't prevent file generation, only Git tracking of ignored untracked outputs. Do not expose debug fixture paths, proprietary asset dumps or secrets.

## 11. Structure and sequencing

Reuse actual `Source/fp/`, `Source/engine/render/`, `Source/lua/modules/dev/`, `Source/vulkan/` (staged), `fp-tools/selftest/`, `fp-tools/export/`, `test/` and existing CMake. If real need arises, add narrow headless module and scenario/baseline/script subfolders under existing conventions; no mandatory parallel `src/`/ `tests/` rename. Proposed artifact subdirectories screenshots/animations/diagnostics/comparisons; docs/HEADLESS.md is canonical.

| Priority | Deliverable / exit gate |
| --- | --- |
| P0 — foundation | Verify environment/data, inherited offscreen smoke, native controlled ticks and true PNG capture, scenario isolation & provenance, Horizon first comprehensive equipment proof when its native dependencies are ready. No APK/EXE needed for each iteration. |
| P1 — diagnostics | Sweeps, actual animation sequence, isolated render functions, reproducible defects, functional/visual regression, compact JSON and evidence. |
| P2 — optimization | Measured incremental build/cache, content address, profiling, selected archive and background prep only where warranted. |
| P3 — Vulkan | After verified playable CPU milestone and approval; direct Vulkan, headless software ICD tests, CPU/GPU parity then actual hardware QA. |
| BACKLOG | Original full 3D actor rig, modular equipment/armor, individual skins, procedural interpretation only as authorized. |

Gameplay M2–M4 (native item/class registration, stat arithmetic/new saves, equipment and combat, etc.) is a separate dependency track. P0 is the present **development-infrastructure priority**, not a claim that gameplay is done. Keep correct native behavior and extend scenarios as features become available.

Next authorized step: read-only prerequisite verification then one offscreen CPU smoke using existing commands, no release dispatch; capture/report real 2D/FPS with fixed scenario and temporary hero. Only add the smallest missing capability. Do not commence any of that merely because this document exists; current task is documentation only.

## 12. Reconciliation and external memory

- Existing roadmap put mobile stabilization first; new headless development P0 is the way to accelerate functional stabilization, not superseding Android product priority. Hardware QA stays necessary. CI manual/signing rules unchanged.
- Distinguish debug offscreen SDL route from legacy no-UI HeadlessMode and GPU headless; distinguish PPM inherited frame capture from planned PNG/tick-exact system. No new rendering implementation implied.
- "Střelba a projektily" refers to existing/native projectiles, not reversal of approved Sono beam direction. Gravity unspecified.
- Current RPG/save decision allows breaking old development saves; new format correct and isolated test copies are mandatory. Historical audit remains evidence, later decisions take precedence.
- Old Helys Engine archives reference-only; no 1:1 old geometry/bridge. Kayo local guide is inherited evidence, upstream master mutable. Do not repeat closed license audit absent new fact.
- Historical docs may describe older milestones. Status in PROJECT_STATE and explicit latest decisions in gameplay docs supersede those; keep this document concise and update claims only with exact source and tests. No guessed results, no new implementation/build, no Vulkan activation.


### Approved control/UI acceptance addition (2026-12-30)

Follow [CONTROLS.md](CONTROLS.md) for shared firearm input, controller remap, dual Gatling motor states and real Windows/Android UI capture requirements. This adds acceptance requirements only; it does not mark the renderer or controls implemented.


## P0 milestone — real offscreen CPU render verified (2026-12-30)
- R17 CPU QA [#15](https://github.com/dryadelder-sudo/Helys/actions/runs/52836984766) SUCCESS, exact source `e9c3f6d4ea4aba7b8a685a3a6d70f572c9a453fb`. Runtime artifact 18275104460 (15140219 bytes); ZIP SHA256 `705f26dc8dc23148308d769262484132f89d91a298f0fee0b072f1037db456f1`, inner tar SHA check passed and SOURCE_SHA matched. Linux x64 executable dependency check passed. User-provided Diablo data consumed locally; no commercial MPQ or player save uploaded.
- Real Helys executable ran offscreen on SDL2 with dummy audio, disposable Normal Warrior named HelysQA, fresh isolated save and config, then a copied scratch save for dungeon; both runs exited 0 in bounded timeout. Actual old native 2D and Kayo FPS full framebuffer rendered with HUD, no GPU rendering requested. Town (level 0) and cathedral level 1 seed 12345 (quest activation and warp reported successful by dev Lua); 4 captures at 640x480, PPM to PNG pixel-identical and each visually inspected. All four saved privately for maintainer (not Git artifacts): Helys-town-2d.png, Helys-town-fps.png, Helys-dungeon-2d.png, Helys-dungeon-fps.png.
- Evidence SHA256 respectively 49934b0ad85e146e9261a55eccce48e679ea43e73f77c9e756f2b2bf9a0963c6, ba7831383a361ea193b74e86bfb0f18dad7944bf09afb0c85d34a86a6d947497, c1f9cdd1da460baef1b7b425b57cca587219eb4c99b5f4e17cdc9ceb38737baf, 8c1e867c94227fb952cfdbe0d32fdddabef9611ab10de85c32cda6353eea8f76.
- Findings: actual 2D HUD works and bottle is visible in starter belt. FPS geometry visible in town/dungeon; scenes are dark (night/lighting), and Linux desktop HUD is legacy-looking. SDL emitted nonfatal udev/relative-mode warnings. No proof of Windows/Android touch overlay, 3D ISO, firing, class balance, zoom, motor UI or controller inputs; not a device release or full P0 acceptance. Frame waits are not tick-exact. No Vulkan, APK, EXE, or new build dispatched. Next: use this existing runtime for full inventory/combat/equipment/UI scenarios, address actual defects; native Android/Windows UI/device acceptance separate. Do not repeat this already passed smoke unless relevant source changes.

### Energy-model scripted QA (DEBUG)
For disposable single-player test saves only: `energyclear` removes both
equipped hands via the native inventory path, `energymana:0|25|50|100`
sets the live fixed-point resource, `energyfire:left|leftup|right|rightup`
calls native firearm input, `energymotor:0|1` toggles the native motor,
and `energytrace` logs hand, item ID, paid-shot serial, rotor angle, spin time,
shot age and real mana. Use full `frame:PATH` for screenshots including HUD.
The commands are not release cheats (compiled only in _DEBUG); the
private game MPQ/save must never be embedded in CI artifacts. Frame waits
are not tick-exact. Asset inspection separately uses the same native
reciprocal-depth raster with orthographic coordinates, not game simulation.

Use `raycapture:N:PATH` after pressing the real firearm button via
`energyfire:left` (debug singleplayer disposable fixture). The command waits
at most 180 rendering frames for N distinct paid rendered rays and writes
PATH-1.ppm etc with the full HUD. Logs include the projected muzzle, endpoint,
rotor, first visible ray step and actual written pixels. Release the input
with `energyfire:leftup` and stop a manually spun motor afterwards.

`sacrificeexact:H:M:PATH` uses current selected Ultimate Sacrifice skill
after `sacrificebook;sacrificeselect`; sets current HP and mana percentages
on a disposable debug live hero, records the actual native cast before
regeneration, logs exact before/after resources and expected contract, and
writes native viewport-only PATH-before.ppm/PATH-after.ppm. It does not
simulate the skill or alter gameplay in release. Actual input action remains
`sacrificecast`. Full mana plus full Bottle correctly refuses the cast.


### Teleport Vision and audio fixtures
Use `fp-tools/selftest/helys-teleport-vision.sh diablo|hf GAME DATA_DIR QA_FIXTURE NEW_OUTPUT_DIR` on a debug build with isolated save/config. Asserts actual one/two-wall relocation and cancel/invalid transitions; captures the full HUD. `audiocheck` debug step tests simultaneous same/different-tier voices, independent three-layer motor tiers and stop-one-hand behavior with initialized audio (dummy driver tests mixer state, not acoustic device output). No MPQ or player data committed.


Debug FPS input regression steps: `touchpad:X:Y` (radial normalized pad state, Y positive up), `freepos` (fractional world position plus logical tile), `touchconfirm`, `touchcancel` (injected real SDL finger events into current virtual spell/back buttons). Run only on isolated fixture saves; not physical touchscreen acceptance.

Debug-only disposable-hero steps: equip legal mixed firearms, then `touchcontexts` logs secondary trigger ownership and context slots (4=Interact), `touchsecondary` injects the original second touch trigger, `touchpickup` creates one nearby useful item and presses the actual interaction slot, then wait and compare floor counts. Both native base/HF runs succeeded; no physical device acceptance.

Debug-only map facing steps: `cameraheading:DEGREES`, `headingstate` (camera, actor, actual map marker, native mode and world position), `mapmode:mini|transparent|opaque|off`, `touchlook45` (real injected SDL contact, one eighth screen-width sweep). Compare all eight 45-degree headings, plus 15/23-degree boundary and opaque touch rejection; use isolated fixture saves.

## New character entry (mandatory release regression)
`fp-tools/selftest/helys-new-heroes.py GAME DATA_DIR NEW_OUTPUT_DIR` drives the real debug UI from empty isolated save/config directories, selects each supported class in Diablo and Hellfire, enters the name, confirms Normal, then asserts the actual mode, town level, class, positive HP, 1,000 gold (stored and recalculated), one Infinite Bottle, a created save archive and a framebuffer. It fails on crash/timeout or any incorrect class or mode. Requires private authorized MPQs; those, screenshots and isolated saves must never be published. This complements the MPQ-free Android starter-lifetime contract and native packed-save test, not physical handset testing.

### Permanent L/R touch attack — 2027-01-02
The old third context-interact slot and original primary/secondary firearm mapping described above are superseded. Use `touchcontexts`, `touchprimary`, `touchsecondary`, `touchpickup`, `touchattackleft`, `touchattackright` and `touchattackpair` on an isolated equipped hero. The four ordinary actions must never claim either firearm trigger; `touchattackpair` drives two real finger IDs in sequence left-down/right-down/left-up/right-up; expect held pairs 10, 11, 01, 00 for an eligible dual loadout, and no UI action. Test mixed and single equipment, empty/shield hand, manual motor independence, zoom, focus loss, modal navigation, pickup and actual FPS movement/aim. Android portrait/landscape safe-area and screenshot review remain real-device acceptance; no new renderer or artwork.

Native weapon + shield regression: equip a usable single sword, mace, staff or bow with either ordinary or Horizon shield (where legal); run `touchcontexts` and `touchattackpair`. Only the actual weapon-side attack is available. For left weapon, nativeHand/nativeHeld is 0/true after left-down and remains so through shield-down, then -1/false on left-up. For right weapon, only right-down acquires 1/true; left-up must not clear it. Swap hands, repeat, test held-input cancellation on focus/menu/pause and verify actual damage/animation. Firearm fixtures still require strictly independent shot traces. The native dual-melee combined action is not independent per hand.
