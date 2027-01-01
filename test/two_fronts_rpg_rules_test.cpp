#include "two_fronts/rpg_rules.hpp"
#include <cassert>
#include <random>
#include <limits>
using namespace devilution::two_fronts::rpg;

int main()
{
    static_assert(MonsterExperience(100, 1, false) == 100);
    static_assert(MonsterExperience(100, 2, false) == 2200);
    static_assert(MonsterExperience(100, 4, true) == 8800);
    static_assert(MonsterExperience(5000000000ULL, 1, false) == 5000000000ULL);
    static_assert(MonsterExperience(5000000000ULL, 4, true) == 40000008000ULL);
    static_assert(MonsterExperience(MaxExperience, 1, false) == MaxExperience);
    static_assert(MonsterExperience(MaxExperience / 2 + 1, 1, true) == MaxExperience);
    static_assert(MonsterExperience(MaxExperience - 999, 4, true) == MaxExperience);
    static_assert(MonsterExperience(5000000000ULL, 4, true) / 4 == 10000002000ULL);
    static_assert(Percent(400, 150) == 600);
    static_assert(Steal(400, 0, 150) == 600);
    static_assert(Steal(600, 200, 150) == 600);
    static_assert(Steal(4, 0, 150) == 6);
    static_assert(Steal(400, 0, 50) == 200);
    static_assert(Steal(400, 400, 150) == 0);
    static_assert(Steal(400, 0, 150, false) == 0);
    static_assert(ElementImmune(200) && !ElementImmune(199));
    static_assert(ElementDamage(1000, 200, 999, 75) == 0);
    static_assert(ElementDamage(1000, 199, 100, 75) == 250);
    static_assert(ElementDamage(1000, 80, 20, 100) == 400);
    static_assert(ElementDamage(1000, 99, 0, 100) == 10);
    static_assert(Reflection(1000, 200, 0, false) == 0);
    static_assert(Reflection(1000, 250, 0, false) == 500);
    static_assert(Reflection(1000, 500, 0, false) == 3000);
    static_assert(Reflection(1000, 500, 200, false) == 1000);
    static_assert(Reflection(1000, 500, 400, false) == 0);
    static_assert(Reflection(1000, 500, 0, true) == 0);
    static_assert(Reflection(1000, 500, 0, false, false) == 0);
    static_assert(BlockChance(150) == 100 && BlockEnergy(1000, 150, true) == 500);
    static_assert(BlockEnergy(1000, 150, false) == 0);
    static_assert(Percent(MaxStat, 100) == MaxStat);
    static_assert(Percent(MaxStat, 200) == MaxStat);
    static_assert(Percent(MaxStat, 50) == MaxStat / 2);
    static_assert(FullRejuvenation(1000000000, 1000000000, 10000) == 20000);
    static_assert(FullRejuvenation(100, 1000000000, 1000) == 1100);
    static_assert(RegenRate(100, Coefficients(Class::Warrior).hp, 500) == 66000);
    static_assert(RegenRate(0, 100, 200) == 3000);
    static_assert(RegenRate(1, Coefficients(Class::Warrior).mana, 0) == 1025);
    static_assert(ReserveLimit(10000, 10000, 25000, 25000) == 5000);
    static_assert(ReserveLimit(10000, 10000, 100000, 100000) == 20000);
    static_assert(ReserveLimit(10000, 10000, 500000, 500000) == 100000);
    static_assert(BlockRecoveryTicks(Class::Warrior, 2, BlockSpeed::Normal) == 2);
    static_assert(BlockRecoveryTicks(Class::Barbarian, 2, BlockSpeed::Fast) == 2);
    static_assert(BlockRecoveryTicks(Class::Warrior, 2, BlockSpeed::Faster) == 2);
    static_assert(BlockRecoveryTicks(Class::Warrior, 2, BlockSpeed::Fastest) == 1);
    static_assert(BlockRecoveryTicks(Class::Sorcerer, 6, BlockSpeed::Normal) == 15);
    static_assert(BlockRecoveryTicks(Class::Sorcerer, 6, BlockSpeed::Fast) == 3);
    static_assert(BlockRecoveryTicks(Class::Sorcerer, 6, BlockSpeed::Faster) == 2);
    static_assert(BlockRecoveryTicks(Class::Sorcerer, 6, BlockSpeed::Fastest) == 1);
    Resources r{{90,100},{70,100},0};
    assert(RouteBlock(r, 50, DamageKind::Physical, false) == 0);
    assert(r.hp.value==100 && r.mana.value==100 && r.bottle==10);
    r={{60,100},{90,100},0};
    RouteBlock(r,20,DamageKind::Elemental,false);
    assert(r.mana.value==100 && r.hp.value==70 && r.bottle==0);
    RouteBlock(r,40,DamageKind::Physical,true);
    assert(r.hp.value==70 && r.bottle==40);
    assert(UseBottle(r,DamageKind::Physical)==30 && r.bottle==10);
    r.bottle=MaxStat-2;
    assert(Deposit(r,10)==8 && r.bottle==MaxStat);
    r={{0,100},{0,100},0}; RegenCarry carry;
    for(int t=0;t<20;++t) RegenTick(r,carry,1000,1000,50,20,false);
    assert(r.hp.value==1 && r.mana.value==1);
    for(int t=0;t<100;++t) RegenTick(r,carry,1000,1000,50,20,true);
    assert(r.hp.value==1 && r.mana.value==1 && r.bottle==0);
    r={{100,100},{100,100},49}; carry={};
    RegenTick(r,carry,100000,100000,50,20,false); assert(r.bottle==50);
    r.bottle=100; RegenTick(r,carry,100000,100000,50,20,false); assert(r.bottle==100);
    PhaseRequirements p{3,51,51,true,1,100};
    assert(PhaseEligible(p)); p.townPortal=2; assert(!PhaseEligible(p)); p.townPortal=3;
    p.dexterity=50; assert(!PhaseEligible(p)); p.dexterity=51;
    p.blockTicks=2; assert(!PhaseEligible(p)); p.blockTicks=1;
    p.effectiveBlockChance=99; assert(!PhaseEligible(p)); p.effectiveBlockChance=100;
    PhaseTracker phase; for(unsigned i=0;i<9;++i) assert(!phase.OnBlock(i,p,3,10));
    assert(phase.OnBlock(9,p,3,10) && phase.Active(9) && !phase.Active(19));
    assert(!phase.OnBlock(10,p,3,10));
    for(unsigned i=20;i<28;++i) assert(!phase.OnBlock(i,p,3,10));
    assert(!phase.OnBlock(40,p,3,10)); assert(phase.consecutive==1);
    phase.Interrupt(); assert(phase.consecutive==0);
    assert(Compact(999)=="999" && Compact(1500)=="1.5K" && Compact(1000000000)=="1B");
    assert(Compact(std::numeric_limits<Stat>::min())=="-9.2Qi");
#if defined(__SIZEOF_INT128__)
    // Independent exact oracle for random full-width multiply/divide and carry.
    std::mt19937_64 rng(20261229);
    for(int i=0;i<100000;++i) {
        Stat a=static_cast<Stat>(rng() & MaxStat), b=static_cast<Stat>(rng() & MaxStat);
        std::uint32_t d=static_cast<std::uint32_t>(rng()) | 1U, rem=static_cast<std::uint32_t>(rng())%d;
        if(i%2==0) b%=100000;
        auto x=Scale(a,b,d,rem);
        unsigned __int128 full=static_cast<unsigned __int128>(a)*b+rem;
        if(full/d>=static_cast<unsigned __int128>(MaxStat)) assert(x.value==MaxStat && x.remainder==0);
        else assert(x.value==static_cast<Stat>(full/d) && x.remainder==full%d);
    }
#endif

    using namespace devilution::two_fronts::rpg;
    static_assert(BaseAttributeCap == 6000000000LL);
    static_assert(DifficultyHpMultiplier(7) == 16384);
    static_assert(DifficultyStatMultiplier(1) == 3 && DifficultyStatMultiplier(7) == 192);
    static_assert(FixedMonsterExperience(31666, 7, false) == 6079872);
    static_assert(CriticalPercent(1,0) == 200 && CriticalPercent(1,1) == 100);
    static_assert(CriticalPercent(100,99) == 200 && CriticalPercent(150,0) == 300);
    static_assert(CriticalPercent(524,99) == 3968 && CriticalPercent(525,99) == 4000);
    static_assert(CriticalPercent(526,99) == 4032);
    static_assert(CriticalPercent(1000,99) == 102400);
    static_assert(CriticalDamage(1000,1000,99) == 1024000);
    static_assert(CriticalDamage(1,5600,99) == (Stat{1} << 56));
    static_assert(CriticalDamage(1000,MaxStat,99) == MaxStat);
    static_assert(CriticalDamage(0,MaxStat,99) == 0);
    static_assert(HelysGoldStackCap == INT64_MAX);
    static_assert(CriticalDamage(MaxStat,MaxStat,99) == MaxStat);
    static_assert(ArmorMitigate(1000,100) == 500);
    static_assert(ArmorMitigate(MaxStat,MaxStat) == 99);
    static_assert(ArmorMitigate(1000,0) == 1000);
    static_assert(ExperienceForLevel(25) == NormalClearExperience);
    static_assert(LevelForExperience(ExperienceForLevel(3200)) == 3200);
    static_assert(LevelForExperience(ExperienceForLevel(3200)-1) == 3199);
    static_assert(LevelForExperience(MaxExperience) == TechnicalLevelCap);
}
