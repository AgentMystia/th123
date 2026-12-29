#include "game/battle_loader.h"

#include "battle/hud.h"
#include "game/arcade.h"

void CreateVersusManagers() {
    g_BattleManager = new CBattleManager;
    g_InfoManager = new CInfoManager;
}

void CreateArcadeManagers() {
    g_BattleManager = new CBattleManagerArcade;
    g_InfoManager = new CInfoManager;
}
