# Helys

Independent, free and non-commercial mod based on [Kayo-b/DevilutionX1p v1.2](https://github.com/Kayo-b/DevilutionX1p/tree/1.2). Original Sustainable Use License retained; see LICENSE.md and MODIFICATION-NOTICE.txt.

**Android is the primary development platform; Windows x64 is secondary.** One shared repository; no separate Windows fork. Target outputs: Helys.apk and Helys.exe.

## State
Imported the existing supplied v1.2 source and permitted mod asset/data set, including all seven original first-person .bin files, fonts, translations and build resources. Pin: dff4f0c735e0af02a150afdf913ea5605876a7b7. The existing SevBox sky is separately licensed CC BY-NC-SA 4.0; see licenses/sevbox-btsx and assets/fp/CREDITS.md. The external first-person Daggerfall weapon loader and setup steps have been removed; original combat is preserved. Verified signed Android 0.0 baseline: [run #1](https://github.com/dryadelder-sudo/Helys/actions/runs/52514620216), independent LGPL relink and permanent signing passed. Maintainer reports baseline behaves like v1.2 in tested use, except known touch-look/label issues; source fixes and original feature staging not native/device-validated. Vulkan infrastructure is isolated, not active. Current status in [PROJECT_STATE.md](PROJECT_STATE.md).

Excluded from the public tree: legacy automatic workflows, protected audio/game-level data fixtures, signing keys and original game archives. The supplied ZIP is preserved unchanged in the private checkpoint archive. Existing tests are not disabled; some original-game-dependent fixtures remain external. See ci/android/IMPORT-EXCLUSIONS.txt.

Android CI is manual only: Build + LGPL Relink + Sign. Its preflight checks the required source and FP assets. Permanent signing was verified for 0.0; future signed releases must be verified again in CI. See [CI build contract](ci/android/README.md) and [project continuity](AGENTS.md). The public certificate is included; the private signing material is never committed. The permanent application ID is org.dryadelder.helys (a separate installation from upstream and the old engine).

Original upstream code and notices remain under their existing license; modified files are described in the modification notice. Original commercial game archives are not included.

Development direction: [CPU-first headless development architecture](docs/HEADLESS.md), using actual inherited offscreen rendering and reproducible test tools. Future Vulkan is conditional on accepted playable CPU milestone. Current architecture is a plan, not an implemented headless QA system.
