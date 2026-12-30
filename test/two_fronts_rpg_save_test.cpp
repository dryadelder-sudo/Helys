#include "two_fronts/rpg_save.hpp"
#include <cassert>
#include <limits>
using namespace devilution::two_fronts::rpg;
int main()
{
    constexpr auto encoded = EncodeSave({ 0xFEDCBA9876543210ULL, MaxStat });
    static_assert(encoded.size() == 20 && encoded[4] == 0x10 && encoded[11] == 0xFE);
    SaveValues decoded {};
    assert(DecodeSave(encoded, decoded));
    assert(decoded.xp == 0xFEDCBA9876543210ULL && decoded.bottle == MaxStat);
    auto invalid = encoded;
    invalid[3] = 2;
    assert(!DecodeSave(invalid, decoded));
    invalid = encoded;
    invalid[19] = 0x80;
    assert(!DecodeSave(invalid, decoded));
    assert(!DecodeSave({}, decoded));
    assert(LegacyXp(UINT64_MAX) == UINT32_MAX);
    static_assert(ScaleExperience(5000000000ULL, 2) == 6000000000ULL);
    static_assert(ScaleExperience(UINT64_MAX, 0) == UINT64_MAX);
    static_assert(ScaleExperience(UINT64_MAX, 1) == UINT64_MAX);
    static_assert(ScaleExperience(UINT64_MAX, -10) == 0);
    static_assert(GainExperience(UINT64_MAX - 100, 1000, UINT64_MAX) == UINT64_MAX);
    static_assert(GainExperience(UINT64_MAX, 20, 1000) == 1000);

    Resources r { { 100 * 64, 200 * 64 }, { 10 * 64, 20 * 64 }, 6000000000LL };
    const auto paid = UseBottle(r, DamageKind::Physical);
    assert(paid == 110 * 64 && r.hp.value == 200 * 64 && r.mana.value == 20 * 64);
    assert(r.bottle == 6000000000LL - paid);
    const auto roundtrip = EncodeSave({ UINT64_MAX, r.bottle });
    assert(DecodeSave(roundtrip, decoded) && decoded.xp == UINT64_MAX && decoded.bottle == r.bottle);

    static_assert(Gauge(MaxStat, MaxStat, 81) == 81);
    static_assert(Gauge(MaxStat / 2, MaxStat, 81) == 40);
    static_assert(Gauge(MaxStat / 2, MaxStat, 81, true) == 40);
    static_assert(Gauge(1, 0, 81) == 0);
    static_assert(Gauge(-1, MaxStat, 81) == 0);
    static_assert(SignedAdd(MaxStat, 1) == MaxStat);
    static_assert(SignedSub(MinStat, 1) == MinStat);
    static_assert(SignedSub(0, MinStat) == MaxStat);
    static_assert(SignedAdd(MinStat, MaxStat) == -1);
    const ResourceValues values { 6000000000LL, 7000000000LL, 8000000000LL, 9000000000LL, -5000000000LL, MaxStat, MaxStat-1, MaxStat };
    const auto resourceRecord = EncodeResources(values);
    ResourceValues restored {};
    assert(DecodeResources(resourceRecord, restored) && restored == values);
    auto invalidResource = resourceRecord;
    invalidResource[3] = 9;
    assert(!DecodeResources(invalidResource, restored) && restored == values);
    auto invalidValues = values;
    invalidValues[0] = values[1] + 1;
    assert(!DecodeResources(EncodeResources(invalidValues), restored));
    const auto marker = EncodeResourceSave({UINT64_MAX, MaxStat});
    assert(IsResourceSave(marker) && !DecodeSave(marker, decoded));
    assert(DecodeResourceSave(marker, decoded) && decoded.xp == UINT64_MAX && decoded.bottle == MaxStat);
    static_assert(LegacyStat(MaxStat) == INT32_MAX && LegacyStat(MinStat) == INT32_MIN);
    static_assert(!FitsLegacyStat(6000000000LL) && FitsLegacyStat(42));
    const ItemResourceValues item { MaxStat, MinStat, 5000000000LL, -5000000000LL, 12345678901234LL, 500, 300, 1000, MaxStat };
    const auto itemRecord = EncodeItemResources(item);
    ItemResourceValues decodedItem {};
    assert(DecodeItemResources(itemRecord, decodedItem) && decodedItem == item);
    auto invalidItem = itemRecord;
    invalidItem[3] = 2;
    assert(!DecodeItemResources(invalidItem, decodedItem) && decodedItem == item);
    invalidItem = itemRecord;
    invalidItem[4] = 4;
    assert(!DecodeItemResources(invalidItem, decodedItem) && decodedItem == item);
    auto invalidEffects = item;
    invalidEffects[5] = -1;
    assert(!DecodeItemResources(EncodeItemResources(invalidEffects), decodedItem) && decodedItem == item);
}
