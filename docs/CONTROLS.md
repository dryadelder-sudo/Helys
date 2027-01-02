# HELYS control contract — 2026-12-30

## Next release — separate attack from world interaction (2026-12-31)
Maintainer explicitly requires independent Attack and Interact controls on separate buttons; this supersedes earlier contextual primary/secondary attack-interact overlap. Attack triggers combat only (including melee/ranged and existing independent firearm triggers); Interact alone targets NPC conversations, doors, objects and manual ground-item pickup, including FPS crosshair selection. Attack near an NPC, door or loot must not automatically interact; Interact near a monster must never start an attack or fire/cast. Preserve native modal/menu/inventory clicks, automatic pickup policy, spell action, Gatling motor toggles, sniper zoom, independent dual firing and Bottle quick-use. Use shared action routing rather than separate gameplay logic per device. Proposed KBM default: LMB attack / E interact (legacy E; keep RMB independent firearm/zoom as applicable); Android uses separate Fire and Interact touch buttons; physical gamepad uses RT attack and a dedicated rebindable Interact button distinct from RT/LT (proposed R3 click, with LT retained for zoom/secondary fire, no context-dependent interaction fallback. Source check at `803135724553d7e76830cf536ffc7c504eb5ed9c`: `Source/diablo.cpp` L2452–2457 maps L3 to ToggleAutomap; L2519–2525 maps R3 to LeftMouseClick1 (synthetic left click), and L2544–2549 maps Back+R3 to RightMouseClick1. R3 is not free: in gameplay replace its synthetic click with dedicated Interact, preserve mouse-like UI click where needed and Back+R3 combo precedence; keep L3 automap. Verify rebinds, no double dispatch and no accidental attacks; actual remapping pending). Test held attack while moving/aiming past NPC/loot/doors, repeated Interact, simultaneous inputs and focus/modal transitions; actual Android touch and controller acceptance separately. Applies to active FPS and supported 3D views, no re-enable of disabled 2D gameplay view. Planned, not implemented; no build dispatched.

Status: implemented in R14 WIP; portable contract PASS, native compilation and runtime not yet verified. Applies to native 2D, 3D isometric (ISO), and first-person 3D (FPS), on Windows and Android (physical gamepad on either). 3D ISO is a planned mode; implement the same actions when available. Do not fork gameplay logic by renderer or platform.

## Shared action and Gatling motor semantics

- Distinguish manual motor enable/disable, motor spin-up/cadence, trigger held, actual shot, and sniper zoom. A dual Gatling has one independent motor and trigger state per equipped hand. Manual motor toggles latch ON/OFF; no mana debit until actual shots, including Overcharge. A spinning motor alone never fires. Preserve existing firearm cadence, mana and equipment eligibility; no new allowed weapon pairs.
- Without manually enabled motors, mouse trigger actions retain normal individual firing; shared RT/touch Fire automatically spins both cold Gatlings. Every requested cold motor automatically spins up for 500 ms before its first shot; manual pre-spin is optional and eliminates that delay only once ready. No mana is used during spin-up. With one or more manually enabled motors, the primary Fire action shoots only the enabled Gatling(s), after they reach firing readiness. An explicit secondary fire action can still operate its assigned Gatling. Simultaneous input must not cause duplicate shots or debit per hand/tick. Release stops firing without cancelling a latched motor. Clear held inputs and motor latches safely on weapon change/unequip, death, level change and gameplay input suspension/focus loss; never fire through inventory or menu.
- Contextual zoom uses existing weapon/view logic or an appropriate supported zoom in each mode, not a forced camera-mode switch. No UI/renderer claims until verified.

## Windows mouse and keyboard

| Input | Single weapon | Dual Gatling |
| --- | --- | --- |
| Left mouse | Primary fire/attack | Fire left normally; when manual motor(s) enabled, shared fire of enabled Gatlings |
| Right mouse | Sniper zoom / Gatling manual motor toggle / normal secondary action | Fire right independently |
| Left Alt | Optional remappable left motor control | Toggle left motor |
| Right Alt | Optional remappable right motor control | Toggle right motor |

Contextual zoom versus motor must follow equipped weapon and allowed pair, not overwrite unrelated interaction. Both Alt bindings must be rebindable; verify AltGr/platform modifier conflict and menu focus.

## Android touch

- One primary Fire button; dedicated contextual motor/zoom slots appear when appropriate; existing secondary interaction remains. Single Gatling shows one manual ON/OFF slider/switch; dual Gatling exposes two independent compact ON/OFF sliders/switches (left/right) and one common Fire button. Fire routes to selected motors; preserve existing normal firing and secondary interaction when no motor toggle applies. Reuse the same contextual button position for Zoom when that slot has no Gatling motor and the equipped weapon supports zoom (e.g. Sniper). A single Gatling uses one motor control; dual Gatling uses both; no motor/zoom capability means no redundant button. Zoom and motor states must never be conflated. Existing movement/camera, UI selection and spell input remain intact; never change input ownership while a touch is held. Actual layout is to be reviewed using real Android UI screenshots, not mockups.

## Physical gamepad (Xbox naming)

Maintainer requested swapping LT/RT and B/Y from inherited DevX. Original defaults are registered in Source/diablo.cpp: B primary, Y secondary, X spell, A Speedbook/cancel, LB/RB potions, LT character, RT inventory, D-pad alternate movement. Current WIP firearm input is connected to primary and secondary actions. New defaults must use the existing rebindable Padmapper, with contextual routing in gameplay and preserved UI navigation.

| Input | New default |
| --- | --- |
| RT | Primary fire/attack; shared fire of manually enabled Gatlings |
| LT | Context: Sniper zoom when applicable; otherwise Gatling fire when equipped (dual: independent right Gatling); otherwise secondary action/interact |
| B | Inventory |
| Y | Character/statistics |
| X | Active spell |
| A | Speedbook / cancel |
| LB / RB | Existing HP / Mana action |
| Left stick | Movement |
| Right stick | Camera in FPS / inherited view-appropriate function elsewhere |
| D-pad Left / Right | Toggle respective Gatling motor in firearm gameplay context only; left/right remain normal movement/navigation outside that context. Single Gatling exposes its one motor toggle. |
| D-pad Up / Down | Preserve inherited movement/UI behavior unless separately approved |

Maintain inherited menu navigation, controller modifiers, spell selection, inventory item handling, talk/door/item interaction. Explicit LT action priority is zoom > Gatling fire > interaction. In a valid mixed loadout, use equipped weapon context and existing equipment constraints; never introduce a new allowed pair merely for controls. Document any necessary collision-resolution/rebinding decisions, including retained Back/Start combinations, before native implementation.

## Headless acceptance

Use real CPU framebuffer captures, Windows 1920x1080 and Android-style 2400x1080 profiles as initial review sizes (configurable; verify real Android aspect ratios and safe areas). Capture menus, class selection, inventory, HUD and motor OFF/ON/ready/firing states, single/dual Gatling, sniper zoom, with 2D, ISO, FPS per availability. Capture actual platform UI through correct platform input/render route; desktop profile alone is not Android runtime validation. Assert independent motor state, common fire routing, independent LT/secondary fire, no duplicate shot/debit, no mana while only pre-spinning, context switch, focus/menu/unequip clearing, touch concurrent camera/movement/fire, controller navigation and remapping. Verify actual Android and physical-controller device behavior separately. See [HEADLESS.md](HEADLESS.md).

Implementation: [R14 source](https://github.com/dryadelder-sudo/Helys/commit/4c112198f743055b9d22ceaf17895e600ae3e2ab). Two compact ON/OFF motor buttons (original Helys art), slot reuse for zoom, Start+LT on pad as retained interaction when LT is occupied. No new CI/build triggered. 2D zoom uses existing binary magnification; layout and input still require real captures.


### R15 — Android physical keyboard and mouse (2026-12-30)
- Maintainer requested native Android KBM input (USB/Bluetooth). Source [`ff18efbf2d6971d50aee8f82e5411b796c15cc18`](https://github.com/dryadelder-sudo/Helys/commit/ff18efbf2d6971d50aee8f82e5411b796c15cc18) advances WIP from R14. Inherited SDL keyboard and mouse event routing is retained; actual hardware input selects the KBM UI, hides touch overlay, resets stale touch controls; a fresh touch restores touch mode. Android FPS physical pointer capture is independent from logical crosshair/touch/gamepad camera; only requested with active KBM gameplay and focus, released in menus/2D/on focus loss, throttled retry if capture fails. Retain desktop mapped clicks/Alt/right mouse and WASD FPS movement; 2D inherited mouse movement. No OS-level shortcuts intercepted beyond existing SDL. Physical-device switching clears old held firearm inputs/motor latches when leaving touch or starting a new touch session to avoid stuck fire. Existing R14 run #13 remains on its original SHA, not R15. All six Android preflight unittest cases PASS including portable device/capture policy and touch gesture assertions. R15 native/Android compile and real connected USB/Bluetooth device testing pending; no new run dispatched. Next verify pending R14 result, then test R15 exact source and prepare Android build. No Vulkan.

## Next release — KBM parity, firearm audio and viewmodels (2026-12-31)
Maintainer requests legacy KBM parity. See [exact source comparison and open binding conflicts](KBM_AUDIO_PARITY.md); preserve current dual firing and R26 Bottle input. No implementation yet.

## 2027-01-01 source checkpoint
FPS world click is attack-only, E and R3 invoke interaction. R3 retains UI click elsewhere and the existing saved Padmapper action identifier; LT retains applicable firearm secondary action rather than world interaction. Native runtime, controller/touch, and ISO verification pending.

## 2027-01-02 — permanent touch L/R attack pair (supersedes earlier Android layouts)
The inherited four-button diamond retains its original positions and ordinary context actions: right primary/confirm, top secondary/use/pickup, left spell/equip/drop, bottom cancel/back (verified against Kayo-b/DevilutionX1p v1.2 dff4f0c7). Build #10 still had top and left swapped; the layout correction restores them without touching the permanent L/R attack pair. In Helys touch gameplay the primary world action is interaction, never combat; native inventory/character/menu/store handling keeps priority. Two permanent attack circles sit above the diamond, left = inventory left hand, right = inventory right hand. They are never reassigned to interaction, spells, or the opposite hand; unavailable/empty/shield hands and modal/town/paused states consume input without firing. A conventional non-firearm FPS attack uses the actual usable weapon slot and the native attack-only path (including bow/sword with a shield on either side). With no usable weapon, unarmed attacks use a free hand, preferring right if both are free. The legacy native dual-melee action still combines equipment and is right-primary; it is not two independently simulated native swings. The held native action remembers its originating hand, never transfers when the equipment changes, and releases only with that finger or context cancellation. Two fingers may hold both independently; lifting either or leaving its hit circle releases that hand, and re-entry requires a new finger-down. Motor/zoom controls stay separate in a compact row above the attack pair. No duplicate context-interact slot. Existing KBM/controller routing, weapon pair rules, mana/cadence, original assets and save format are unchanged. Physical device layout/gesture acceptance is pending, not inferred from host compilation.
