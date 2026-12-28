#include "game/scene_menus.h"

#include "input/menu.h"

void CloseSceneMenus() {
    CloseMenus();
}

void SuspendSceneMenus(bool suspend) {
    SuspendMenus(suspend);
}
