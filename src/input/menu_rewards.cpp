#include "input/menu.h"
#include "input/menu_assets.h"
#include "input/progress.h"
#include "graphics/tile.h"

CTile g_RewardRows;
int g_RewardCount;

void Menu::BuildRewards() {
    g_TextureManager.Release(g_RewardsTexture);
    // Native code constructs two strings and passes only the second to CollectRewards.
    std::string unused;
    std::string text;
    g_RewardCount = GetGameProgress()->CollectRewards(text);
    g_RewardsTexture = g_TextureManager.CreateText(text.c_str(), &g_DialogFont, 512, 512, 0, 0);
    g_RewardRows.SetTexture(g_RewardsTexture, 0, 0, 512, 16);
    GetGameProgress()->Save();
}

void Menu::DrawRewards() {
    for (int i = 0; i < g_RewardCount && i < 32; ++i) {
        g_RewardRows.Draw(60.0f + (i / 16) * 260.0f, 125.0f + (i % 16) * 16.0f, 0, i);
    }
}
