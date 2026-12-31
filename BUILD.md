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

