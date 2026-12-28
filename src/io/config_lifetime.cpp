#include "io/game_config.h"

GameConfig g_Config;

GameConfig* GetGameConfig() {
    return &g_Config;
}
