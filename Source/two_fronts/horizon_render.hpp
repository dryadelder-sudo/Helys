#pragma once

#include <algorithm>
#include <array>
#include <cstring>
#include <limits>

#include "engine/assets.hpp"
#include "engine/load_clx.hpp"
#include "engine/palette.h"
#include "engine/render/clx_render.hpp"
#include "player.h"
#include "two_fronts/horizon.hpp"
#include "two_fronts/native_gear.hpp"

namespace devilution::two_fronts {

inline HorizonVisualState CurrentHorizonVisualState(const Player &player)
{
    return player._pmode == PM_BLOCK ? HorizonVisualState::Block : HorizonVisualState::Standby;
}

// The original CLX contains indices into its own RGB palette, not the level
// palette. Lazily translate only the requested tint per palette revision.
inline uint8_t HorizonNearestFieldColor(HorizonRGB color,bool chromatic)
{
    int best=std::numeric_limits<int>::max();
    uint8_t index=1;
    for (unsigned j=1;j<logical_palette.size();++j) {
        const auto &p=logical_palette[j];
        const int distance=chromatic ? HorizonFieldColorDistance(color,{p.r,p.g,p.b})
            : HorizonColorDistance(color[0],color[1],color[2],p.r,p.g,p.b);
        if (distance<best) { best=distance; index=static_cast<uint8_t>(j); }
    }
    return index;
}

inline const uint8_t *HorizonTranslation(HorizonTint tint = HorizonTint::Cyan)
{
    static const auto palette = LoadAsset(HorizonPalette);
    if (!palette || palette->size != 256U * 3U) return nullptr;
    static std::array<SDL_Color,256> previous{};
    constexpr unsigned count=static_cast<unsigned>(HorizonTint::Count);
    static std::array<std::array<uint8_t,256>,count> translations{};
    static std::array<bool,count> translated{};
    static bool ready=false;
    bool changed=!ready;
    for (unsigned i=0;i<previous.size()&&!changed;++i) {
        const auto &a=previous[i];
        const auto &b=logical_palette[i];
        changed=a.r!=b.r||a.g!=b.g||a.b!=b.b;
    }
    if (changed) {
        previous=logical_palette;
        translated.fill(false);
        ready=true;
    }
    const auto variant=static_cast<unsigned>(tint);
    auto &translation=translations[variant];
    if (!translated[variant]) {
        for (unsigned i=0;i<translation.size();++i) {
            const HorizonRGB source{static_cast<uint8_t>(palette->data[i*3]),static_cast<uint8_t>(palette->data[i*3+1]),static_cast<uint8_t>(palette->data[i*3+2])};
            const auto color=HorizonTintEnergy(source,tint);
            translation[i]=HorizonNearestFieldColor(color,tint!=HorizonTint::Cyan&&HorizonIsEnergy(source));
        }
        translated[variant]=true;
    }
    return translation.data();
}

// Decode through the native CLX renderer, preserving its transparent runs.
// All translated visible pixels are nonzero. Resample only the isolated field,
// never the scene or the actor; clip to the actual viewport before writing.
inline void DrawScaledHorizon(const Surface &out, ClxSprite sprite, const uint8_t *translation, int centerX, int bottomY, int height)
{
    if (height <= 0 || sprite.width() == 0 || sprite.height() == 0)
        return;

    static OwnedSurface scratch(96, 144);
    if (sprite.width() > scratch.w() || sprite.height() > scratch.h())
        return;
    const Surface src = scratch.subregion(0, 0, sprite.width(), sprite.height());
    for (int y = 0; y < src.h(); ++y)
        std::memset(src.at(0, y), 0, static_cast<size_t>(src.w()));
    ClxDrawTRN(src, { 0, src.h() - 1 }, sprite, translation);

    const int width = std::max(1, (src.w() * height + src.h() / 2) / src.h());
    const int left = centerX - width / 2;
    const int top = bottomY - height + 1;
    const int endX = std::min(out.w(), left + width);
    const int endY = std::min(out.h(), top + height);
    for (int y = std::max(0, top); y < endY; ++y) {
        const int sy = (y - top) * src.h() / height;
        for (int x = std::max(0, left); x < endX; ++x) {
            const int sx = (x - left) * src.w() / width;
            const uint8_t pixel = *src.at(sx, sy);
            if (pixel != 0)
                *out.at(x, y) = pixel;
        }
    }
}

inline bool HorizonOppositeHand(const Player &player)
{
    const Item &left = player.InvBody[INVLOC_HAND_LEFT];
    return !left.isEmpty() && left._iStatFlag && player.HelysEquipItem(left).kind == EquipKind::Horizon && player.CanUseItem(left);
}

// The actor sprite uses legacy handedness, but the FPS camera follows
// the visible inventory positions. HorizonViewAnchor's true means RIGHT.
inline bool HorizonFirstPersonOnRight(const Player &player)
{
    return !HorizonOppositeHand(player);
}

inline HorizonTint PlayerHorizonTint(const Player &player)
{
    for (const auto hand:{INVLOC_HAND_LEFT,INVLOC_HAND_RIGHT}) {
        const auto &item=player.InvBody[hand];
        if (!item.isEmpty() && item._iStatFlag && player.HelysEquipItem(item).kind==EquipKind::Horizon && player.CanUseItem(item))
            return EquippedHorizonTint(item);
    }
    return HorizonTint::Cyan;
}

// Sample the exact actor CLX already selected by the native animation engine.
// Never draw or export an alternate actor; this temporary coverage mask only
// informs the custom field's small per-frame placement correction.
inline HorizonPoseDelta HorizonActorPoseDelta(ClxSprite actor, HorizonActorPlacement anchor, int shieldHeight)
{
    static OwnedSurface scratch(512, 512);
    if (actor.width() == 0 || actor.height() == 0 || actor.width() > scratch.w() || actor.height() > scratch.h())
        return { 0, 0 };
    static const auto maskTranslation = [] {
        std::array<uint8_t, 256> table {};
        table.fill(1);
        table[0] = 0;
        return table;
    }();
    const Surface src = scratch.subregion(0, 0, actor.width(), actor.height());
    for (int y = 0; y < src.h(); ++y)
        std::memset(src.at(0, y), 0, static_cast<size_t>(src.w()));
    ClxDrawTRN(src, { 0, src.h() - 1 }, actor, maskTranslation.data());
    const int centerX = actor.width() / 2 + anchor.x;
    const int centerY = actor.height() - 1 + anchor.y - shieldHeight / 2;
    return HorizonPoseCorrection(centerX, centerY, [&](int x, int y) {
        return x >= 0 && y >= 0 && x < src.w() && y < src.h() && *src.at(x, y) != 0;
    });
}

inline void DrawHorizonActor(const Surface &out, const Player &player, ClxSprite actor, Point feet, bool behindActor)
{
    if (player._pmode == PM_DEATH || !player.HasEquippedHorizon())
        return;
    static const auto art = LoadOptionalClx(HorizonDirectionalArt.data());
    const auto *translation = HorizonTranslation(PlayerHorizonTint(player));
    if (!art || art->numSprites() != 16 || translation == nullptr)
        return;
    const auto state = CurrentHorizonVisualState(player);
    const auto sprite = (*art)[HorizonDirectionalFrame(state, static_cast<unsigned>(player._pdir))];
    const auto anchor = HorizonActorAnchor(state, static_cast<unsigned>(player._pdir), HorizonOppositeHand(player));
    if (anchor.behind != behindActor)
        return;
    const int height = HorizonActorRenderHeight(state, sprite.height());
    const auto delta = state == HorizonVisualState::Standby ? HorizonActorPoseDelta(actor, anchor, height) : HorizonPoseDelta { 0, 0 };
    DrawScaledHorizon(out, sprite, translation, feet.x + anchor.x + delta.x, feet.y + anchor.y + delta.y, height);
}

inline void DrawHorizonFirstPerson(const Surface &out, const Player &player, HorizonTint tint)
{
    if (player._pmode == PM_DEATH || !player.HasEquippedHorizon())
        return;
    static const auto art = LoadOptionalClx(HorizonFieldArt.data());
    const auto *translation = HorizonTranslation(tint);
    if (!art || art->numSprites() != 2 || translation == nullptr)
        return;
    const double progress = double(player.AnimInfo.getAnimationProgress()) / AnimationInfo::baseValueFraction;
    const double phase = HorizonGuardPhase(HorizonBlockPose(player._pmode == PM_BLOCK, progress));
    const auto sprite = (*art)[HorizonFieldFrame(phase > 0.0 ? HorizonVisualState::Block : HorizonVisualState::Standby)];
    // The indexed CLX already contains a translucent stippled interior;
    // a second 50% blend washed out its energy and made it hard to see.
    const bool mirrored = HorizonFirstPersonOnRight(player);
    const auto idle = HorizonViewAnchor(HorizonVisualState::Standby, out.w(), out.h(), mirrored);
    const auto active = HorizonViewAnchor(HorizonVisualState::Block, out.w(), out.h(), mirrored);
    const auto lerp = [phase](int a, int b) { return static_cast<int>(a + (b-a)*phase + .5); };
    DrawScaledHorizon(out, sprite, translation, lerp(idle.centerX, active.centerX), lerp(idle.bottomY, active.bottomY), lerp(idle.height, active.height));
}

} // namespace devilution::two_fronts
