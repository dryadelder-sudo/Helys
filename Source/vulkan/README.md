# HELYS Vulkan infrastructure salvage — staged, not wired

This is an isolated source extraction from archived DevX–Helys Engine, not an enabled renderer. See [NOTICE](NOTICE.md) and [full audit](../../VULKAN_SALVAGE_AUDIT.md). Android-first functionality roadmap remains unchanged.

| Module | Recovered capability |
| --- | --- |
| loader.hpp | Dynamic platform loader, lifetime and entrypoint lookup |
| vk_common.hpp, device_context.hpp | Vulkan instance/device setup, dispatch, graphics-queue validation, destruction |
| native_swapchain.hpp | Android/Win32 surface, acquire/present, image layout/blit and swapchain semaphores |
| resource_policy.hpp, readback_policy.hpp | Bounded buffer growth, memory type choice, dirty upload ranges, timestamp wrap, readback policy |
| memory_upload.hpp | Allocation, SPIR-V module creation, validated mapped uploads and noncoherent flush |
| presentation_contract.hpp | CPU/Vulkan route state, aspect/integer scaling, premultiplied RGBA and item pivot helpers; no bridge |

No source in this directory is currently included by the game targets. No CMake, workflows, input, renderer, game logic, assets, version, signing or native platform setup changed. This does not claim that the Vulkan renderer is ready: texture/material cache, descriptor and graphics/compute pipeline integration, complete synchronization and Kayo geometry/alpha/light contracts remain to extract or implement.

## Tests (portable, manual, no APK or EXE build)

From tree root on Linux:
```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined \
  -I Source/vulkan test/helys_vulkan_infrastructure_test.cpp -ldl -o /tmp/helys-vulkan-infrastructure-test
/tmp/helys-vulkan-infrastructure-test
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined \
  -I Source/vulkan test/helys_vulkan_sdk_test.cpp -ldl -o /tmp/helys-vulkan-sdk-test
/tmp/helys-vulkan-sdk-test
```
Second test requires Vulkan SDK include path if not on compiler default path. No GPU instance/device is created by these tests. The SDK test mocks mapping and flushing; the first checks actual dynamic loader symbol if available. On 2026-12-29 both passed (GCC, UBSan). Host SDK syntax and Android swapchain syntax were checked with KhronosGroup/Vulkan-Headers v1.1.130 and a minimal Android native-window declaration stub; headers and stub used locally only, not bundled. This is NOT NDK/Windows native compilation, driver validation or handset testing.

## Integration gates

- Callers must explicitly destroy GPU resources and surface before device/instance teardown. NativeSwapchain preserves explicit old ownership; it has no automatic destructor because device/instance lifetime is external. No copying. Single graphics+present queue, synchronized one-frame ownership contract; validate semaphore/fence reuse, out-of-date/suboptimal and lost surface, transforms, native window lifetimes and error paths before actual use. Existing HWND/ANativeWindow only; do not create the old child window.
- Maintain separate native index/palette/coverage and RGBA alpha contracts; no CPU-frame bridge. No legacy SceneFrame, old generators, Clay, native UI capture, or legacy build-base ZIP copied.
- Cache layers and shaders tied to the old scene ABI are intentionally not copied. Reuse the independent resource algorithms and design descriptor/material and pipeline caches around Kayo-native inputs later. Do not copy entire Probe.
- Integrate only after the accepted functional checkpoint and explicit authorization. Exercise real platform SDK and validation-layer/device tests before turning the backend on. Android and Windows remain the same tree.

## Teleport Vision shader contract (staged)
`shaders/teleport_vision.glsl` implements the same 2-of-16 Bayer threshold as the CPU FPS renderer. Include it in the wall fragment stage, with the FPS viewport origin and per-surface wall classification. During aim, omit walls from any opaque depth prepass and from coarse occlusion culling; fragment discard must precede color/depth writes (no forced early-fragment depth writes). Keep floor, actors and other surfaces unchanged. Do not enable alpha blending or transparent sorting for this effect. No active Vulkan renderer is present in this branch; standalone shader compilation and source-parity checks are not a GPU framebuffer comparison.
