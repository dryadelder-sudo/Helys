# Development workflow

The definitive continuity rules are [AGENTS.md](AGENTS.md). Use one shared Helys tree and Kayo-b v1.2 source baseline, not the archived Helys Engine renderer or a bridge. Android first; Windows secondary. Verify current SHA/source/build before changes; use coherent commits, retain licenses/credits and relevant native tests. Run host checks before dispatch; inspect first CI error instead of disabling tests or retrying unchanged input. Only one owner-dispatched manual job when authorized. Update exact status and next action in project documentation as work progresses, with docs-only `[skip ci]` commits. No polling after dispatch unless explicitly requested. Do not conflate CI success with device verification or accepted checkpoint.

First stabilize 0.0 against the maintainer's v1.2 installation, including Android touch look. The current development-infrastructure priority is [headless P0](docs/HEADLESS.md), using existing offscreen CPU tools before extending them. Prioritize a functional, playable Helys mod and staged original feature migration using the existing renderer; verify 3D ISO/native tile movement and FPS free movement without changing scene/world ownership. Vulkan is a future milestone after a verified playable mod, connected directly to existing rendering passes when approved. Never claim these future stages already work. Keep backup and recovery policy in AGENTS.md; Drive backups resumed. See [inherited mode audit](INHERITED_MOD_AUDIT.md) before porting features; leverage the data-driven 1.6-dev mod layer instead of replacing existing code. Stable 1.5.5 is a comparison-only reference.

Native equipment port: preserve original Firearm item and affix category as distinct from Bow (reuse only native ranged animation), keep Horizon as Shield and explicit Godlike identity/hand exceptions. Run the staged test/two_fronts_firearm_catalog_test.py and original test/two_fronts_equip_policy_test.cpp; re-establish native Diablo/Hellfire affix and equipment/save regressions during M2–M4. See FPS_COMBAT_PORT.md for the exact archived pin and matrix.

Extended stats must follow STAT_RANGE_AUDIT.md: treat raw ratings versus bounded effects separately, widen intermediates and validate serialized ranges; maintain versioned new HELYS save formats and test both hero-only/full-game restoration before activation; backward compatibility with old development saves is not required (maintainer-approved). Never touch actual player progress for QA. No unapproved multiplayer protocol changes or balance-cap decisions.

Headless architecture/status, environment preflight, reproducible capture scheme, artifact retention and CPU/GPU parity are owned by [docs/HEADLESS.md](docs/HEADLESS.md). Prefer the inherited DEBUG fp-tools/selftest and Lua tools; validate exact game tick step/real framebuffer before claiming determinism. DEV/QA builds are local/approved Linux diagnostics, not signed Android releases. No automated CI dispatch; no visual acceptance without evidence.

Base gameplay development activation is separate from release acceptance. Do not block the original Marine on new Bottle, expanded RPG serialization or headless requirements; keep existing-format base saves correct and record actual device verification separately.

**Permanent implementation loop:** follow [AGENTS.md — analyze once, integrate immediately](AGENTS.md#permanent-implementation-loop--analyze-once-integrate-immediately). Preparatory PASS leads directly to native integration under the same authorization; the next test is on the changed implementation, preferably in real CPU headless Helys. Reuse valid audits and test evidence; repeat only affected checks or checks invalidated by new evidence. No unrelated release-stage lock or automatic APK/EXE dispatch.

## R7 native RPG persistence

HRP v4 adds a 20-byte defense record (v1–3 remain readable). The native QA workflow now includes a CPU-only packed player/Bottle test, not a headless game/render test. See latest PROJECT_STATE.md for result and next step.

- R14 controls: shared simulation clock per hand; cold triggers auto-spin 500 ms, manual pre-spin optional, no mana until emission. See docs/CONTROLS.md and PROJECT_STATE.md for source and QA limits.

## 1.0 scope freeze / 2.0 network
Singleplayer-only release: NONET default ON, Android/Windows release flags explicit, multiplayer UI and native entry reject the path even for offline multiplayer. Do not remove legacy network source; v2.0 work is tracked in ROADMAP.md and GitHub issue #1. Strict hand trigger is one shared native rule; do not reintroduce common trigger routing or tie fire identity to motor selection.

2027-01-02: Android touchscreen diamond is ordinary native UI/interaction only in Helys. Dedicated permanent left/right attacks map directly to the respective inventory hands; motor/zoom are independent. See docs/CONTROLS.md; retain test_touch_action_split.py and the real SDL touchattackpair debug step.
