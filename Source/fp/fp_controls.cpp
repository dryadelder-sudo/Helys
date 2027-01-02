/**
 * @file fp/fp_controls.cpp
 *
 * First-person camera state, free movement and look input.
 *
 * The camera owns a continuous world position. The player's logical tile follows it: whenever the camera
 * centre crosses into a new tile, the player is moved there directly (no walk animation), so monster AI,
 * triggers, lighting and vision keep working on the tile grid exactly as before.
 */
#include "fp/fp_controls.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

#ifdef USE_SDL3
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_timer.h>
#endif

#include "control/control.hpp"
#include "controls/controller_motion.h"
#include "controls/control_mode.hpp"
#include "controls/game_controls.h"
#include "controls/input_device_policy.hpp"
#include "controls/keymapper.hpp"
#include "controls/plrctrls.h"
#include "cursor.h"
#include "diablo.h"
#include "automap.h"
#include "doom.h"
#include "effects.h"
#include "engine/render/scrollrt.h"
#include "fp/fp_combat_policy.hpp"
#include "fp/fp_math.hpp"
#include "fp/fp_free_move.hpp"
#ifndef USE_SDL1
#include "controls/touch/gamepad.h"
#endif
#include "fp/fp_touch_look.hpp"
#include "fp/fp_view.hpp"
#include "fp/fp_teleport_vision.hpp"
#include "fp/fp_raycast.hpp"
#include "engine/path.h"
#include "levels/gendung.h"
#include "spells.h"
#include "game_mode.hpp"
#include "levels/dun_tile_data.hpp"
#include "levels/tile_properties.hpp"
#include "lighting.h"
#include "options.h"
#include "panels/console.hpp"
#include "player.h"
#include "qol/autopickup.h"
#include "qol/stash.h"
#include "utils/display.h"
#include "utils/is_of.hpp"
#include "utils/sdl_compat.h"
#include "utils/ui_fwd.h"

namespace devilution::fp {

namespace {

// Tunables.
constexpr float MoveSpeed = 2.8F;           // tiles per second (original walk is ~2.5 straight, ~3.5 diagonal)
constexpr float CollisionRadius = 0.2F;     // half-size of the camera's collision box, in tiles
constexpr float MouseSensitivity = 0.0025F; // radians per mouse count
constexpr float StickTurnSpeed = 3.0F;      // radians per second at full deflection
constexpr float StickPitchSpeed = 1.5F;     // focal fractions per second at full deflection
constexpr float KeyTurnSpeed = 2.5F;        // radians per second (arrow keys)
constexpr float KeyPitchSpeed = 1.0F;       // focal fractions per second (arrow keys)
constexpr float MaxPitch = 1.25F;        // tan of about 51 degrees up or down
constexpr float StepSoundDistance = 0.9F; // tiles between footstep sounds
constexpr float Pi = 3.14159265F;

ViewState View {};
Point SyncedTile { -1, -1 };
bool MouseCaptured = false;
bool TeleportAiming = false;
SpellID AimSelection = SpellID::Invalid;
SpellType AimSelectionType = SpellType::Invalid;
int AimLevel = -1;
uint32_t LastFrameTicks = 0;
float PendingMouseX = 0;
float PendingMouseY = 0;
float StepDistance = 0;
#ifndef USE_SDL1
TouchLookState TouchLook;
#endif

Vec2 TileCenter(Point tile)
{
	return { static_cast<float>(tile.x) + 0.5F, static_cast<float>(tile.y) + 0.5F };
}

Point TileAt(float x, float y)
{
	return { static_cast<int>(std::floor(x)), static_cast<int>(std::floor(y)) };
}

// The keys polled each frame: by scancode, or in SDL 1.2 (which has none) by key symbol.
#ifdef USE_SDL1
using HeldKey = SDLKey;
constexpr HeldKey KeyForward = SDLK_w, KeyBack = SDLK_s, KeyStrafeLeft = SDLK_a, KeyStrafeRight = SDLK_d, KeySpells = SDLK_t;
constexpr HeldKey KeyTurnLeft = SDLK_LEFT, KeyTurnRight = SDLK_RIGHT, KeyLookUp = SDLK_UP, KeyLookDown = SDLK_DOWN;
#else
using HeldKey = SDL_Scancode;
constexpr HeldKey KeyForward = SDL_SCANCODE_W, KeyBack = SDL_SCANCODE_S, KeyStrafeLeft = SDL_SCANCODE_A, KeyStrafeRight = SDL_SCANCODE_D,
                  KeySpells = SDL_SCANCODE_T;
constexpr HeldKey KeyTurnLeft = SDL_SCANCODE_LEFT, KeyTurnRight = SDL_SCANCODE_RIGHT, KeyLookUp = SDL_SCANCODE_UP, KeyLookDown = SDL_SCANCODE_DOWN;
#endif

bool KeyHeld(HeldKey key)
{
#ifdef USE_SDL1
	return SDL_GetKeyState(nullptr)[key] != 0;
#else
	return SDL_GetKeyboardState(nullptr)[key] != 0;
#endif
}

/** @brief The developer console (debug builds only) is open: it takes the keyboard and the cursor. */
bool ConsoleOpen()
{
#ifdef _DEBUG
	return IsConsoleOpen();
#else
	return false;
#endif
}

/** @brief UI states that need the regular mouse cursor (panels, menus, item on cursor, ...). */
bool NeedsCursor()
{
	return InGameMenu()
	    || IsLeftPanelOpen() || IsRightPanelOpen()
	    || SpellSelectFlag || DropGoldFlag || IsWithdrawGoldOpen || DoomFlag || IsChatActive() || ConsoleOpen()
	    || pcurs >= CURSOR_FIRSTITEM || IsAnyOf(pcurs, CURSOR_IDENTIFY, CURSOR_REPAIR, CURSOR_RECHARGE, CURSOR_OIL, CURSOR_HOURGLASS)
	    || MyPlayerIsDead;
}

/** @brief Keyboard movement is allowed unless text is being typed or a modal menu is up. */
bool KeyboardMovementAllowed()
{
	return !InGameMenu() && !IsChatActive() && !DropGoldFlag && !IsWithdrawGoldOpen && !ConsoleOpen();
}

#ifdef __ANDROID__
bool AndroidRelativeMouseActive()
{
#ifdef USE_SDL3
    return SDL_GetWindowRelativeMouseMode(ghMainWnd);
#else
    return SDL_GetRelativeMouseMode() == SDL_TRUE;
#endif
}

void UpdateAndroidRelativeMouse(bool gameplayLook)
{
    // Keep logical crosshair ownership independent of Android pointer capture.
    // Retry a failed capture at most twice per second; a new request or focus
    // change can retry immediately. SDL's Java layer reclaims on focus gain.
    const bool wanted = controls::PhysicalMouseCapture(gameplayLook,
        ControlDevice == ControlTypes::KeyboardAndMouse, diablo_is_focused());
    static bool previousWanted = false;
    static uint32_t lastAttempt = 0;
    const auto now = static_cast<uint32_t>(SDL_GetTicks());
    const bool changed = previousWanted != wanted;
    previousWanted = wanted;
    if (wanted == AndroidRelativeMouseActive()) return;
    if (wanted && !changed && now - lastAttempt < 500) return;
    lastAttempt = now;
#ifdef USE_SDL3
    SDL_SetWindowRelativeMouseMode(ghMainWnd, wanted);
#else
    SDL_SetRelativeMouseMode(wanted ? SDL_TRUE : SDL_FALSE);
#endif
}
#endif

void SetMouseCapture(bool capture)
{
#ifdef __ANDROID__
    UpdateAndroidRelativeMouse(capture);
#endif
	if (capture == MouseCaptured)
		return;
	MouseCaptured = capture;
	PendingMouseX = 0;
	PendingMouseY = 0;
#if defined(__ANDROID__)
    // Physical capture is handled separately above.
#elif defined(USE_SDL3)
	SDL_SetWindowRelativeMouseMode(ghMainWnd, capture);
#elif defined(USE_SDL1)
	// Grabbed with the cursor hidden, SDL 1.2 reports relative motion past the window's edges.
	SDL_WM_GrabInput(capture ? SDL_GRAB_ON : SDL_GRAB_OFF);
	SDL_ShowCursor(capture ? SDL_DISABLE : SDL_ENABLE);
#else
	SDL_SetRelativeMouseMode(capture ? SDL_TRUE : SDL_FALSE);
#endif
	// The game's cursor logic reads MousePosition; while looking it is pinned to the crosshair.
	const Point center { gnScreenWidth / 2, gnViewportHeight / 2 };
	MousePosition = center;
	if (!capture) {
		// Hand the cursor back in the middle of the view rather than wherever it was left.
#ifndef __ANDROID__
        SDL_WarpMouseInWindow(ghMainWnd, center.x, center.y);
#endif
	}
}

/** @brief Static obstacles for the camera box: solid tiles and solid objects (closed doors, barrels, ...). */
bool IsBlockedForCamera(Point tile)
{
	return !InDungeonBounds(tile) || !IsTileWalkable(tile);
}

/** @brief Whether a tile can become the player's logical tile. */
bool CanEnterTile(Point from, Point to)
{
	if (to == from)
		return true;
	if (IsBlockedForCamera(to))
		return false;
	if (dMonster[to.x][to.y] != 0 && (MyPlayer == nullptr || !MyPlayer->HelysPhaseCanEnter(to)))
		return false;
	if (dPlayer[to.x][to.y] != 0 && PlayerAtPosition(to) != MyPlayer)
		return false;
	// Diagonal steps must not cut corners, same rule as the original pathing.
	if (to.x != from.x && to.y != from.y && !CanStep(from, to))
		return false;
	return true;
}

/** @brief Whether the camera's collision box centred at (x, y) overlaps static obstacles. */
bool BoxHitsWall(float x, float y)
{
	const Point minTile = TileAt(x - CollisionRadius, y - CollisionRadius);
	const Point maxTile = TileAt(x + CollisionRadius, y + CollisionRadius);
	for (int ty = minTile.y; ty <= maxTile.y; ty++) {
		for (int tx = minTile.x; tx <= maxTile.x; tx++) {
			if (IsBlockedForCamera({ tx, ty }))
				return true;
		}
	}
	return false;
}

bool CanOccupy(Point currentTile, float x, float y)
{
	return !BoxHitsWall(x, y) && CanEnterTile(currentTile, TileAt(x, y));
}

/** @brief Moves the player's logical tile without a walk animation (mirrors the end of DoWalk). */
bool HasTransparencyNeighborhood(Point tile)
{
	return tile.x >= 1 && tile.y >= 1 && tile.x < MAXDUNX - 1 && tile.y < MAXDUNY - 1;
}

void MovePlayerToTile(Player &player, Point tile, bool duringRangedAttack = false)
{
	if (duringRangedAttack)
		PlrClrTrans(player.position.tile);
	FixPlrWalkTags(player);
	player.position.tile = tile;
	if (duringRangedAttack)
		player.position.last = tile;
	FixPlayerLocation(player, player._pdir);
	player.occupyTile(tile, false);
	SetPlayerOld(player);
	if (duringRangedAttack)
		PlrDoTrans(tile);
	SyncedTile = tile;
	AutoPickup(player);
}

void UpdateLightOffset(const Player &player)
{
	if (player.lightId == NO_LIGHT || leveltype == DTYPE_TOWN)
		return;
	const Vec2 center = TileCenter(player.position.tile);
	// DoLighting indexes its tables with the offset and only accepts -8 .. 7 (eighths of a tile). The camera can be
	// more than a tile from the player's tile (gliding to a walk step the game took at once), so clamp it.
	auto eighths = [](float d) { return static_cast<int8_t>(std::clamp<long>(std::lround(d * 8.0F), -7, 7)); };
	ChangeLightOffset(player.lightId, { eighths(View.x - center.x), eighths(View.y - center.y) });
}

void ApplyLook(float dt)
{
#ifndef USE_SDL1
	if (NeedsCursor() || !AutomapAllowsTouchLook())
		TouchLook.Suspend();
	const auto touch = TouchLook.TakeDelta();
	View.yaw += touch.yaw;
	View.pitch += touch.pitch;
#endif
	View.yaw += PendingMouseX * MouseSensitivity;
	View.pitch -= PendingMouseY * MouseSensitivity;
	PendingMouseX = 0;
	PendingMouseY = 0;

	if (!NeedsCursor()) {
		View.yaw += rightStickX * StickTurnSpeed * dt;
		View.pitch += rightStickY * StickPitchSpeed * dt;
	}

	// Arrow keys turn and look for keyboard-only play; the automap uses them for scrolling.
	if (!NeedsCursor() && KeyboardMovementAllowed() && !AutomapActive) {
		if (KeyHeld(KeyTurnLeft)) View.yaw -= KeyTurnSpeed * dt;
		if (KeyHeld(KeyTurnRight)) View.yaw += KeyTurnSpeed * dt;
		if (KeyHeld(KeyLookUp)) View.pitch += KeyPitchSpeed * dt;
		if (KeyHeld(KeyLookDown)) View.pitch -= KeyPitchSpeed * dt;
	}

	View.yaw = std::remainder(View.yaw, 2.0F * Pi);
	View.pitch = std::clamp(View.pitch, -MaxPitch, MaxPitch);
}

/** @brief Desired movement in camera space: x = strafe right, y = forward, magnitude <= 1. */
Vec2 ReadMoveInput()
{
	Vec2 move { 0, 0 };

	if (KeyboardMovementAllowed()) {
		if (KeyHeld(KeyForward)) move.y += 1;
		if (KeyHeld(KeyBack)) move.y -= 1;
		if (KeyHeld(KeyStrafeRight)) move.x += 1;
		if (KeyHeld(KeyStrafeLeft)) move.x -= 1;
	}

    if (!IsMovementHandlerActive() && !InGameMenu() && !PadMenuNavigatorActive && !PadHotspellMenuActive) {
#ifndef USE_SDL1
        if (ControlMode == ControlTypes::VirtualGamepad && VirtualGamepadState.isActive) {
            const auto &pad = VirtualGamepadState.directionPad;
            const auto analog = FreeMoveAnalog(float(pad.position.x-pad.area.position.x),
                float(pad.area.position.y-pad.position.y), float(pad.area.radius));
            move.x += analog.x;
            move.y += analog.y;
        } else
#endif
        {
            move.x += leftStickX;
            move.y += leftStickY;
            const AxisDirection dpad = GetLeftStickOrDpadDirection(true);
            if (leftStickX == 0 && leftStickY == 0) {
                if (dpad.x == AxisDirectionX_RIGHT) move.x += 1;
                if (dpad.x == AxisDirectionX_LEFT) move.x -= 1;
                if (dpad.y == AxisDirectionY_UP) move.y += 1;
                if (dpad.y == AxisDirectionY_DOWN) move.y -= 1;
            }
        }
    }

    return FreeMoveUnit(move);
}

void ApplyMovement(Player &player, float dt)
{
	const Vec2 input = ReadMoveInput();
	if (input.x == 0 && input.y == 0)
		return;
	// The current native ranged predicate recognises bows. The firearms port
	// must extend that native predicate before enabling custom guns.
	const bool rangedMovement = FpsRangedMovementAllowed(IsMouseLookActive(), gbIsMultiplayer,
	    leveltype == DTYPE_TOWN, player._pmode == PM_RATTACK, player.UsesRangedWeapon() || player.HasFirearm(),
	    !player.hasNoLife() && !MyPlayerIsDead, player._pLvlChanging,
	    AutomapActive || PadMenuNavigatorActive || PadHotspellMenuActive, PauseMode != 0);
	if (player._pmode != PM_STAND && !rangedMovement)
		return;

	const float cosYaw = std::cos(View.yaw);
	const float sinYaw = std::sin(View.yaw);
	// Forward is (cos, sin); right is the forward vector rotated +90 degrees in a y-down world.
	const float dx = (cosYaw * input.y - sinYaw * input.x) * MoveSpeed * dt;
	const float dy = (sinYaw * input.y + cosYaw * input.x) * MoveSpeed * dt;

    const float startX = View.x;
    const float startY = View.y;
    // Small integration steps avoid tunnelling and retain the accepted axis
    // when the other meets a corner. Occupancy changes only on crossing.
    const int steps = std::max(1, int(std::ceil(std::hypot(dx, dy) / (CollisionRadius / 2))));
    for (int step = 0; step < steps; ++step) {
        auto advance = [&](float x, float y) {
            const Point current = player.position.tile;
            const Point next = TileAt(x, y);
            if (!CanOccupy(current, x, y)) return;
            if (next != current && rangedMovement && (!HasTransparencyNeighborhood(current)
                || !HasTransparencyNeighborhood(next) || !PosOkPlayer(player, next))) return;
            View.x = x;
            View.y = y;
            if (next != current) MovePlayerToTile(player, next, rangedMovement);
        };
        advance(View.x + dx / steps, View.y);
        advance(View.x, View.y + dy / steps);
    }

	StepDistance += std::hypot(View.x - startX, View.y - startY);
	if (StepDistance >= StepSoundDistance) {
		StepDistance = 0;
		if (*GetOptions().Audio.walkingSound)
			PlaySfxLoc(SfxID::Walk, player.position.tile);
	}
}

/**
 * Walks the game starts itself (clicking an item or a monster) are taken over so they go at the first-person speed:
 * the player glides continuously at MoveSpeed while occupancy follows the fractional position.
 * The rest of the native path and its action are held back until arrival.
 */
struct HeldWalk {
	bool active = false;
    Vec2 goal {};
	std::array<int8_t, MaxPathLengthPlayer> path {};
	action_id action = ACTION_NONE;
	std::array<int, 4> params {};
};
HeldWalk Held;

void TakeOverWalk(Player &player)
{
	const Point target = player.position.future;
	const Direction dir = player._pdir;
	std::copy(std::begin(player.walkpath), std::end(player.walkpath), Held.path.begin());
	Held.action = player.destAction;
	Held.params = { player.destParam1, player.destParam2, player.destParam3, player.destParam4 };
	Held.active = true;
	player.walkpath[0] = WALK_NONE;
	player.destAction = ACTION_NONE;
	StartStand(player, dir);
    if (InDungeonBounds(target) && target != player.position.tile) {
        Held.goal = TransferCellFraction({View.x, View.y}, float(target.x), float(target.y));
        if (!CanOccupy(player.position.tile, Held.goal.x, Held.goal.y))
            Held.goal = TransferCellFraction({View.x, View.y}, float(target.x), float(target.y), CollisionRadius);
        if (!CanOccupy(player.position.tile, Held.goal.x, Held.goal.y))
            Held.goal = TileCenter(target);
    } else {
        Held.goal = {View.x, View.y};
    }
}

/** @returns whether the camera is still on its way to the player's tile */
bool GlideToHeldStep(Player &player, float dt)
{
    const Vec2 goal = Held.goal;
    const float dx = goal.x - View.x;
    const float dy = goal.y - View.y;
    const float distance = std::hypot(dx, dy);
    const float step = std::min(distance, MoveSpeed * dt);
    if (distance > 0) {
        const float x = distance <= step ? goal.x : View.x + dx / distance * step;
        const float y = distance <= step ? goal.y : View.y + dy / distance * step;
        const Point current = player.position.tile;
        if (!CanOccupy(current, x, y)) {
            // Path became obstructed. Never glide through a blocking tile.
            Held.active = false;
            player.walkpath[0] = WALK_NONE;
            player.destAction = ACTION_NONE;
            return false;
        }
        View.x = x;
        View.y = y;
        const Point next = TileAt(x, y);
        if (next != current) MovePlayerToTile(player, next);
        StepDistance += step;
        if (StepDistance >= StepSoundDistance) {
            StepDistance = 0;
            if (*GetOptions().Audio.walkingSound) PlaySfxLoc(SfxID::Walk, player.position.tile);
        }
        if (distance > step) return true;
    }

	// Arrived: hand the rest of the path and the action back to the game.
	std::copy(Held.path.begin(), Held.path.end(), std::begin(player.walkpath));
	player.destAction = Held.action;
	player.destParam1 = Held.params[0];
	player.destParam2 = Held.params[1];
	player.destParam3 = Held.params[2];
	player.destParam4 = Held.params[3];
	Held.active = false;
	return false;
}

void ApplyFacing(Player &player)
{
	if (player._pmode != PM_STAND)
		return;
	const Direction facing = GetCameraFacingDirection();
	if (facing != player._pdir)
		StartStand(player, facing);
}

} // namespace

const ViewState &GetViewState()
{
	return View;
}

Direction GetCameraFacingDirection()
{
    return YawToDirection(View.yaw);
}

void ResetViewState()
{
	CancelTeleportVision();
	Held.active = false;
	const Player &player = *MyPlayer;
	const Vec2 center = TileCenter(player.position.tile);
	View = { center.x, center.y, DirectionToYaw(player._pdir), 0 };
	SyncedTile = player.position.tile;
	LastFrameTicks = 0;
	StepDistance = 0;
#ifndef USE_SDL1
	TouchLook.Suspend();
#endif
}

bool IsMouseLookActive()
{
	return IsFirstPersonActive() && !NeedsCursor();
}

#ifndef USE_SDL1
bool HandleTouchLook(const SDL_Event &event, bool allowed, bool inViewport)
{
	TouchPhase phase;
	switch (event.type) {
	case SDL_EVENT_FINGER_DOWN: phase = TouchPhase::Down; break;
	case SDL_EVENT_FINGER_MOTION: phase = TouchPhase::Motion; break;
	case SDL_EVENT_FINGER_UP: phase = TouchPhase::Up; break;
	default: return false;
	}
	const auto &finger = event.tfinger;
#ifdef USE_SDL3
	return TouchLook.Handle(phase, finger.touchID, finger.fingerID, finger.x, finger.y, allowed, inViewport);
#else
	return TouchLook.Handle(phase, finger.touchId, finger.fingerId, finger.x, finger.y, allowed, inViewport);
#endif
}

void ResetTouchLook()
{
	TouchLook.Reset();
}
#endif

bool HandleEvent(const SDL_Event &event)
{
	if (!IsFirstPersonActive())
		return false;

	switch (event.type) {
	case SDL_EVENT_MOUSE_MOTION:
		if (!MouseCaptured)
            return false;
#ifdef __ANDROID__
        // The first physical mouse event may still be absolute while SDL
        // obtains pointer capture. Do not turn the camera by that delta.
        if (!AndroidRelativeMouseActive())
            return true;
#endif
        PendingMouseX += static_cast<float>(event.motion.xrel);
		PendingMouseY += static_cast<float>(event.motion.yrel);
		return true;
	case SDL_EVENT_MOUSE_BUTTON_DOWN:
	case SDL_EVENT_MOUSE_BUTTON_UP:
		// Clicks go through the regular handlers; see PinMouseToCrosshair().
		return false;
	case SDL_EVENT_KEY_DOWN:
	case SDL_EVENT_KEY_UP: {
		if (!KeyboardMovementAllowed())
			return false;
#ifdef USE_SDL3
		const HeldKey key = event.key.scancode;
		const bool repeat = event.key.repeat;
#elif defined(USE_SDL1)
		const HeldKey key = event.key.keysym.sym;
		const bool repeat = false; // the game turns no key repeat on in SDL 1.2
#else
		const HeldKey key = event.key.keysym.scancode;
		const bool repeat = event.key.repeat != 0;
#endif
		if (IsAnyOf(key, KeyForward, KeyStrafeLeft, KeyBack, KeyStrafeRight))
			return true; // polled in ProcessFrame
		if (key == KeySpells) {
			// The Speedbook lives on S in iso; give it a first-person home.
			if (event.type == SDL_EVENT_KEY_DOWN && !repeat) {
				const uint32_t speedbookKey = GetOptions().Keymapper.KeyForAction("DisplaySpells");
				if (speedbookKey != SDLK_UNKNOWN)
					KeymapperPress(static_cast<SDL_Keycode>(speedbookKey));
			}
			return true;
		}
		return false;
	}
	default:
		return false;
	}
}

bool TeleportVisionActive()
{
    return TeleportAiming && IsFirstPersonActive() && MyPlayer != nullptr
        && !MyPlayer->hasNoLife() && MyPlayer->_pRSpell == AimSelection
        && MyPlayer->_pRSplType == AimSelectionType && currlevel == AimLevel
        && !NeedsCursor() && !AutomapActive && PauseMode == 0;
}

void BeginTeleportVision()
{
    if (!IsFirstPersonActive() || MyPlayer == nullptr) return;
    AimSelection = MyPlayer->_pRSpell;
    AimSelectionType = MyPlayer->_pRSplType;
    AimLevel = currlevel;
    TeleportAiming = true;
}

bool CancelTeleportVision()
{
    const bool wasAiming = TeleportAiming;
    TeleportAiming = false;
    return wasAiming;
}

TeleportAimTarget GetTeleportAimTarget()
{
    TeleportAimTarget target;
    if (!TeleportVisionActive()) return target;
    const Projection proj = GetProjection();
    const float slope = proj.rowSlope(proj.height / 2);
    if (!(slope < 0)) return target;
    const float depth = EyeHeight / -slope;
    if (depth > TeleportPickDistance) return target;
    const Vec2 ray = proj.columnRay(proj.width / 2);
    const Point tile = TileAt(proj.pos.x + ray.x * depth, proj.pos.y + ray.y * depth);
    if (!InDungeonBounds(tile)) return target;
    target.requested = tile;
    // Use the exact native AddTeleport search (including its 5-tile fallback).
    target.exact = PosOkPlayer(*MyPlayer, tile);
    target.destination = FindClosestValidPosition(
        [](Point p) { return PosOkPlayer(*MyPlayer, p); }, tile, 0, 5);
    return target;
}

void ProcessFrame()
{
    if (TeleportAiming && !TeleportVisionActive()) CancelTeleportVision();
	if (!IsFirstPersonActive()) {
#ifndef USE_SDL1
		TouchLook.Suspend();
#endif
		SetMouseCapture(false);
		return;
	}

	const uint32_t now = SDL_GetTicks();
	const float dt = LastFrameTicks == 0 ? 0.0F : std::min(static_cast<float>(now - LastFrameTicks) / 1000.0F, 0.1F);
	LastFrameTicks = now;

	SetMouseCapture(!NeedsCursor());
	ApplyLook(dt);

	Player &player = *MyPlayer;
	if (player.isWalking() && player._pmode != PM_DEATH) {
		// Movement started by the game itself (walking to an item or a monster): at the first-person speed.
		TakeOverWalk(player);
	}
	if (Held.active) {
		const Vec2 input = ReadMoveInput();
		if (input.x != 0 || input.y != 0 || player.position.tile != SyncedTile || player._pmode != PM_STAND) {
			Held.active = false; // the player took over: drop the rest of the path
		} else {
			if (GlideToHeldStep(player, dt)) {
				ApplyFacing(player);
				UpdateLightOffset(player);
				return;
			}
		}
	}
    if (player.position.tile != SyncedTile) {
        // Native simulation relocations still choose tiles. Keep the existing
        // fractional world position on arrival where the collision box fits.
        auto target = TransferCellFraction({View.x, View.y}, float(player.position.tile.x),
            float(player.position.tile.y));
        if (!CanOccupy(player.position.tile, target.x, target.y))
            target = TransferCellFraction({View.x, View.y}, float(player.position.tile.x), float(player.position.tile.y), CollisionRadius);
        if (!CanOccupy(player.position.tile, target.x, target.y))
            target = TileCenter(player.position.tile);
        View.x = target.x;
        View.y = target.y;
        SyncedTile = player.position.tile;
    }

	ApplyMovement(player, dt);
	ApplyFacing(player);
	UpdateLightOffset(player);
}

void SetViewAngles(float yaw, float pitch)
{
	View.yaw = std::remainder(yaw, 2.0F * Pi);
	View.pitch = std::clamp(pitch, -MaxPitch, MaxPitch);
}

bool TeleportPlayer(Point tile)
{
	Player &player = *MyPlayer;
	if (!InDungeonBounds(tile) || !IsTileWalkable(tile) || dMonster[tile.x][tile.y] != 0 || player._pmode != PM_STAND)
		return false;
	MovePlayerToTile(player, tile);
	const Vec2 center = TileCenter(tile);
	View.x = center.x;
	View.y = center.y;
	return true;
}

void PinMouseToCrosshair()
{
	if (MouseCaptured)
		MousePosition = { gnScreenWidth / 2, gnViewportHeight / 2 };
}

void ReleaseInput()
{
	CancelTeleportVision();
	ClearHelysFirearmInput();
#ifndef USE_SDL1
	TouchLook.Suspend();
#endif
	SetMouseCapture(false);
}

} // namespace devilution::fp
