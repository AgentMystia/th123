#include "battle/hud.h"
#include "battle/battle_manager.h"
#include "battle/character.h"
#include "core/math.h"
#include "game/mode.h"
#include "game/network_display.h"
#include "graphics/renderer.h"
#include "input/profile.h"

#include <cstring>

void CInfoManagerStory::Render() {
    g_Renderer.SetCullMode(D3DCULL_NONE);
    g_Renderer.SetBlendMode(kBlendAlpha);
    float offset = (1 - Cos(slide_time * 3)) * 200;
    portraits[0]->Draw(0, -offset);
    portraits[1]->Draw(640, -offset);
    upper.Draw(0, -offset);
    lower.Draw(0, offset);
    effects.Draw(2);
    combos[0].Render();
    combos[1].Render();
    player.DrawCards(offset);
    opponent.DrawCards(offset);
    card_banners[0].Render();
    card_banners[1].Render();
    effects.Draw(1);
    effects.Draw(0);
}

namespace {

inline size_t ProfileNameLength(int side) {
    const PlayerProfile* profile = Profile(side);
    return profile->display_name.size();
}

// The local name uses seven pixels per encoded byte, capped at 112 pixels.
// In replay mode 2, the right side measures the name before skipping the draw.
__forceinline void DrawName(int side, float center, float offset) {
    if (!g_BattleManager->players[side]->control_mode) {
        if (CurrentNetwork()) {
            double width = std::strlen(CurrentNetwork()->identity.names[side]) * 7.0f > 112 ?
                           112 : std::strlen(CurrentNetwork()->identity.names[side]) * 7.0f;
            CurrentNetwork()->name_sprites[side].Draw(
                center - static_cast<float>(width * 0.5), 8 - offset);
        } else if (side || ReplayMode() != kReplayPlayback) {
            double width = ProfileNameLength(side) * 7.0f > 112 ?
                           112 : ProfileNameLength(side) * 7.0f;
            if (!side || ReplayMode() != kReplayPlayback) {
                Profile(side)->name_sprite.Draw(
                    center - static_cast<float>(width * 0.5), 8 - offset);
            }
        }
    }
}

} // namespace

void CInfoManager::Render() {
    g_Renderer.SetCullMode(D3DCULL_NONE);
    g_Renderer.SetBlendMode(kBlendAlpha);
    float offset = (1 - Cos(slide_time * 3)) * 200;
    portraits[0]->Draw(0, -offset);
    portraits[1]->Draw(640, -offset);
    upper.Draw(0, -offset, 26);
    DrawName(0, 175, offset);
    DrawName(1, 461, offset);
    lower.Draw(0, offset);
    effects.Draw(2);
    g_Renderer.SetBlendMode(kBlendAlpha);
    combos[0].Render();
    combos[1].Render();
    gauges[0].DrawCards(offset);
    gauges[1].DrawCards(offset);
    card_banners[0].Render();
    card_banners[1].Render();
    effects.Draw(1);
    g_Renderer.SetBlendMode(kBlendAlpha);
    upper.Draw(0, -offset);
    effects.Draw(0);
}
