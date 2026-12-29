# Legacy HELYS Vulkan infrastructure — attribution

DevX – Helys Engine, original project contributions 2026.
Maintainer: Dryadelder (dryadelder-sudo).
Source: https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/tree/33bbba1d7406d0711524e200b9f7a58177716614
Original notice: https://github.com/dryadelder-sudo/DevilutionX-Helys-Engine/blob/33bbba1d7406d0711524e200b9f7a58177716614/HELYS-NOTICE.txt

Redistributions containing Helys Engine contributions, whether in source or binary form, must retain this attribution notice and the applicable license notices. Modified versions must clearly identify modifications. Upstream and third-party components retain their respective authorship and licenses. This notice applies only to Helys-specific contributions to the extent of the rights the maintainer may license. It does not replace or impose additional restrictions on independent upstream or third-party components.

2026-12-29 HELYS modifications: isolated the Vulkan loader, device creation, swapchain, memory policy, dirty-range detection, GPU timestamps and selected presentation contracts from the legacy renderer into independent modules. Removed bridge routing; added bounded inputs and portable tests. No old world, scene, assets, shader ABI or gameplay copied. Existing HELYS LICENSE.md and credits remain applicable. No Vulkan SDK or third-party source bundled.
