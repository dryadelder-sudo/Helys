#pragma once

#include <algorithm>
#include <cstdint>
#include <limits>
#include <string>

namespace devilution::two_fronts::rpg {

// Resource values use the caller's fixed-point units. Ratings are integral
// percentage points except regeneration, which uses thousandths of a percent.
using Stat = std::int64_t;
using Experience = std::uint64_t;
using Level = std::uint32_t;
constexpr Stat MaxStat = std::numeric_limits<Stat>::max();
constexpr Experience MaxExperience = std::numeric_limits<Experience>::max();
// Exact floor(xp * max(0, 10 + delta) / 10), saturated at uint64.
constexpr Experience ScaleExperience(Experience xp, int delta)
{
    const auto factor = static_cast<Experience>(std::max<std::int64_t>(0, 10 + static_cast<std::int64_t>(delta)));
    const auto whole = factor != 0 && xp / 10 > MaxExperience / factor ? MaxExperience : (xp / 10) * factor;
    const auto remainder = ((xp % 10) * factor) / 10;
    return remainder > MaxExperience - whole ? MaxExperience : whole + remainder;
}
constexpr Experience GainExperience(Experience current, Experience amount, Experience cap)
{
    current = std::min(current, cap);
    return current + std::min(amount, cap - current);
}
// Monster rewards are unsigned through table loading, difficulty bonuses,
// unique bonuses and party distribution. Never wrap to a smaller reward.
constexpr Experience MultiplyExperience(Experience value, Experience factor)
{
    return factor != 0 && value > MaxExperience / factor ? MaxExperience : value * factor;
}
constexpr Experience MonsterExperience(Experience base, unsigned difficultyMultiplier, bool unique)
{
    if (difficultyMultiplier > 1)
        base = MultiplyExperience(GainExperience(base, 1000, MaxExperience), difficultyMultiplier);
    return unique ? MultiplyExperience(base, 2) : base;
}
constexpr std::uint32_t PercentScale = 100000;

constexpr Stat MinStat = std::numeric_limits<Stat>::min();
constexpr Stat SignedAdd(Stat a, Stat b)
{
    if (b > 0 && a > MaxStat - b) return MaxStat;
    if (b < 0 && a < MinStat - b) return MinStat;
    return a + b;
}
constexpr Stat SignedSub(Stat a, Stat b)
{
    if (b > 0 && a < MinStat + b) return MinStat;
    if (b < 0 && a > MaxStat + b) return MaxStat;
    return a - b;
}
// Exact bounded gauge, without multiplying a potentially INT64_MAX resource
// by the display width. Search integer pixel thresholds instead.
constexpr int Gauge(Stat value, Stat maximum, int width, bool nearest = false)
{
    if (maximum <= 0 || value <= 0 || width <= 0) return 0;
    if (value >= maximum) return width;
    const auto divisor = static_cast<std::uint64_t>(width) * (nearest ? 2 : 1);
    const auto m = static_cast<std::uint64_t>(maximum);
    const auto v = static_cast<std::uint64_t>(value);
    unsigned low = 0, high = static_cast<unsigned>(width);
    while (low < high) {
        const unsigned mid = low + (high - low + 1U) / 2U;
        const auto numerator = static_cast<std::uint64_t>(mid) * (nearest ? 2 : 1) - (nearest ? 1 : 0);
        const auto remainder = (m % divisor) * numerator;
        const auto threshold = (m / divisor) * numerator + remainder / divisor + (remainder % divisor != 0);
        if (v >= threshold) low = mid;
        else high = mid - 1U;
    }
    return static_cast<int>(low);
}
constexpr Stat Positive(Stat x) { return std::max<Stat>(0, x); }
constexpr Stat Add(Stat a, Stat b)
{
    a = Positive(a); b = Positive(b);
    return b > MaxStat - a ? MaxStat : a + b;
}
constexpr Stat Multiply(Stat a, Stat b)
{
    a = Positive(a); b = Positive(b);
    return a != 0 && b > MaxStat / a ? MaxStat : a * b;
}
struct Scaled { Stat value; std::uint32_t remainder; };
// Exact floor(a*b/divisor) plus fractional remainder, without relying on
// compiler-specific 128-bit types; divisor must be nonzero. Saturation is
// explicit at the 64-bit resource ceiling, never signed overflow.
constexpr Scaled Scale(Stat a, Stat b, std::uint32_t divisor, std::uint32_t carry = 0)
{
    if (divisor == 0) return {0, 0};
    a = Positive(a); b = Positive(b);
    const auto r = static_cast<std::uint64_t>(a % divisor);
    const auto fraction = r * static_cast<std::uint64_t>(b % divisor);
    const auto f = fraction + (carry % divisor); // <= (2^32-1)^2 + (2^32-2)
    const Stat whole = Add(Add(Multiply(a / divisor, b), Multiply(static_cast<Stat>(r), b / divisor)), static_cast<Stat>(f / divisor));
    return {whole, whole == MaxStat ? 0U : static_cast<std::uint32_t>(f % divisor)};
}
// Signed exact multiply/divide, including negative affixes and INT64_MIN.
constexpr Stat SignedScale(Stat a, Stat b, std::uint32_t divisor = 1)
{
    if (divisor == 0) return 0;
    const bool negative = (a < 0) != (b < 0);
    const auto magnitude = [](Stat v) -> std::uint64_t { return v < 0 ? std::uint64_t(0) - static_cast<std::uint64_t>(v) : static_cast<std::uint64_t>(v); };
    const auto x = magnitude(a), y = magnitude(b);
    const auto cap = static_cast<std::uint64_t>(MaxStat) + (negative ? 1 : 0);
    const auto mul = [cap](std::uint64_t u, std::uint64_t v) { return u != 0 && v > cap / u ? cap : u * v; };
    const auto add = [cap](std::uint64_t u, std::uint64_t v) { return v > cap - u ? cap : u + v; };
    const auto result = add(add(mul(x / divisor, y), mul(x % divisor, y / divisor)), (x % divisor) * (y % divisor) / divisor);
    if (!negative) return static_cast<Stat>(result);
    return result == static_cast<std::uint64_t>(MaxStat) + 1 ? MinStat : -static_cast<Stat>(result);
}
constexpr Stat DamageWithBonuses(Stat base, Stat percent, Stat flat, Stat attribute)
{
    return Positive(SignedAdd(SignedAdd(SignedAdd(base, SignedScale(base, percent, 100)), flat), attribute));
}
constexpr Stat Percent(Stat value, Stat rating) { return Scale(value, rating, 100).value; }

// Exact floor(value * numerator / denominator) for a bounded 64-bit ratio.
// Each intermediate remainder is below denominator before doubling/addition,
// so uint64_t suffices even when denominator is INT64_MAX.
constexpr Stat ScaleWideRatio(Stat value, Stat numerator, Stat denominator)
{
    if (value <= 0 || numerator <= 0 || denominator <= 0) return 0;
    if (numerator >= denominator) return value;
    const auto d = static_cast<std::uint64_t>(denominator);
    const auto n = static_cast<std::uint64_t>(numerator);
    const auto v = static_cast<std::uint64_t>(value);
    std::uint64_t q = 0, r = 0;
    for (int bit = 62; bit >= 0; --bit) {
        q *= 2;
        r *= 2;
        if (r >= d) { r -= d; ++q; }
        if ((v >> bit) & 1U) {
            r += n;
            if (r >= d) { r -= d; ++q; }
        }
    }
    return static_cast<Stat>(q);
}

struct SacrificeResult { Stat hpCost; Stat manaGain; Stat bottleGain; unsigned rechargeBasisPoints; };
// Reserve one full HP (64 fixed-point units). The energy yield is exact
// down to the resource unit; basis points are diagnostic only. Overflow
// goes directly to the bottle, never back into the sacrificed HP.
// Bottle overflow is capped at half maximum mana and 90% of HP paid.
// Refilling the sacrificed HP from that overflow alone must lose energy.
constexpr SacrificeResult UltimateSacrifice(Stat hp, Stat maxHp, Stat mana, Stat maxMana, Stat bottleSpace = 0)
{
    if (maxHp <= 0 || hp <= 64 || maxMana <= 0) return {0, 0, 0, 0};
    const Stat target = maxHp / 2;
    const Stat paid = std::min(target, hp - 64);
    if (paid == 0) return {0, 0, 0, 0};
    const Stat numerator = paid == target ? maxHp : paid * 2;
    const Stat generated = ScaleWideRatio(maxMana, numerator, maxHp);
    const Stat manaGain = std::min(generated, maxMana - std::min(Positive(mana), maxMana));
    const Stat overflow = generated - manaGain;
    const Stat transferable = std::min({overflow, maxMana / 2, Percent(paid, 90)});
    const Stat bottleGain = std::min(transferable, Positive(bottleSpace));
    if (manaGain == 0 && bottleGain == 0) return {0, 0, 0, 0};
    return {paid, manaGain, bottleGain, static_cast<unsigned>(ScaleWideRatio(10000, numerator, maxHp))};
}
// Helys single-player progression and combat policy.
constexpr Stat BaseAttributeCap = 6'000'000'000LL;
// Native packed item wValue is uint16_t. Keep stack and inventory sums
// lossless in both native pack and the wider save format.
constexpr int HelysGoldStackCap = 65535;
static_assert(static_cast<Stat>(HelysGoldStackCap) * 40 < std::numeric_limits<int>::max());
constexpr Level TechnicalLevelCap = 2147483647;
constexpr Experience NormalClearExperience = 2279920;
constexpr Experience PostNormalLevelCost = NormalClearExperience * 3 / 25;
constexpr Experience ExperienceForLevel(Level level)
{
    if (level <= 1) return 0;
    if (level <= 25) {
        const auto n = static_cast<Experience>(level - 1);
        return NormalClearExperience * n * n * n / (24 * 24 * 24);
    }
    return NormalClearExperience + (static_cast<Experience>(level) - 25) * PostNormalLevelCost;
}
constexpr Level LevelForExperience(Experience xp)
{
    if (xp >= NormalClearExperience) {
        const auto extra = (xp - NormalClearExperience) / PostNormalLevelCost;
        return static_cast<Level>(25 + std::min<Experience>(extra, TechnicalLevelCap - 25));
    }
    Level lo = 1, hi = 25;
    while (lo < hi) {
        const auto mid = lo + (hi - lo + 1) / 2;
        if (xp >= ExperienceForLevel(mid)) lo = mid;
        else hi = mid - 1;
    }
    return lo;
}
constexpr unsigned FixedDifficultyCount = 8;
constexpr Stat DifficultyStatMultiplier(unsigned difficulty)
{
    return difficulty == 0 ? 1 : 3 * (1LL << (std::min(difficulty, FixedDifficultyCount - 1) - 1));
}
constexpr Stat DifficultyHpMultiplier(unsigned difficulty)
{
    return 1LL << (2 * std::min(difficulty, FixedDifficultyCount - 1));
}
constexpr Experience FixedMonsterExperience(Experience base, unsigned difficulty, bool unique)
{
    return MultiplyExperience(MultiplyExperience(base, DifficultyStatMultiplier(difficulty)), unique ? 2 : 1);
}
// Above 100 DEX every hit crits. Each completed 100-DEX tier doubles
// the previous multiplier; the remainder interpolates linearly. There is
// no gameplay cap, only signed 64-bit saturation (including huge DEX).
constexpr Stat CriticalPercent(Stat dex, unsigned roll)
{
    if (dex < 100) return static_cast<Stat>(roll % 100) < Positive(dex) ? 200 : 100;
    const Stat tiers = dex / 100;
    if (tiers >= 63) return MaxStat;
    return Multiply(Stat { 1 } << tiers, 100 + dex % 100);
}
constexpr Stat CriticalDamage(Stat damage, Stat dex, unsigned roll)
{
    damage = Positive(damage);
    if (damage == 0) return 0;
    if (dex < 100) return Percent(damage, CriticalPercent(dex, roll));
    const Stat tiers = dex / 100;
    if (tiers >= 63) return MaxStat;
    return Percent(Multiply(damage, Stat { 1 } << tiers), 100 + dex % 100);
}
// Exact floor(damage*100/(100+armor)), including full-width armor.
constexpr Stat ArmorMitigate(Stat damage, Stat armor)
{
    const auto d = static_cast<std::uint64_t>(Positive(damage));
    const auto den = static_cast<std::uint64_t>(Positive(armor)) + 100;
    const auto rem = d % den;
    unsigned lo = 0, hi = 99;
    while (lo < hi) {
        const unsigned mid = lo + (hi - lo + 1) / 2;
        const auto threshold = (den / 100) * mid + ((den % 100) * mid + 99) / 100;
        if (rem >= threshold) lo = mid;
        else hi = mid - 1;
    }
    return static_cast<Stat>((d / den) * 100 + lo);
}
constexpr Stat Steal(Stat before, Stat after, Stat percent, bool eligible = true)
{
    return eligible ? Percent(Positive(before) - std::min(Positive(before), Positive(after)), percent) : 0;
}
constexpr bool ElementImmune(Stat raw) { return raw >= 200; }
// The ordinary mitigation ceiling is a balance input; true immunity is never
// cancelled by penetration. All damage is nonnegative.
constexpr Stat ElementDamage(Stat incoming, Stat raw, Stat penetration, Stat ordinaryCap)
{
    if (ElementImmune(raw)) return 0;
    const Stat rating = Positive(raw);
    const Stat effective = std::min(rating - std::min(rating, Positive(penetration)), std::clamp<Stat>(ordinaryCap, 0, 100));
    return Positive(incoming) - Percent(incoming, effective);
}
constexpr Stat Reflection(Stat incoming, Stat raw, Stat penetration, bool shield, bool eligible = true)
{
    if (shield || !eligible || raw <= 200) return 0;
    const Stat overflow = raw - 200;
    return Percent(incoming, overflow - std::min(overflow, Positive(penetration)));
}
constexpr Stat BlockChance(Stat effective) { return std::clamp<Stat>(effective, 0, 100); }
constexpr Stat BlockEnergy(Stat blockedDamage, Stat rawRating, bool successful)
{
    return successful && rawRating > 100 ? Percent(blockedDamage, rawRating - 100) : 0;
}
struct Pool { Stat value; Stat maximum; };
struct Resources { Pool hp; Pool mana; Stat bottle; };
constexpr Stat Fill(Pool &pool, Stat energy)
{
    const Stat deficit = Positive(pool.maximum) - std::min(Positive(pool.value), Positive(pool.maximum));
    const Stat used = std::min(deficit, Positive(energy));
    pool.value += used; // invariant: canonical nonnegative pool, value <= maximum
    return Positive(energy) - used;
}
// Returns any energy which could not be stored (including saturation).
constexpr Stat Deposit(Resources &r, Stat energy)
{
    const Stat used = std::min(Positive(energy), MaxStat - Positive(r.bottle));
    r.bottle += used;
    return Positive(energy) - used;
}
enum class DamageKind { Physical, Elemental };
constexpr Stat RouteBlock(Resources &r, Stat energy, DamageKind kind, bool phased)
{
    if (!phased) {
        if (kind == DamageKind::Physical) { energy = Fill(r.hp, energy); energy = Fill(r.mana, energy); }
        else { energy = Fill(r.mana, energy); energy = Fill(r.hp, energy); }
    }
    return Deposit(r, energy);
}
// Priority is explicit until the maintainer selects the insufficient-reserve rule.
constexpr Stat UseBottle(Resources &r, DamageKind priority)
{
    const Stat before = r.bottle;
    Stat remaining = before;
    if (priority == DamageKind::Physical) { remaining = Fill(r.hp, remaining); remaining = Fill(r.mana, remaining); }
    else { remaining = Fill(r.mana, remaining); remaining = Fill(r.hp, remaining); }
    r.bottle = remaining;
    return before - remaining;
}
// Purchase cap is supplied by policy (10,000 approved; 1,000 later discussed).
// Cap and maximum use the same fixed-point units. Full rejuvenation caps each pool individually.
constexpr Stat FullPotion(Stat maximum, Stat cap) { return std::min(Positive(maximum), Positive(cap)); }
constexpr Stat FullRejuvenation(Stat hp, Stat mana, Stat cap) { return Add(FullPotion(hp, cap), FullPotion(mana, cap)); }

enum class Class { Warrior, Rogue, Sorcerer, Barbarian, Monk, Bard, Marine };
struct RegenCoefficients { Stat hp; Stat mana; };
constexpr RegenCoefficients Coefficients(Class cls)
{
    switch (cls) {
    case Class::Warrior: return {100, 25};
    case Class::Rogue: return {75, 50};
    case Class::Sorcerer: return {25, 100};
    case Class::Barbarian: return {125, 25};
    case Class::Monk: return {75, 75};
    case Class::Bard: return {50, 75};
    case Class::Marine: return {100, 100};
    }
    return {0, 0};
}
// Rate in thousandths of a percentage point per second; +200% equipment -> 3x.
constexpr Stat RegenRate(Stat attribute, Stat coefficient, Stat equipmentBonusPercent)
{
    const Stat base = Add(1000, Multiply(attribute, coefficient));
    return Scale(base, Add(100, equipmentBonusPercent), 100).value;
}
// Original Marine doubles mana regeneration per 50 base VIT, capped at x32.
// This multiplies the shared Helys rate rather than running a second regen tick.
constexpr Stat MarineManaRegenRate(Stat rate, Stat baseVitality)
{
    return Multiply(rate, Stat { 1 } << std::min<Stat>(5, Positive(baseVitality) / 50));
}
constexpr Stat ReserveLimit(Stat maxHp, Stat maxMana, Stat hpRating, Stat manaRating)
{
    return Add(Scale(maxHp, hpRating, PercentScale).value, Scale(maxMana, manaRating, PercentScale).value);
}
struct RegenCarry { std::uint32_t hp = 0; std::uint32_t mana = 0; };
// Rates and reserve ratings are separate parameters so the outstanding reserve
// balance decision is not silently selected. One call per simulation tick.
constexpr void RegenTick(Resources &r, RegenCarry &carry, Stat hpRate, Stat manaRate, Stat reserveLimit, std::uint32_t ticksPerSecond, bool inCombat)
{
    if (inCombat || ticksPerSecond == 0 || ticksPerSecond > std::numeric_limits<std::uint32_t>::max() / PercentScale) return;
    const auto divisor = PercentScale * ticksPerSecond;
    const auto h = Scale(r.hp.maximum, hpRate, divisor, carry.hp);
    const auto m = Scale(r.mana.maximum, manaRate, divisor, carry.mana);
    carry = {h.remainder, m.remainder};
    const Stat excess = Add(Fill(r.hp, h.value), Fill(r.mana, m.value));
    const Stat room = Positive(reserveLimit) - std::min(Positive(reserveLimit), Positive(r.bottle));
    Deposit(r, std::min(room, excess)); // existing reserve above threshold is preserved
}

enum class BlockSpeed { Normal, Fast, Faster, Fastest };
constexpr int BlockFrameTicks(Class cls, BlockSpeed speed)
{
    if (speed == BlockSpeed::Fastest) return 1;
    if (speed == BlockSpeed::Faster || cls == Class::Warrior || cls == Class::Barbarian) return 2;
    return 3;
}
constexpr int BlockRecoveryTicks(Class cls, int naturalFrames, BlockSpeed speed)
{
    return std::max(1, (speed == BlockSpeed::Normal ? std::max(1, naturalFrames - 1) : 1) * BlockFrameTicks(cls, speed));
}
struct PhaseRequirements {
    Level townPortal;
    Stat dexterity;
    Stat magic;
    bool fastestRecovery;
    int blockTicks;
    Stat effectiveBlockChance;
};
constexpr bool PhaseEligible(PhaseRequirements p)
{
    return p.townPortal >= 3 && p.dexterity > 50 && p.magic > 50 && p.fastestRecovery && p.blockTicks == 1 && p.effectiveBlockChance >= 100;
}
// Consecutive block window and active duration must be explicitly supplied by
// future balance policy. No actual teleport, invulnerability or attack permission.
struct PhaseTracker {
    std::uint64_t lastBlock = 0;
    unsigned consecutive = 0;
    std::uint64_t activeUntil = 0;
    constexpr bool Active(std::uint64_t tick) const { return tick < activeUntil; }
    constexpr bool OnBlock(std::uint64_t tick, PhaseRequirements p, std::uint64_t maxGap, std::uint64_t duration)
    {
        if (Active(tick)) return false;
        if (!PhaseEligible(p) || maxGap == 0 || duration == 0) { consecutive = 0; return false; }
        if (consecutive == 0 || tick < lastBlock || tick - lastBlock > maxGap) consecutive = 0;
        lastBlock = tick;
        if (++consecutive < 10) return false;
        consecutive = 0;
        activeUntil = duration > std::numeric_limits<std::uint64_t>::max() - tick ? std::numeric_limits<std::uint64_t>::max() : tick + duration;
        return true;
    }
    constexpr void Interrupt() { consecutive = 0; }
};

inline std::string Compact(Stat value)
{
    const bool negative = value < 0;
    const auto magnitude = negative ? static_cast<std::uint64_t>(-(value + 1)) + 1 : static_cast<std::uint64_t>(value);
    static constexpr const char *Suffix[] = {"", "K", "M", "B", "T", "Qa", "Qi"};
    std::uint64_t scale = 1;
    unsigned index = 0;
    while (index < 6 && magnitude / scale >= 1000) { scale *= 1000; ++index; }
    std::string result = negative ? "-" : "";
    result += std::to_string(magnitude / scale);
    if (index != 0) {
        const auto digit = (magnitude % scale) / (scale / 10);
        if (digit != 0) result += "." + std::to_string(digit);
        result += Suffix[index];
    }
    return result;
}
} // namespace devilution::two_fronts::rpg
