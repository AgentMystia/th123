#include "battle/hud.h"

CInfoManagerBase::CInfoManagerBase() {
    g_InfoManager = this;
}

CInfoManager::CInfoManager() {
    Load();
}

CInfoManagerStory::CInfoManagerStory() {
    Load();
}
