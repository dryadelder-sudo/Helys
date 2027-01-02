#pragma once
#include <algorithm>
#include <cmath>

#include "fp/fp_math.hpp"

namespace devilution::fp {
// Unlike the legacy eight-way virtual D-pad flags, preserve direction and
// radial displacement. Small touch jitter is filtered by a radial deadzone.
inline Vec2 FreeMoveAnalog(float x, float y, float radius)
{
    if (radius <= 0) return {0, 0};
    const float distance = std::hypot(x, y);
    constexpr float deadzone = 0.12F;
    if (distance <= radius * deadzone) return {0, 0};
    const float magnitude = std::min(1.0F, (distance / radius - deadzone) / (1.0F - deadzone));
    return {magnitude * x / distance, magnitude * y / distance};
}

inline Vec2 FreeMoveUnit(Vec2 v)
{
    const float magnitude = std::hypot(v.x, v.y);
    return magnitude > 1.0F ? Vec2 {v.x / magnitude, v.y / magnitude} : v;
}

// Preserve the fraction within a cell rather than re-centering on a native
// knockback or path step. At a wall callers may safely use a centred fallback.
inline Vec2 TransferCellFraction(Vec2 previous, float tileX, float tileY, float radius = 0.0F)
{
    return {tileX + std::clamp(previous.x - std::floor(previous.x), radius, 1.0F-radius),
        tileY + std::clamp(previous.y - std::floor(previous.y), radius, 1.0F-radius)};
}
} // namespace devilution::fp
