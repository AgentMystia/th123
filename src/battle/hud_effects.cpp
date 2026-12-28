#include "battle/info_manager.h"
#include "sound/track.h"

void CInfoManagerBase::CreateCenteredEffect(short id) {
    effects.Create(id, 320, 240, 1, 0, 0);
}

void CInfoManagerBase::ShowTrackLabel(float y) {
    std::map<unsigned int, short>::iterator it = g_TrackLabels.find(CurrentTrackKey());
    if (it != g_TrackLabels.end()) {
        effects.Create(it->second, 2000, y, 1, 0, 0);
    }
}
