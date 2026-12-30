#pragma once
#include <array>
#include <cstdint>
#include <limits>
#include "two_fronts/rpg_rules.hpp"

namespace devilution::two_fronts::rpg {
using SaveRecord = std::array<std::uint8_t, 20>;
struct SaveValues { Experience xp; Stat bottle; };
constexpr SaveRecord EncodeSave(SaveValues v)
{
    SaveRecord out { 'H', 'R', 'P', 1 };
    const auto energy = static_cast<std::uint64_t>(Positive(v.bottle));
    for (unsigned i = 0; i < 8; ++i) {
        out[4 + i] = static_cast<std::uint8_t>(v.xp >> (8 * i));
        out[12 + i] = static_cast<std::uint8_t>(energy >> (8 * i));
    }
    return out;
}
constexpr bool HasSaveSignature(const SaveRecord &in)
{
    return in[0] == 'H' && in[1] == 'R' && in[2] == 'P';
}
constexpr bool DecodeSave(const SaveRecord &in, SaveValues &out)
{
    if (!HasSaveSignature(in) || in[3] != 1)
        return false;
    std::uint64_t xp = 0, energy = 0;
    for (unsigned i = 0; i < 8; ++i) {
        xp |= static_cast<std::uint64_t>(in[4 + i]) << (8 * i);
        energy |= static_cast<std::uint64_t>(in[12 + i]) << (8 * i);
    }
    if (energy > static_cast<std::uint64_t>(MaxStat))
        return false;
    out = { xp, static_cast<Stat>(energy) };
    return true;
}
constexpr std::uint32_t LegacyXp(Experience xp)
{
    return static_cast<std::uint32_t>(std::min<Experience>(xp, std::numeric_limits<std::uint32_t>::max()));
}
}
