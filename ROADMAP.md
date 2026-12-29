# HELYS roadmap

- Phase 0: establish and device-test HELYS 0.0 from supplied Kayo-b v1.2, preserving existing authorized geometry and rendering, excluding the external Daggerfall weapon path. One signed ARM64 job with independent LGPL relink. No Windows dispatch yet.
- Phase 1: connect Vulkan to Kayo-b rendering passes directly, not a renderer bridge or old-engine replacement. Verify existing scene generation, lighting, geometry and controls before feature work.
- Phase 2: finish 3D ISO, native tile movement, FPS free movement and shared world. Device-test the rendering and interactions.
- Phase 3: migrate original Helys features in staged, verified increments (weapons, Horizon, original armor/thrusters, lights, liquids and stairs as applicable). Preserve native gameplay authority, assets/licensing and save compatibility.
- Secondary: Windows x64 from the same repo, `Helys.exe`; Android `Helys.apk` remains primary. Archive only maintainer-accepted checkpoints with the exact source/docs/builds once Drive backups resume.
