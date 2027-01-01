#pragma once
#include <array>
#include <optional>
#include "engine/point.hpp"

namespace devilution::fp {
// The mask is screen-local, top-left origin, 2 of 16 samples survive.
// All walls share the mask, so multiple walls cannot fill one another's holes.
constexpr int TeleportWallBayer[4][4] = {
    {0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}
};
constexpr int TeleportWallSamples = 2;
constexpr bool KeepTeleportWallPixel(bool active, int x, int y)
{
    return !active || TeleportWallBayer[y & 3][x & 3] < TeleportWallSamples;
}
constexpr float TeleportPickDistance = 24.0F; // existing FPS pick limit
struct TeleportAimTarget {
    std::optional<Point> requested;
    std::optional<Point> destination;
    bool exact = false;
};
bool TeleportVisionActive();
void BeginTeleportVision();
bool CancelTeleportVision();
TeleportAimTarget GetTeleportAimTarget();
} // namespace devilution::fp
