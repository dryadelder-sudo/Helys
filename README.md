# HELYS — Android Vulkan

HELYS is an independent mod project with a Vulkan-based rendering layer. This repository is not a GitHub fork or a mirror of upstream.

## Upstream reference

- KAYO-B: [Kayo-b/DevilutionX1p](https://github.com/Kayo-b/DevilutionX1p)
- Initial reference: [v1.2](https://github.com/Kayo-b/DevilutionX1p/tree/v1.2)
- Keep upstream attribution and applicable license notices when using authorized code. Game data and third-party assets are not included here.

## Development roadmap

1. Establish the upstream rendering baseline and identify native render passes.
2. Implement the HELYS Vulkan backend at the rendering boundary, without a parallel world generator.
3. Complete and verify 3D isometric rendering and platform input before feature migration.
4. Migrate original HELYS enhancements, equipment, classes, effects and controls from the archived project as individually testable changes.
5. Keep shared rendering behavior synchronized across Android and Windows.

## Project references

- Legacy archive: [DevilutionX-Helys-Engine](https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine)
- Other platform: [Helys-Windows-Vulkan](https://github.com/dryadelder-sudo/Helys-Windows-Vulkan)

Status: planning and upstream reference only. No engine implementation or runnable build has been published yet.
