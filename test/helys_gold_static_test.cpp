#include "two_fronts/gold.hpp"
using namespace devilution::two_fronts;
constexpr bool RoundTrip(GoldAmount v)
{
    GoldAmount decoded = -1;
    return JoinGold(SplitGold(v)) == v && DecodeItemGold(EncodeItemGold(v), decoded) && decoded == v;
}
static_assert(HelysStartingGold == 1000 && RoundTrip(HelysStartingGold));
static_assert(RoundTrip(0));
static_assert(RoundTrip(65535));
static_assert(RoundTrip(65536));
static_assert(RoundTrip(2147483648LL));
static_assert(RoundTrip(4294967296LL));
static_assert(RoundTrip(1000000000000LL));
static_assert(RoundTrip(GoldLimit));
static_assert(GoldAdd(GoldLimit-3, 10) == GoldLimit);
static_assert(GoldRoom(GoldLimit-3) == 3);
static_assert(GoldAdd(65535, 1) == 65536);
static_assert(JoinGold({0,{0,0,0,0},0x8000}) == 0);
constexpr bool InvalidRecordRejected()
{
    auto rec = EncodeItemGold(10);
    rec[15] = 128;
    GoldAmount amount=0;
    return !DecodeItemGold(rec,amount);
}
static_assert(InvalidRecordRejected());
int main() {}
