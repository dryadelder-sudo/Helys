#pragma once

namespace devilution::fp {

// Keep native attack animation and target authoritative. Only local FPS
// ranged attacks may move; the other action modes keep their native locks.
constexpr bool FpsRangedMovementAllowed(bool mouseLook, bool multiplayer,
    bool town, bool rangedAttack, bool rangedWeapon, bool alive,
    bool changingLevel, bool uiBlocked, bool paused)
{
	return mouseLook && !multiplayer && !town && rangedAttack && rangedWeapon
	    && alive && !changingLevel && !uiBlocked && !paused;
}

} // namespace devilution::fp
