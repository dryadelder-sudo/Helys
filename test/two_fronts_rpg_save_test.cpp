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
}
