#pragma once
#include <algorithm>
#include <array>
namespace devilution::two_fronts::hud {
inline constexpr std::array<int, 20> GodlikeMappings {
    21000, 21001, 21002, 21003, 21004, 21005, 21006, 21007, 21008, 21009,
    21010, 21011, 21012, 21013, 21014, 21030, 21031, 21032, 21039, 21041
};
constexpr bool IsGodlikeMapping(int mapping)
{
    for (const int candidate : GodlikeMappings) {
        if (candidate == mapping) return true;
    }
    return false;
}
constexpr int StepAt(int x, int left, int width)
{
    return 10 + (std::clamp(x - left, 0, width) * 40 + width / 2) / width;
}
constexpr int TrackPosition(int step, int width)
{
    return ((std::clamp(step, 10, 50) - 10) * width + 20) / 40;
}
}
