# HELYS roadmap — functionality first (2026-12-29)

- Phase 0: HELYS 0.0 from supplied Kayo-b v1.2. First signed ARM64 job and independent LGPL relink succeeded; maintainer reports baseline behaves like v1.2 except inherited Android camera rotation and wrong localized launcher label. Fix and device-test these before extending the mod.
- Phase 1 (gameplay goal): stable, playable Android mod using the existing CPU renderer, developed through the P0 headless workflow below. Verify simultaneous joystick + touch look, menus, targeting, movement, town/dungeons, save/load, update without uninstall and existing game modes. Keep upstream scene and geometry authority; no Vulkan work or legacy rendering bridge.
- Phase 2: port original HELYS mod features incrementally (weapons, Horizon, original armor/thrusters and other approved mechanics) using existing rendering paths first; Horizon is the first comprehensive equipment regression when native dependencies are ready. Preserve gameplay authority, attribution, stable saves and diagnostic evidence. Test each coherent stage on device; finish a functional mod, including 3D ISO where feasible in the current renderer.
- Phase 3 (future, only after playable mod checkpoint): evaluate direct Vulkan rendering passes on the existing Kayo-b renderer, preserving geometry, light, controls, interactions and native gameplay. Vulkan is not a prerequisite for Helys functionality; never replace the working renderer prematurely.
- Windows x64 secondary from same tree, Helys.exe; Android Helys.apk primary. Build only on maintainer approval. Archive accepted checkpoints with exact source/docs/builds under the now-resumed Drive backup policy. See [inherited mode audit](INHERITED_MOD_AUDIT.md) for verified source comparison and detailed QA gates.

- Phase 3 preparation: [legacy Vulkan salvage audit](VULKAN_SALVAGE_AUDIT.md): exact archived pins, reusable loader/swapchain/resource/pipeline routines, Kayo-native render-data contract and staged QA gates. Do not copy old SceneFrame/world/Clay/bridge. No implementation until playable checkpoint and authorization.

- Content phase M0: [HELYS_CONTENT_PORT.md](HELYS_CONTENT_PORT.md). Restore Diablo/Hellfire/Helys groups, recover original class/item rules and catalog first; activate Marine only after native ID/data/asset/save hooks and QA. Then weapons, Horizon, armor, Resonance, item picker and 3D ISO; Vulkan remains last. No intermediate build without approval.

- M2 equipment gate: [FPS combat and equip parity](FPS_COMBAT_PORT.md). Preserve original class/Godlike hand matrix, separate native Firearm type and affix eligibility, shield identity, and per-hand clocks. Verify Diablo and Hellfire item data and save behavior before activation; no native feature enable in the staged catalog checks.

- Future Sono beam generator: replace the old Sono flying-projectile plan with ray-based beams and shared hit/visual endpoints after native firearm integration. Conventional hitscan unchanged; Gravity behavior remains open. See FPS_COMBAT_PORT.md. No implementation until the appropriate later stage.

- Before activating extreme HELYS unique bonuses: read [STAT_RANGE_AUDIT.md](STAT_RANGE_AUDIT.md). Plan wider arithmetic/serialization for stats, HP/mana, XP/level, raw vs effective resistance and UI; choose balance caps with maintainer. Old development saves need not remain compatible (maintainer-approved); version and validate new save format, avoid negative damage / overflow. No automatic changes to caps or build.

## Current development infrastructure priority

[Headless Development Architecture](docs/HEADLESS.md) is canonical. P0–P3 below refer to infrastructure, not gameplay M0–M5 or past audit priorities. **PLANNED**, inherited portions inspected only. P0 headless CPU/offscreen existing tools, controlled ticks, reproducible scenarios, actual screenshots, environment preflight and Horizon reference. P1 sweeps/sequence/render diagnostics and functional/visual regression reports. P2 measured asset/cache/build optimization and selective archives. P3 Vulkan only after verified playable CPU milestone and approval; CPU retained for parity. BACKLOG original separate 3D equipment, animated humanoid/skeleton, modular armor and skins, as sequenced in headless doc. No source changes, compilation, dispatch or Vulkan work authorized by this documentation change.

- M4b correction: enable the development base Marine independently of final release readiness (Bottle/wide stats/headless remain future work). Verify actual class creation, pistol and buckler, save/load, combat and dual input on the next authorized candidate; see HELYS_CONTENT_PORT.md M4b.

- R7: RPG64 and Bottle prior to headless; remaining native roundtrip/full save validation and real gameplay evidence. Defense runtime hooks integrated in WIP; see PROJECT_STATE.md.


- Approved controls follow [docs/CONTROLS.md](docs/CONTROLS.md); next feature implementation after current RPG native QA, verify real UI/camera/input across supported views.

- R14 control implementation is in WIP `4c112198f743055b9d22ceaf17895e600ae3e2ab`; next native CPU QA then headless capture/runtime verification of actual platform UI. R13 CPU QA #12 passed. 3D ISO remains planned.

## Next release — maintainer feedback and HUD requirements (2026-12-31)
- Android device screenshot shows FPS weapon models low and partially behind the HUD; maintainer accepts unobstructed view and reports shield works nicely. Subsequent Windows device feedback: approximately 10 FPS at 1080p on CPU renderer (hardware/scene/exact build SHA not established); existing FPS model placement looks fine. **Maintainer supersedes earlier plan: model repositioning is not needed; preserve current placement.** Next release: apply authorized weapon/shield textures, preserving working block behavior; do not change positions without new evidence/request. No general acceptance or performance benchmark claim.
- Gatling motor/rotation and manual on/off have not yet been tested by maintainer; keep implemented behavior, verify both per-hand manual toggles, automatic spin-up and fire before deciding on corrections.
- **Mana Overcharge slider must be directly in the in-game HUD**, accessible during play without opening a menu, on Android and Windows (touch, mouse and controller access). Use the existing shared persisted overcharge value and approved 1.0x–5.0x damage range, 0.1x steps; do not change resource formulas or introduce a second setting. Exact widget position/layout remains to be determined so it does not obscure combat/controls. Existing menu-only UI is insufficient.
- Add separate DEV Godlike-only item spawner icon (no Tamed items). No new build or implementation dispatched for this planning update; next release requires explicit authorization.

## Next release — KBM parity, firearm audio and viewmodels (2026-12-31)
Maintainer supersedes earlier no-position-change decision: move FPS weapon models **slightly forward**, not wholesale repositioning; preserve the shield/block behavior and clear HUD sightline. Apply authorized textures. Reports firearm audio inferior to legacy (Gatling motor not audible as expected, shots sound different). Read-only exact pinned comparison: [KBM and firearm audio parity audit](docs/KBM_AUDIO_PARITY.md). All 30 firearm WAV blobs are identical; legacy continuous three-layer motor mix/shot headroom differ from current one-shot motor events/unattenuated shots. Restore playback and compare event routing, not replacement audio. Prioritize keyboard/mouse parity, preserve independent mouse dual triggers, current gamepad/touch and shared simulation. No extra Windows touch-only UI development. This is a documented next-release task, no runtime changes or build.
