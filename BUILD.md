# HELYS build contract

Android ARM64 is the primary target; Windows x64 secondary. Outputs `Helys.apk` and eventually `Helys.exe`. Last signed baseline is HELYS **0.0**, based on the supplied Kayo-b v1.2 archive, without Vulkan or ported Helys features. See [UPSTREAM.lock](ci/android/UPSTREAM.lock) and [Android CI](ci/android/README.md).

Before dispatch: inspect exact main SHA and existing runs; review changed files, license/asset checksums and run applicable host tests. Only on approval manually dispatch `.github/workflows/helys-android.yml` on main. Checkout exact event SHA, verify source and the seven FP asset binaries; compile unsigned ARM64; collect source/notices; independently relink modified LGPL libsmackerdec/SDL_audiolib from archived kit and fresh Gradle home; verify both markers; then permanently align/sign original candidate. Verify final ABI, package/version, signer, payload and checksums. Only one job and one installable APK; source kit is distinct. Never expose signing credentials before final signing step. No automatic push/tag build.

JDK 17, SDK 35, NDK 29.0.14206865, CMake 3.31.0, gettext and glslang-tools. Application ID and permanent signing cert are documented in AGENTS.md. versionCode = 1000 + run number; versionName 0.0 for first baseline. On dispatch report run URL and stop; only check later on explicit request. On success verify artifact and deliver standalone APK on request. Host checks, CI, relink, signed payload and handset test are distinct evidence.

Drive checkpoint backups resumed by maintainer; retain exact signed 0.0 and separate source-only WIP. Windows packaging/build not yet verified and not dispatched.

## Future DEV/QA host path (planned)

[Headless development architecture](docs/HEADLESS.md) specifies CPU-first local Linux or explicitly approved Linux QA runner, preflight dependencies and authorized data, offscreen SDL debug tooling, real capture and isolated deterministic fixtures, incremental compilation and artifact reports. Native Android release still one authorized dispatch only; Windows secondary. No host compilation, CI workflow edit or release dispatch as part of this documentation change. Vulkan SDK/Lavapipe is not required for CPU tests; optional future P3 GPU validation. Relevant QA must pass before any authorized release (with blocked tests/limitations disclosed); acceptance remains separate device evidence.

- R7 native QA only: `HELYS_NATIVE_RPG_QA=ON` builds a standalone integration executable; run it against copied core tables without original game archives. No release or headless render. See PROJECT_STATE.md for exact candidate and run.

## 0.1 candidates
Manual Windows workflow `helys-windows.yml`: Visual Studio 2022 x64, CMake/vcpkg, CPU renderer, loose engine assets and Hellfire mod data, original user MPQ supplied locally. Output candidate folder with Helys.exe and source kit; physical gameplay and independent recipient relink still pending. Android remains permanent signed ARM64 and uses 0.1 versionName. Source identical through a main merge of R23, preserving main docs. No tag/push triggers. Do not mark accepted until verified.

## Windows link fix and Actions runtime maintenance (2026-12-31)
[Windows #1](https://github.com/dryadelder-sudo/Helys/actions/runs/52920130285) reached final MSVC link and failed LNK2019 (`libintl_sprintf` from assets, `libintl_fprintf` from diablo) / LNK1120; vcpkg gettext-libintl headers redirect printf but the final executable lacked its runtime. Windows + USE_GETTEXT_FROM_VCPKG now requires `Intl::Intl`, probes both redirected calls at CMake configure, and propagates the dependency through libdevilutionx. Checkout v7.0.1, setup-java v6.3.0 and upload-artifact v7.0.2 pinned to verified Node 24 action commits across Windows, Android and native QA; Temurin JDK 17, packaging and signing preserved. YAML structural checks pass for all workflows and CMake dependency insertion order verified. No new release or QA dispatch; real MSVC link and action execution remain unverified. Same fixes in [FPS WIP f0a03f0](https://github.com/dryadelder-sudo/Helys/commit/f0a03f0221114333ba734d469fce3659b40356a4); R24 itself is not merged. Existing native QA #20 targets the earlier R24 source, not this maintenance commit.

## R24 — native QA green; manual build candidates (2026-12-31)
[Native CPU QA #20](https://github.com/dryadelder-sudo/Helys/actions/runs/52956828624) completed SUCCESS for `99e616cded39b05d9da48ab513a45e88c5c8253c`: all portable contracts including FPS viewmodel, full native CPU compile, packed hero/Bottle and real save archive roundtrip passed. Artifact ID 18326013638, ZIP SHA256 `6ebf282a5dd8d524918562cbef749757f5e9d5d0ef1e1da6656c2feed2cef808`; downloaded, inner checksum and SOURCE_SHA independently verified. Main integrates exactly the R24 source/test blobs from WIP plus previously prepared Windows gettext and Node 24 Actions maintenance; no asset/game-data/signing changes. Both owner-only workflows remain manual on `main`: [Android ARM64](https://github.com/dryadelder-sudo/Helys/actions/workflows/helys-android.yml), [Windows x64](https://github.com/dryadelder-sudo/Helys/actions/workflows/helys-windows.yml). Select Run workflow → main → Run workflow once per platform, not rerun an old failed SHA. No dispatch by assistant. Full release compile/sign, actual headless visual QA, and physical-device acceptance remain pending; old Linux artifact covers the same gameplay blobs but predates CI-only maintenance. Retain private game data only locally.


### Hellfire Android overlay
Android bundles the existing internal `mods/hf` overlay separately from the core asset trim target, in generated `helys-mod-assets/mods/hf`. The workflow checks the exact 24 runtime files and their bytes in the unsigned APK prior to signing. Commercial MPQs remain user-supplied; never package them in the APK. A signed Android build is still manual (`workflow_dispatch`), and physical-device update/save verification remains required. Native debug smoke tests can run without Android using `fp-tools/selftest/helys-sweep.sh` with authorized local data and an isolated fixture.

## 1.0 official release pipeline
Manually dispatch **Helys 1.0 official single-player release** on main as repository owner. One orchestrator calls native CPU QA, Android permanent-signature/independent LGPL relink and Windows x64 packaging from the identical SHA. No automatic push/tag builds. All three must succeed before the publish job checks matching SHA/version, Android APK SHA, relink marker and Windows checksums, then attaches APK, complete Windows ZIP, corresponding source kits and checksums; draft is published only after attachments verify. Existing tag/release is not overwritten. Android 1.0 versionCode 2000, versionName 1.0; bump for every subsequent published release. Both release configurations explicitly NONET=ON. Helys product display 1.0 while underlying DevilutionX development engine metadata is retained. Physical gameplay/device acceptance is separately reported, not inferred from CI.


## 2027-01-02 — 1.0 release signing correction
Release [run 53253125915](https://github.com/dryadelder-sudo/Helys/actions/runs/53253125915), source `af9b4f73a52f8aa5bbe113965f62b99b6c11df03`: native CPU QA, Windows x64, Android unsigned build and independent LGPL relink PASS; final signing failed because both protected environment values were empty in the reusable Android call. Both named secrets remain configured in `helys-signing`; prior standalone Android run 53163221585 signed successfully. Corrected release workflow in `905217c54c79fd78ebfedd94870c58c24a7ed088` uses the identical standalone Android job directly, with the same environment, scoped signing step and Android concurrency group. No key, certificate, gameplay, assets or version changes; publish gates unchanged. YAML job equivalence/secret scope/publish dependency checks, seven host Android tests and seven FPS asset hashes PASS. Real corrected signing and release publication remain unverified until the next run. Keep both direct Android job definitions aligned; never expose or relocate credentials to repository-wide scope.

### New-character release acceptance
A successful compile/sign and native packed-save fixture do not prove new-game entry. Run the new-hero smoke suite with locally authorized Diablo and Hellfire archives (never commit or upload those archives or generated saves):

```sh
python3 fp-tools/selftest/helys-new-heroes.py /path/to/debug/devilutionx /path/to/private/mpqs /path/to/new/qa-output
```

All 11 available mode/class combinations must create a new isolated hero, enter town, retain 1,000 actual and recorded gold and exactly one Infinite Bottle, and exit normally. Android physical-device creation/entry and update installation (without deleting user data) remain required. Android hotfix candidate uses versionCode 2001; the official workflow defaults to candidate-only and `publish` requires the exact source SHA explicitly accepted on physical Android and Windows devices.

### Android touch candidate — 2027-01-02
Standalone Android candidate versionCode 2002 preserves versionName 1.0, package identity and original signing key; matching official job/check updated, pending physical-device acceptance. No automatic release publication. The 2001 crash candidate #9 is separate; keep its artifacts intact.

The next Android layout correction candidate uses versionCode 2003. Dispatch only after explicit maintainer approval; keep #10 artifacts intact and verify the corrected touch geometry on-device before publication.

Native weapon/shield touch hand correction candidate: Android versionCode 2004, versionName 1.0. No automatic dispatch or release; preserve #11 and verify both hand orientations on Android.
