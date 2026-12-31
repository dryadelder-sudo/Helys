#pragma once
#include <array>
#include <cstdint>
#include <limits>
#include "two_fronts/rpg_rules.hpp"
#include "two_fronts/defense.hpp"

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
using ResourceRecord = std::array<std::uint8_t, 72>;
using ResourceValues = std::array<Stat, 8>; // base HP, max base HP, HP, max HP, base mana, max base mana, mana, max mana
constexpr ResourceRecord EncodeResources(const ResourceValues &values)
{
    ResourceRecord out { 'H', 'R', 'S', 2, 8, 0, 0, 0 };
    for (unsigned i = 0; i < values.size(); ++i) {
        const auto u = static_cast<std::uint64_t>(values[i]);
        for (unsigned j = 0; j < 8; ++j)
            out[8 + 8*i + j] = static_cast<std::uint8_t>(u >> (8*j));
    }
    return out;
}
constexpr bool DecodeResources(const ResourceRecord &in, ResourceValues &out)
{
    if (in[0] != 'H' || in[1] != 'R' || in[2] != 'S' || in[3] != 2 || in[4] != 8 || in[5] != 0 || in[6] != 0 || in[7] != 0)
        return false;
    ResourceValues staged {};
    for (unsigned i = 0; i < staged.size(); ++i) {
        std::uint64_t u = 0;
        for (unsigned j = 0; j < 8; ++j)
            u |= static_cast<std::uint64_t>(in[8 + 8*i + j]) << (8*j);
        staged[i] = u <= static_cast<std::uint64_t>(MaxStat) ? static_cast<Stat>(u) : -1 - static_cast<Stat>(~u);
    }
    // Base values may be negative because item bonuses are separate. A max
    // base is never negative; current pools cannot exceed their maxima.
    if (staged[1] < 0 || staged[5] < 0 || staged[0] > staged[1] || staged[2] > staged[3] || staged[4] > staged[5] || staged[6] > staged[7])
        return false;
    out = staged;
    return true;
}
constexpr bool IsResourceSave(const SaveRecord &in)
{
    return HasSaveSignature(in) && in[3] == 2;
}
constexpr SaveRecord EncodeResourceSave(SaveValues v)
{
    auto out = EncodeSave(v);
    out[3] = 2;
    return out;
}
constexpr bool DecodeResourceSave(SaveRecord in, SaveValues &out)
{
    if (!IsResourceSave(in)) return false;
    in[3] = 1;
    return DecodeSave(in, out);
}
// Signed item resource/resistance affixes, including curses. The envelope
// is independent of legacy item mirrors and the packed hero resource record.
using ItemResourceValues = std::array<Stat, 9>;
using ItemResourceRecord = std::array<std::uint8_t, 80>;
constexpr std::uint32_t ItemResourceMarker = 0x31524948; // HIR1 in LE
constexpr ItemResourceRecord EncodeItemResources(const ItemResourceValues &values)
{
    ItemResourceRecord out { 'H', 'I', 'R', 1, 9, 0, 0, 0 };
    for (unsigned i = 0; i < values.size(); ++i) {
        const auto u = static_cast<std::uint64_t>(values[i]);
        for (unsigned j = 0; j < 8; ++j)
            out[8 + 8*i + j] = static_cast<std::uint8_t>(u >> (8*j));
    }
    return out;
}
constexpr bool DecodeItemResources(const ItemResourceRecord &in, ItemResourceValues &out)
{
    if (in[0] != 'H' || in[1] != 'I' || in[2] != 'R' || in[3] != 1 || in[4] != 9 || in[5] != 0 || in[6] != 0 || in[7] != 0)
        return false;
    ItemResourceValues staged {};
    for (unsigned i = 0; i < staged.size(); ++i) {
        std::uint64_t u = 0;
        for (unsigned j = 0; j < 8; ++j)
            u |= static_cast<std::uint64_t>(in[8 + 8*i + j]) << (8*j);
        staged[i] = u <= static_cast<std::uint64_t>(MaxStat) ? static_cast<Stat>(u) : -1 - static_cast<Stat>(~u);
    }
    for (unsigned i = 5; i < staged.size(); ++i)
        if (staged[i] < 0) return false; // equipment bonus percentages are nonnegative
    out = staged;
    return true;
}
using PlayerStatRecord = std::array<std::uint8_t, 220>;
struct PlayerStatValues { Level level; std::array<Stat, 26> stats; };
constexpr PlayerStatRecord EncodePlayerStats(const PlayerStatValues &v)
{
    PlayerStatRecord out { 'H','P','S',3,26,0,0,0 };
    for (unsigned j = 0; j < 4; ++j) out[8+j] = static_cast<uint8_t>(v.level >> (8*j));
    for (unsigned i = 0; i < v.stats.size(); ++i)
        for (unsigned j = 0; j < 8; ++j) out[12+8*i+j] = static_cast<uint8_t>(static_cast<uint64_t>(v.stats[i]) >> (8*j));
    return out;
}
constexpr bool DecodePlayerStats(const PlayerStatRecord &in, PlayerStatValues &out)
{
    if (in[0]!='H'||in[1]!='P'||in[2]!='S'||in[3]!=3||in[4]!=26||in[5]!=0||in[6]!=0||in[7]!=0) return false;
    PlayerStatValues staged {};
    for (unsigned j=0;j<4;++j) staged.level |= static_cast<Level>(in[8+j]) << (8*j);
    if (staged.level == 0) return false;
    for (unsigned i=0;i<staged.stats.size();++i) {
        uint64_t u=0;
        for (unsigned j=0;j<8;++j) u |= static_cast<uint64_t>(in[12+8*i+j]) << (8*j);
        staged.stats[i] = u <= static_cast<uint64_t>(MaxStat) ? static_cast<Stat>(u) : -1-static_cast<Stat>(~u);
    }
    for (unsigned i=0;i<9;++i) if(staged.stats[i]<0) return false;
    out=staged;
    return true;
}
constexpr bool IsWidePlayerSave(const SaveRecord &in) { return HasSaveSignature(in) && (in[3]==3 || in[3]==4); }
constexpr SaveRecord EncodeWidePlayerSave(SaveValues v) { auto out=EncodeSave(v); out[3]=3; return out; }
constexpr bool DecodeWidePlayerSave(SaveRecord in, SaveValues &out) { if(!IsWidePlayerSave(in)) return false; in[3]=1; return DecodeSave(in,out); }
constexpr bool HasResourceRecord(const SaveRecord &in) { return IsResourceSave(in)||IsWidePlayerSave(in); }
constexpr bool IsDefensePlayerSave(const SaveRecord &in) { return HasSaveSignature(in) && in[3]==4; }
constexpr SaveRecord EncodeDefensePlayerSave(SaveValues v) { auto out=EncodeSave(v); out[3]=4; return out; }
using DefenseRecord = std::array<uint8_t,20>;
constexpr DefenseRecord EncodeDefense(const DefenseState &v) {
    DefenseRecord out{'H','D','S',4};
    const std::array<uint32_t,4> values{v.mapping,v.seed,v.adaptive,v.cooldownMs};
    for(unsigned i=0;i<4;++i) for(unsigned j=0;j<4;++j)
        out[4+4*i+j]=static_cast<uint8_t>(values[i]>>(8*j));
    return out;
}
constexpr bool DecodeDefense(const DefenseRecord &in, DefenseState &out) {
    if(in[0]!='H'||in[1]!='D'||in[2]!='S'||in[3]!=4) return false;
    std::array<uint32_t,4> values{};
    for(unsigned i=0;i<4;++i) for(unsigned j=0;j<4;++j)
        values[i]|=static_cast<uint32_t>(in[4+4*i+j])<<(8*j);
    if ((values[0]!=0 && (values[0]<21037 || values[0]>21039)) ||
        (values[0]==0 && (values[1]!=0 || values[2]!=0)) || values[2]>1000 || values[3]>60000) return false;
    out={values[0],values[1],values[2],values[3]};
    return true;
}
using ItemStatValues = std::array<Stat,20>;
using ItemStatRecord = std::array<uint8_t,168>;
constexpr uint32_t ItemStatMarker = 0x32524948;
constexpr uint32_t ItemPenMarker = 0x33524948;
using ItemPenRecord = std::array<uint8_t,24>;
using ItemPenValues = std::array<Stat,2>;
constexpr ItemPenRecord EncodeItemPenetration(const ItemPenValues &v)
{
    ItemPenRecord out{'H','I','P',3,2,0,0,0};
    for (unsigned i=0;i<2;++i) for(unsigned j=0;j<8;++j)
        out[8+8*i+j]=static_cast<uint8_t>(static_cast<uint64_t>(Positive(v[i]))>>(8*j));
    return out;
}
constexpr bool DecodeItemPenetration(const ItemPenRecord &in, ItemPenValues &out)
{
    if(in[0]!='H'||in[1]!='I'||in[2]!='P'||in[3]!=3||in[4]!=2||in[5]!=0||in[6]!=0||in[7]!=0) return false;
    ItemPenValues staged{};
    for(unsigned i=0;i<2;++i) {
        uint64_t value=0;
        for(unsigned j=0;j<8;++j) value|=static_cast<uint64_t>(in[8+8*i+j])<<(8*j);
        if(value>static_cast<uint64_t>(MaxStat)) return false;
        staged[i]=static_cast<Stat>(value);
    }
    out=staged;
    return true;
}
constexpr ItemStatRecord EncodeItemStats(const ItemStatValues &v)
{
    ItemStatRecord out{'H','I','S',2,20,0,0,0};
    for(unsigned i=0;i<v.size();++i) for(unsigned j=0;j<8;++j) out[8+8*i+j]=static_cast<uint8_t>(static_cast<uint64_t>(v[i])>>(8*j));
    return out;
}
constexpr bool DecodeItemStats(const ItemStatRecord &in, ItemStatValues &out)
{
    if(in[0]!='H'||in[1]!='I'||in[2]!='S'||in[3]!=2||in[4]!=20||in[5]!=0||in[6]!=0||in[7]!=0) return false;
    ItemStatValues staged {};
    for(unsigned i=0;i<staged.size();++i) {
        uint64_t u=0;
        for(unsigned j=0;j<8;++j) u|=static_cast<uint64_t>(in[8+8*i+j])<<(8*j);
        staged[i]=u<=static_cast<uint64_t>(MaxStat)?static_cast<Stat>(u):-1-static_cast<Stat>(~u);
    }
    out=staged;
    return true;
}
constexpr std::int32_t LegacyStat(Stat v)
{
    return static_cast<std::int32_t>(std::clamp<Stat>(v, INT32_MIN, INT32_MAX));
}
constexpr bool FitsLegacyStat(Stat v) { return v == LegacyStat(v); }
constexpr std::uint32_t LegacyXp(Experience xp)
{
    return static_cast<std::uint32_t>(std::min<Experience>(xp, std::numeric_limits<std::uint32_t>::max()));
}
}
