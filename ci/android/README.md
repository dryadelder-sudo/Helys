# Helys Android build contract

One manually triggered ARM64 job: Build + LGPL Relink + Sign. Source baseline: user-supplied v1.2, see UPSTREAM.lock. No automatic upstream release jobs.
Application ID: org.dryadelder.helys. First Helys install is distinct from the original mod and old engine; all later releases keep the same ID and certificate, with increasing versionCode.

The repository includes the permitted v1.2 source and mod assets, including every FP .bin. Original game archives, protected audio, selected original-game level fixtures and old automatic CI workflows are excluded; see IMPORT-EXCLUSIONS.txt. The preflight rejects missing required assets. The supplied existing SevBox BTSX sky asset is included separately under CC BY-NC-SA 4.0 with credits and license. Other protected game data is not imported. Keep the original ZIP unchanged in the private checkpoint archive.

Signing environment: helys-signing. Secrets: HELYS_SIGNING_P12_B64, HELYS_SIGNING_PASSWORD. Both secret names have been provisioned; values are not readable. CI must verify the permanent key. Never commit secrets. Alias helys-release. Only public certificate belongs in git.

Build the unsigned ARM64 APK; bundle matching source and actual FetchContent dependency sources with notices; independently rebuild from the recipient kit after adding markers to LGPL libsmackerdec and SDL_audiolib, then verify both markers in libdevilutionx.so. The independent build is never published as an installable APK. Sign the original unsigned APK, verify certificate, ABI and unchanged payload. Only Helys.apk is an installable output. Source and relink evidence are separate non-installable artifacts. Windows stays secondary. See root BUILD.md for dispatch and continuity rules.
