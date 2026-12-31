#pragma once
#include "two_fronts/rpg_rules.hpp"

namespace devilution::two_fronts::overcharge {
using rpg::Stat;
constexpr int MinStep = 10, MaxStep = 50;
constexpr int Clamp(int step) { return std::clamp(step, MinStep, MaxStep); }
constexpr Stat ManaUnit = 64;
constexpr Stat MeleeBase = ManaUnit;
constexpr Stat BowBase = 2 * ManaUnit;

// A charge is integral in native 1/64 mana units. Round upward so even the
// smallest paid fraction is not free. Overflow saturates rather than wraps.
constexpr Stat CeilScale(Stat base, Stat numerator, unsigned denominator)
{
    const auto scaled = rpg::Scale(base, numerator, denominator);
    return rpg::Add(scaled.value, scaled.remainder != 0 ? 1 : 0);
}
// Native free attacks: 0 -> 10x base cost over the interval 1.0x -> 5.0x.
constexpr Stat FreeAttackCost(Stat base, int step)
{
    return CeilScale(base, Clamp(step) - MinStep, 4);
}
// Attacks already costing mana: 1 -> 10x base cost over the interval.
constexpr Stat ManaAttackCost(Stat base, int step)
{
    return CeilScale(base, 40 + 9 * (Clamp(step) - MinStep), 40);
}
constexpr Stat Damage(Stat raw, int step)
{
    return Clamp(step) == MinStep ? raw : rpg::Scale(raw, Clamp(step), 10).value;
}
constexpr bool CanPay(Stat current, Stat cost, bool noMana)
{
    return cost == 0 || (!noMana && cost > 0 && current >= cost);
}
constexpr bool Pay(Stat &current, Stat &base, Stat cost, bool noMana)
{
    if (!CanPay(current, cost, noMana)) return false;
    current -= cost;
    base = rpg::SignedSub(base, cost);
    return true;
}
constexpr uint32_t WideMissileLegacyTag = 0x31505248U;
constexpr uint32_t MissileSaveTag = 0x484F4300; // HOC + step byte
constexpr uint32_t EncodeMissileStep(int step) { return MissileSaveTag | static_cast<uint32_t>(Clamp(step)); }
constexpr bool IsWideMissileTag(uint32_t encoded) { return encoded == WideMissileLegacyTag || (encoded & 0xFFFFFF00) == MissileSaveTag; }
constexpr int DecodeMissileStep(uint32_t encoded)
{
    const int step = encoded & 0xFF;
    return (encoded & 0xFFFFFF00) == MissileSaveTag && step >= MinStep && step <= MaxStep ? step : MinStep;
}
}
