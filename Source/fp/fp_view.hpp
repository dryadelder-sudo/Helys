/**
 * @file fp/fp_view.hpp
 *
 * First-person view of the live level (software raycaster).
 */
#pragma once

#include "engine/surface.hpp"

namespace devilution::fp {

/** @brief Whether the FPS view has been initialized for gameplay. */
[[nodiscard]] bool IsFirstPersonActive();

/** @brief Enables FPS as a normal game starts or loads; before PrepareTown. */
void ApplyStartView();

/**
 * @brief Renders the first-person view of the current level.
 * @param out Buffer covering the game viewport (excluding the bottom panel).
 */
void DrawFirstPersonView(const Surface &out);

} // namespace devilution::fp
