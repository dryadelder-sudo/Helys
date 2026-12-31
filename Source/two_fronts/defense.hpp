#pragma once
#include "two_fronts/resonance.hpp"
#include "two_fronts/rpg_rules.hpp"
namespace devilution::two_fronts {
enum class DefenseKind:int { None=-1, Ion, Gravity, Eternal, Guardian, Absolute };
struct DefenseProfile {
    int acPercent,flatAc,attributes,resists,absorb,maxPoolBonus,regenBonus,reduction,ignore,reflect,adaptiveStep,adaptiveCap,emergencyRestore,cooldownMs;
    bool armor,absolute;
};
constexpr DefenseProfile DefenseStats(DefenseKind kind) {
    switch(kind) {
    case DefenseKind::Ion: case DefenseKind::Gravity: return {100,30,100,50,0,25,25,0,0,0,5,100,50,60000,true,false};
    case DefenseKind::Eternal: return {500,200,100,100,0,500,500,0,0,0,10,500,100,30000,true,true};
    case DefenseKind::Guardian: return {100,0,100,50,30,0,25,30,15,50,0,0,0,0,false,false};
    case DefenseKind::Absolute: return {500,0,100,100,200,0,500,95,95,500,0,0,0,0,false,true};
    default:return {};
    }
}
constexpr bool IsGodlikeDefense(DefenseKind kind) { return kind==DefenseKind::Eternal||kind==DefenseKind::Absolute; }
constexpr int PassiveReduction(DefenseKind kind,unsigned rings) {
    return std::clamp(ResonanceScale(DefenseStats(kind).reduction,rings),0,90);
}
constexpr int PassiveIgnoreChance(DefenseKind kind,unsigned rings) {
    return std::min(5000,ResonanceChance(DefenseStats(kind).ignore,rings));
}
constexpr rpg::Stat DamageAfterAegis(rpg::Stat damage,DefenseKind kind,unsigned rings) {
    return rpg::Percent(damage,100-PassiveReduction(kind,rings));
}
constexpr rpg::Stat GodlikePhysicalFloor(rpg::Stat damage,rpg::Stat incoming,bool godlike,bool ignored) {
    if (ignored) return 0;
    return godlike && incoming>0 ? std::max(damage,std::max<rpg::Stat>(1,rpg::Percent(incoming,2))) : damage;
}
constexpr int AdaptiveAfterHit(int current,DefenseKind kind,unsigned rings) {
    auto p=DefenseStats(kind);
    return std::min(ResonanceScale(p.adaptiveCap,rings),std::clamp(current,0,1000)+ResonanceScale(p.adaptiveStep,rings));
}
struct DefenseState {
    uint32_t mapping = 0, seed = 0, adaptive = 0, cooldownMs = 0;
    constexpr void Bind(uint32_t id, uint32_t itemSeed) {
        if (mapping != id || seed != itemSeed) { mapping=id; seed=itemSeed; adaptive=0; }
    }
    constexpr void Tick(unsigned elapsedMs) { cooldownMs -= std::min(cooldownMs,elapsedMs); }
    constexpr void Hit(DefenseKind kind, unsigned rings) {
        adaptive = static_cast<uint32_t>(AdaptiveAfterHit(static_cast<int>(adaptive),kind,rings));
    }
    constexpr rpg::Stat Emergency(DefenseKind kind, unsigned rings, rpg::Stat remaining, rpg::Stat maximum) {
        const auto p=DefenseStats(kind);
        if (remaining>=64 || maximum<64 || p.emergencyRestore==0 || cooldownMs!=0) return 0;
        cooldownMs=static_cast<uint32_t>(p.cooldownMs);
        return std::max<rpg::Stat>(64,rpg::SignedScale(maximum,std::min(100,ResonanceScale(p.emergencyRestore,rings)),100));
    }
};
constexpr rpg::Stat ReflectedHealthLoss(rpg::Stat before, rpg::Stat after, DefenseKind kind, unsigned rings) {
    return rpg::SignedScale(rpg::Positive(rpg::SignedSub(rpg::Positive(before),rpg::Positive(after))),ResonanceScale(DefenseStats(kind).reflect,rings),100);
}
}
