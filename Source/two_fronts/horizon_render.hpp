#pragma once

#include <array>
#include <limits>

#include "engine/assets.hpp"
#include "engine/load_clx.hpp"
#include "engine/palette.h"
#include "engine/render/clx_render.hpp"
#include "player.h"
#include "two_fronts/horizon.hpp"

namespace devilution::two_fronts {

inline HorizonVisualState CurrentHorizonVisualState(const Player &player)
{
    return player._pmode == PM_BLOCK ? HorizonVisualState::Block : HorizonVisualState::Standby;
}

// The original CLX contains indices into its own RGB palette, not the level
// palette. Translate once per logical palette revision; preserve CLX transparency.
inline const uint8_t *HorizonTranslation()
{
    static const auto palette = LoadAsset(HorizonPalette);
    if (!palette || palette->size != 256U * 3U)
        return nullptr;
    static std::array<SDL_Color, 256> previous {};
    static std::array<uint8_t, 256> translation {};
    static bool ready = false;
    bool changed = !ready;
    for (unsigned i = 0; i < previous.size() && !changed; ++i) {
        const auto &a = previous[i];
        const auto &b = logical_palette[i];
        changed = a.r != b.r || a.g != b.g || a.b != b.b;
    }
    if (changed) {
        previous = logical_palette;
        for (unsigned i = 0; i < translation.size(); ++i) {
            const int r = static_cast<uint8_t>(palette->data[i * 3]);
            const int g = static_cast<uint8_t>(palette->data[i * 3 + 1]);
            const int b = static_cast<uint8_t>(palette->data[i * 3 + 2]);
            int best = std::numeric_limits<int>::max();
            for (unsigned j = 1; j < previous.size(); ++j) {
                const int dr = r - previous[j].r;
                const int dg = g - previous[j].g;
                const int db = b - previous[j].b;
                const int distance = dr * dr * 3 + dg * dg * 6 + db * db;
                if (distance < best) {
                    best = distance;
                    translation[i] = static_cast<uint8_t>(j);
                }
            }
        }
        ready = true;
    }
    return translation.data();
}

inline void DrawHorizonActor(const Surface &out, const Player &player, Point feet, bool behindActor)
{
    if (player._pmode == PM_DEATH || !player.HasEquippedHorizon())
        return;
    static const auto art = LoadOptionalClx(HorizonDirectionalArt.data());
    const auto *translation = HorizonTranslation();
    if (!art || art->numSprites() != 16 || translation == nullptr)
        return;
    const auto state = CurrentHorizonVisualState(player);
    const auto sprite = (*art)[HorizonDirectionalFrame(state, static_cast<unsigned>(player._pdir))];
    const Item &left = player.InvBody[INVLOC_HAND_LEFT];
    const bool oppositeHand = !left.isEmpty() && left._iStatFlag && player.HelysEquipItem(left).kind == EquipKind::Horizon;
    const auto anchor = HorizonActorAnchor(state, static_cast<unsigned>(player._pdir), oppositeHand);
    if (anchor.behind != behindActor)
        return;
    ClxDrawTRN(out, { feet.x + anchor.x - sprite.width() / 2, feet.y + anchor.y }, sprite, translation);
}

inline void DrawHorizonFirstPerson(const Surface &out, const Player &player)
{
    if (player._pmode == PM_DEATH || !player.HasEquippedHorizon())
        return;
    static const auto art = LoadOptionalClx(HorizonFieldArt.data());
    const auto *translation = HorizonTranslation();
    if (!art || art->numSprites() != 2 || translation == nullptr)
        return;
    const auto state = CurrentHorizonVisualState(player);
    const auto sprite = (*art)[HorizonFieldFrame(state)];
    // Camera-local equipment, lowered when idle; expanded original sprite
    // rises into the view during native block. Translucent to retain visibility.
    const int x = state == HorizonVisualState::Block ? out.w() / 2 : out.w() * 3 / 4;
    ClxDrawBlendedTRN(out, { x - sprite.width() / 2, out.h() - 1 }, sprite, translation);
}

} // namespace devilution::two_fronts
