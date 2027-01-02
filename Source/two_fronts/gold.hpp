#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>

namespace devilution::two_fronts {
using GoldAmount = int64_t;
inline constexpr GoldAmount HelysStartingGold = 1000;
constexpr GoldAmount GoldLimit = std::numeric_limits<GoldAmount>::max();
constexpr GoldAmount GoldAdd(GoldAmount a, GoldAmount b)
{
    a = std::max<GoldAmount>(a, 0);
    b = std::max<GoldAmount>(b, 0);
    return a + std::min(b, GoldLimit - a);
}
constexpr GoldAmount GoldRoom(GoldAmount current, GoldAmount cap = GoldLimit)
{
    return cap - std::clamp(current, GoldAmount{0}, cap);
}
// Gold-only compact item encoding. Legacy quantities retain their old layout.
// bId's high bit tags gold; durability/charge fields are not used by gold.
constexpr uint8_t WideGoldFlag = 0x80;
struct GoldParts {
    uint16_t low;
    std::array<uint8_t, 4> middle;
    uint16_t high;
};
constexpr GoldParts SplitGold(GoldAmount amount)
{
    const auto v = static_cast<uint64_t>(std::max<GoldAmount>(amount, 0));
    return {static_cast<uint16_t>(v), {static_cast<uint8_t>(v >> 16), static_cast<uint8_t>(v >> 24), static_cast<uint8_t>(v >> 32), static_cast<uint8_t>(v >> 40)}, static_cast<uint16_t>(v >> 48)};
}
constexpr GoldAmount JoinGold(GoldParts p)
{
    const uint64_t v = uint64_t{p.low} | (uint64_t{p.middle[0]} << 16) | (uint64_t{p.middle[1]} << 24) | (uint64_t{p.middle[2]} << 32) | (uint64_t{p.middle[3]} << 40) | (uint64_t{p.high} << 48);
    return v <= static_cast<uint64_t>(GoldLimit) ? static_cast<GoldAmount>(v) : 0;
}
// Full item save uses a distinct gold-only marker and the same-sized tail
// as the penetration record. Old HIR3 item records remain readable.
constexpr uint32_t ItemGoldMarker = 0x34524948;
using ItemGoldRecord = std::array<uint8_t, 24>;
constexpr ItemGoldRecord EncodeItemGold(GoldAmount amount)
{
    ItemGoldRecord out{'H','I','G',4,1,0,0,0};
    const auto v = static_cast<uint64_t>(std::max<GoldAmount>(amount, 0));
    for (unsigned i = 0; i < 8; ++i) out[8+i] = static_cast<uint8_t>(v >> (8*i));
    return out;
}
constexpr bool DecodeItemGold(const ItemGoldRecord &in, GoldAmount &amount)
{
    if (in[0]!='H'||in[1]!='I'||in[2]!='G'||in[3]!=4||in[4]!=1||in[5]||in[6]||in[7]) return false;
    uint64_t v=0;
    for (unsigned i=0;i<8;++i) v |= uint64_t{in[8+i]} << (8*i);
    for (unsigned i=16;i<24;++i) if(in[i]) return false;
    if(v>static_cast<uint64_t>(GoldLimit)) return false;
    amount=static_cast<GoldAmount>(v);
    return true;
}
} // namespace devilution::two_fronts
