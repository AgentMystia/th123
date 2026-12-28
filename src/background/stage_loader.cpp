#include "background/manager.h"
#include "background/stages.h"

void BackgroundManager::LoadStage(int stage, float opacity_step) {
    BackgroundBase* layer;
    switch (stage) {
    case 0:  layer = new BGCommon(0, 0, 0); break;
    case 1:  layer = new BGCommon(1, 0, 0); break;
    case 2:  layer = new BG02(); break;
    case 3:  layer = new BGCommon(3, 0, 0); break;
    case 4:  layer = new BG04(); break;
    case 5:  layer = new BGCommon(5, 0, 0); break;
    case 6:  layer = new BGCommon(6, 0, 0); break;
    case 10: layer = new BGCommon(10, 86, 0); break;
    case 11: layer = new BGCommon(11, 86, 0); break;
    case 12: layer = new BG12(); break;
    case 13: layer = new BGCommon(13, 86, 0); break;
    case 14: layer = new BGCommon(14, 0, 0); break;
    case 15: layer = new BGCommon(15, 86, 0); break;
    case 16: layer = new BG16(); break;
    case 17: layer = new BGCommon(17, 86, 0); break;
    case 18: layer = new BGCommon(18, 0, 0); break;
    case 30: layer = new BGCommon(30, 86, 1); break;
    case 31: layer = new BGCommon(31, 86, 1); break;
    case 32: layer = new BGCommon(32, 86, 1); break;
    case 33: layer = new BG33(); break;
    case 34: layer = new BG34(); break;
    case 35: layer = new BGCommon(35, 86, 1); break;
    case 36: layer = new BG36(); break;
    case 37: layer = new BG37(); break;
    case 38: layer = new BG38(); break;
    default: layer = new BGCommon(0, 0, 0); break;
    }

    // The first layer is immediately visible. The incoming fade uses
    // the requested rate and all outgoing layers lose 1% each tick.
    if (!layers.empty()) {
        if (opacity_step != 0) {
            layer->SetFade(BackgroundBase::kAppearing, opacity_step);
        } else {
            layer->SetFade(BackgroundBase::kVisible, 0);
        }
        for (Layers::iterator it = layers.begin(); it != layers.end(); ++it) {
            (*it)->SetFade(BackgroundBase::kDisappearing, -0.01f);
        }
    } else {
        layer->SetFade(BackgroundBase::kVisible, 0);
    }
    layers.push_back(layer);
}
