# Helys

Independent, free and non-commercial mod based on [Kayo-b/DevilutionX1p v1.2](https://github.com/Kayo-b/DevilutionX1p/tree/1.2). Original Sustainable Use License retained; see LICENSE.md and MODIFICATION-NOTICE.txt.

**Android is the primary development platform; Windows x64 is secondary.** One shared repository; no separate Windows fork. Target outputs: Helys.apk and Helys.exe.

## State
Imported software-source layer from the supplied v1.2 archive, pinned to commit dff4f0c735e0af02a150afdf913ea5605876a7b7. This is not a full distributable game or completed asset import: the original checkpoint stays separate, and the overall data/asset set is not yet complete. The supplied SevBox sky asset is included under its separate CC BY-NC-SA 4.0 license; see licenses/sevbox-btsx. No Vulkan integration or build verification has happened yet.

Android CI is manual only: Build + LGPL Relink + Sign. It refuses to run on incomplete source. See [CI build contract](ci/android/README.md). The public certificate is included; the private signing material is never committed. The intended permanent application ID is org.dryadelder.helys (a separate installation from upstream and the old engine).

Original upstream code and notices remain under their existing license; modified files are described in the modification notice. Game data is not included.
