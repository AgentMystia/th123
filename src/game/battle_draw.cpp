#include "battle/battle_manager.h"
#include "background/manager.h"
#include "battle/effect_manager.h"
#include "battle/info_manager.h"
#include "game/character_manager.h"
#include "game/common.h"
#include "graphics/renderer.h"

void CBattleManagerBase::DrawWorld() {
    g_BackgroundManager->DrawBack();
    g_Renderer.SetBlendMode(kBlendAlpha);
    g_Renderer.SetFilterMode(kFilterLinear);
    g_CharacterManager->DrawShadows();
    g_Renderer.SetFilterMode(kFilterPoint);
    g_BackgroundManager->DrawMiddle();

    g_CharacterManager->DrawObjects(-2);
    g_CharacterManager->DrawCutIns();
    g_CharacterManager->DrawTrails();
    g_EffectManager->Draw(-1);
    g_CharacterManager->DrawObjects(-1);
    g_CharacterManager->DrawCharacters();

    g_BackgroundManager->DrawFront();
    g_CharacterManager->DrawObjects(1);
    g_CharacterManager->DrawObjects(2);
    g_EffectManager->Draw(1);
    g_CharacterManager->DrawObjects(3);
}

void CBattleManagerBase::Draw() {
    g_Renderer.Clear();
    DrawWorld();
    g_InfoManager->Render();
    DrawFrameRate();
}
