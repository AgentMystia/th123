#include "game/battle_loader.h"
#include "game/scene_tasks.h"
#include "game/state.h"
#include "game/match.h"
#include "battle/battle_manager.h"

CBattleManagerBase* g_BattleManager;

void CreateBattleManagers() {
    DestroyBattleManagers();
    switch (g_GameMode) {
    case kStoryMode:
        CreateStoryManagers();
        break;
    case kArcadeMode:
        CreateArcadeManagers();
        break;
    case kScenarioMode:
        CreateScenarioManagers();
        break;
    default:
        CreateVersusManagers();
        break;
    }
}

void LoadBattle(MatchSetup* match) {
    g_BattleManager->Load(match);
}
