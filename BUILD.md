# HELYS build contract

Android ARM64 is the primary target; Windows x64 secondary. Outputs `Helys.apk` and eventually `Helys.exe`. Last signed baseline is HELYS **0.0**, based on the supplied Kayo-b v1.2 archive, without Vulkan or ported Helys features. See [UPSTREAM.lock](ci/android/UPSTREAM.lock) and [Android CI](ci/android/README.md).

Before dispatch: inspect exact main SHA and existing runs; review changed files, license/asset checksums and run applicable host tests. Only on approval manually dispatch `.github/workflows/helys-android.yml` on main. Checkout exact event SHA, verify source and the seven FP asset binaries; compile unsigned ARM64; collect source/notices; independently relink modified LGPL libsmackerdec/SDL_audiolib from archived kit and fresh Gradle home; verify both markers; then permanently align/sign original candidate. Verify final ABI, package/version, signer, payload and checksums. Only one job and one installable APK; source kit is distinct. Never expose signing credentials before final signing step. No automatic push/tag build.

JDK 17, SDK 35, NDK 29.0.14206865, CMake 3.31.0, gettext and glslang-tools. Application ID and permanent signing cert are documented in AGENTS.md. versionCode = 1000 + run number; versionName 0.0 for first baseline. On dispatch report run URL and stop; only check later on explicit request. On success verify artifact and deliver standalone APK on request. Host checks, CI, relink, signed payload and handset test are distinct evidence.

Drive checkpoint backups resumed by maintainer; retain exact signed 0.0 and separate source-only WIP. Windows packaging/build not yet verified and not dispatched.
