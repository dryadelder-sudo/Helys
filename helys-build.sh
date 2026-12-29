#!/usr/bin/env bash
# Local, explicit entry point for the shared Android/Windows build.
set -euo pipefail
ROOT=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
usage() {
  cat <<'HELP'
HELYS shared build shortcut (upstream baseline; no Vulkan/HELYS migration yet)

  ./helys-build.sh                        Show this help; does not build
  ./helys-build.sh android --dry-run      Show the unsigned ARM64 candidate command
  ./helys-build.sh android --debug --dry-run
  ./helys-build.sh android --run          Use the CI workflow for permanent release
  ./helys-build.sh android --debug --run  Assemble debug APK
  ./helys-build.sh windows --dry-run     Preview Windows x64 cross-compile
  ./helys-build.sh windows --run         Compile Windows x64 and stage named EXE

Release requires Build + LGPL Relink + Sign in the protected CI. Requires JDK 17,
Android SDK 35, NDK 29.0.14206865, CMake 3.31.0 and gettext.
Windows uses the same source tree and requires Linux, CMake, Ninja, gettext,
LLVM_MINGW and SDL2_MINGW environment variables pointing to existing toolchains.
The Windows shortcut compiles only; it does not run the upstream installer or
package game data. Cross-compiled tests must be run separately on Windows.
Named outputs (only after successful build):
  helys-artifacts/android/{release,debug}/Helys.apk
  helys-artifacts/windows/{release,debug}/Helys.exe
Windows also stages SDL2.dll; this is not yet a complete Windows distribution.
No git operations are performed by this script.
HELP
}
if (($# == 0)) || [[ "${1:-}" == --help || "${1:-}" == -h ]]; then usage; exit 0; fi
platform=$1
if [[ "$platform" != android && "$platform" != windows ]]; then usage >&2; exit 2; fi
shift
variant=release
mode=dry-run
while (($#)); do
  case "$1" in
    --debug) variant=debug ;;
    --dry-run) mode=dry-run ;;
    --run) mode=run ;;
    *) printf 'Unknown option: %s\n' "$1" >&2; exit 2 ;;
  esac
  shift
done
# Copy to a temporary file next to the destination and atomically replace it.
# A missing or empty build result is a failure, never a successful artifact.
stage_artifact() (
  set -euo pipefail
  local src=$1 dest=$2 temp
  [[ -f "$src" && -s "$src" ]] || { printf 'Missing or empty build artifact: %s\n' "$src" >&2; exit 1; }
  mkdir -p -- "$(dirname -- "$dest")"
  temp=$(mktemp "${dest}.tmp.XXXXXX")
  trap 'rm -f -- "$temp"' EXIT
  cp -p -- "$src" "$temp"
  cmp -s -- "$src" "$temp"
  mv -f -- "$temp" "$dest"
  printf 'Staged: %s\n' "$dest"
)
output_dir="$ROOT/helys-artifacts/$platform/$variant"
if [[ "$platform" == windows ]]; then
  if [[ "$variant" == debug ]]; then build_type=Debug; else build_type=Release; fi
  build_dir="$ROOT/build-helys-windows-${variant}"
  sdl_root="${SDL2_MINGW:-<SDL2_MINGW>}/x86_64-w64-mingw32"
  configure=(cmake -S "$ROOT" -B "$build_dir" -G Ninja
    "-DCMAKE_TOOLCHAIN_FILE=$ROOT/CMake/platforms/llvm-mingw64.toolchain.cmake"
    "-DSDL2_DIR=$sdl_root/lib/cmake/SDL2" "-DCMAKE_BUILD_TYPE=$build_type"
    -DBUILD_TESTING=OFF -DNONET=ON
    -DDEVILUTIONX_SYSTEM_LUA=OFF -DDEVILUTIONX_STATIC_LUA=ON
    -DDEVILUTIONX_DISABLE_EXCEPTIONS=ON -DDEVILUTIONX_DISABLE_RTTI=ON
    -DDEVILUTIONX_SYSTEM_ZLIB=OFF -DDEVILUTIONX_SYSTEM_BZIP2=OFF
    -DDEVILUTIONX_SYSTEM_LIBPNG=OFF -DBUILD_ASSETS_MPQ=OFF
    -DDISCORD_INTEGRATION=OFF -DSCREEN_READER_INTEGRATION=OFF)
  compile=(cmake --build "$build_dir")
  printf 'Windows x64: compile only (no installer/package).\n'
  printf 'Configure:'; printf ' %q' "${configure[@]}"; printf '\n'
  printf 'Compile:'; printf ' %q' "${compile[@]}"; printf '\n'
  printf 'Native executable: %s/devilutionx.exe\n' "$build_dir"
  printf 'Named output: %s/Helys.exe (+ SDL2.dll)\n' "$output_dir"
  if [[ "$mode" == dry-run ]]; then printf 'Dry run: no build started.\n'; exit 0; fi
  : "${LLVM_MINGW:?Set LLVM_MINGW to a locally installed llvm-mingw directory}"
  : "${SDL2_MINGW:?Set SDL2_MINGW to a locally installed SDL2 MinGW development directory}"
  [[ -x "$LLVM_MINGW/bin/x86_64-w64-mingw32-clang++" ]] || { echo 'Missing LLVM MinGW compiler' >&2; exit 2; }
  [[ -d "$sdl_root/lib/cmake/SDL2" ]] || { echo 'Missing SDL2 CMake directory' >&2; exit 2; }
  "${configure[@]}"
  "${compile[@]}"
  [[ -s "$sdl_root/bin/SDL2.dll" ]] || { echo 'Missing SDL2 runtime DLL' >&2; exit 1; }
  stage_artifact "$sdl_root/bin/SDL2.dll" "$output_dir/SDL2.dll"
  stage_artifact "$ROOT/LICENSE.md" "$output_dir/LICENSE.md"
  stage_artifact "$ROOT/Packaging/resources/LICENSE.zlib.txt" "$output_dir/LICENSE-SDL2.txt"
  stage_artifact "$build_dir/devilutionx.exe" "$output_dir/Helys.exe"
  exit 0
fi
if [[ "$variant" == debug ]]; then
  command=(./gradlew assembleDebug)
  artifact=app/build/outputs/apk/debug/app-debug.apk
else
  command=(./gradlew assembleRelease)
  artifact=app/build/outputs/apk/release/app-release-unsigned.apk
fi
printf 'Working directory: %s\n' "$ROOT/android-project"
printf 'Command:'; printf ' %q' "${command[@]}"; printf '\n'
printf 'Native APK: %s\n' "$ROOT/android-project/$artifact"
printf 'Named output: %s/Helys.apk\n' "$output_dir"
if [[ "$mode" == dry-run ]]; then printf 'Dry run: no build started.\n'; exit 0; fi
if [[ "$variant" == release ]]; then
  echo 'Release must use the single Build + LGPL Relink + Sign job; no unsigned APK is staged as Helys.apk.' >&2
  exit 2
fi
cd "$ROOT/android-project"
"${command[@]}"
stage_artifact "$ROOT/LICENSE.md" "$output_dir/LICENSE.md"
stage_artifact "$ROOT/android-project/$artifact" "$output_dir/Helys.apk"
