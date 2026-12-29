// Adapted from DevX – Helys Engine (Dryadelder, 2026), archived source 33bbba1d7406d0711524e200b9f7a58177716614.
// HELYS modifications: isolate GPU infrastructure from legacy world/renderer. See NOTICE.md.
#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace devilution::helys::vulkan {
// Former Probe::Headroom, with explicit bound validation.
inline uint64_t BufferHeadroom(uint64_t required, uint64_t minimum, uint64_t maximum)
{
    if (required > maximum || minimum > maximum)
        throw std::runtime_error("Vulkan buffer capacity limit");
    return std::max(minimum, required + std::min(required / 2, maximum - required));
}

// Former Probe::MemoryType: prefer all flags; require required flags.
inline uint32_t SelectMemoryType(uint32_t compatible, uint32_t count,
    const uint32_t *flags, uint32_t required, uint32_t preferred)
{
    if (!flags && count) throw std::invalid_argument("Null memory types");
    for (uint32_t wanted : {required | preferred, required})
        for (uint32_t i=0; i<std::min(count,32U); ++i)
            if ((compatible & (uint32_t(1) << i)) && (flags[i] & wanted) == wanted)
                return i;
    throw std::runtime_error("No compatible memory type");
}
struct BufferRange { std::size_t offset, size; };
// Extracted from WorldDirtyRanges; validated inputs and bounded immutable range.
// The caller owns resource identity, initialization, revisions and GPU sync.
inline std::vector<BufferRange> DirtyRanges(const uint8_t *current, std::size_t size,
    const std::vector<uint8_t> &previous, std::size_t immutableStart=0,
    std::size_t immutableEnd=0, std::size_t blockSize=4096)
{
    if (!blockSize || (size && !current) || immutableEnd < immutableStart)
        throw std::invalid_argument("Invalid dirty range input");
    immutableStart=std::min(immutableStart,size);
    immutableEnd=std::min(immutableEnd,size);
    // Never skip an immutable region that has not been uploaded already.
    if (immutableEnd > immutableStart && immutableEnd > previous.size())
        throw std::invalid_argument("Immutable range has no previous data");
    std::vector<BufferRange> ranges;
    for (std::size_t offset=0; offset<size;) {
        if (offset >= immutableStart && offset < immutableEnd) {
            offset=immutableEnd;
            continue;
        }
        const auto end=offset<immutableStart ? immutableStart : size;
        const auto count=std::min(blockSize,end-offset);
        if (offset+count>previous.size() ||
            std::memcmp(current+offset,previous.data()+offset,count)!=0) {
            if (!ranges.empty() && ranges.back().offset+ranges.back().size==offset)
                ranges.back().size+=count;
            else ranges.push_back({offset,count});
        }
        offset+=count;
    }
    return ranges;
}
// Vulkan timestamp counters wrap after timestampValidBits.
inline double TimestampMilliseconds(uint64_t first, uint64_t last, uint32_t bits, double periodNs)
{
    if (!bits || bits>64 || !(periodNs>0)) throw std::invalid_argument("Invalid GPU timestamp properties");
    const auto mask=bits==64 ? ~uint64_t(0) : (uint64_t(1)<<bits)-1;
    return double((last-first)&mask)*periodNs/1000000.0;
}
} // namespace devilution::helys::vulkan
