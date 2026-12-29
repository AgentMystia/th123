#include "game/battle_loader.h"

#include "battle/hud.h"
#include "game/arcade.h"
#include "game/story_manager.h"

void CreateVersusManagers() {
    g_BattleManager = new CBattleManager;
    g_InfoManager = new CInfoManager;
}

void CreateArcadeManagers() {
    g_BattleManager = new CBattleManagerArcade;
    g_InfoManager = new CInfoManager;
}

void CreateScenarioManagers() {
    g_BattleManager = new CBattleManagerStory;
    g_InfoManager = new CInfoManagerStory;
}

void CreateStoryManagers() {
    g_BattleManager = new CBattleManagerStory;
    g_InfoManager = new CInfoManagerStory;
    g_StoryManager = new StoryManager;
}

void DestroyBattleManagers() {
    if (g_BattleManager) {
        delete g_BattleManager;
        g_BattleManager = 0;
    }
    if (g_InfoManager) {
        delete g_InfoManager;
        g_InfoManager = 0;
    }
    if (g_StoryManager) {
        delete g_StoryManager;
        g_StoryManager = 0;
    }
}
