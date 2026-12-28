#include "framework/scene_manager.h"

#include "framework/scenes.h"

IScene* CSceneManager::Create(int id) {
    switch (id) {
    case kSceneLogo:
        return new CLogo;
    case kSceneOpening:
        return new Opening;
    case kSceneLoading:
        return new CLoading;
    case kSceneTitle:
        return new CTitle;
    case kSceneSelect:
        return new CSelect;
    case kSceneSelectScenario:
        return new CSelectScenario;
    case kSceneBattle:
        return new CBattle;
    case kSceneEnding:
        return new Ending;
    case kSceneSelectSV:
        return new CSelectSV;
    case kSceneLoadingSV:
        return new CLoadingSV;
    case kSceneBattleSV:
        return new CBattleSV;
    case kSceneSelectCL:
        return new CSelectCL;
    case kSceneLoadingCL:
        return new CLoadingCL;
    case kSceneBattleCL:
        return new CBattleCL;
    case kSceneLoadingWatch:
        return new CLoadingWatch;
    case kSceneBattleWatch:
        return new CBattleWatch;
    default:
        return 0;
    }
}
