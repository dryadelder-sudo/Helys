/**
 * @file fp/fp_view.hpp
 *
 * First-person view of the live level (software raycaster).
 */
#pragma once

#include "engine/surface.hpp"

namespace devilution::fp {

/** @brief Whether the game view is rendered in first person instead of isometric. */
[[nodiscard]] bool IsFirstPersonActive();

/** @brief Enables FPS; the ordinary 2D toggle is temporarily disabled. */
void ToggleFirstPerson();
/** @brief Retained hooks; the view selector is disabled while FPS-only. */
void DrawViewModeButtons(const Surface &out);
bool SelectViewModeAt(Point position);
/** @brief Switches first person on once it was asked for and the town's models are built. Call once a frame. */
void UpdateFirstPersonActivation();
/** @brief Enables FPS as a normal game starts or loads; before PrepareTown. */
void ApplyStartView();

/**
 * @brief Renders the first-person view of the current level.
 * @param out Buffer covering the game viewport (excluding the bottom panel).
 */
void DrawFirstPersonView(const Surface &out);

} // namespace devilution::fp
