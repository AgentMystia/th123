#include "game/network_display.h"
#include "io/game_config.h"
#include "replay/replay.h"

void CNetworkBase::CopyReplayInputs() {
    if (replay) {
        replay_lock.Enter();
        replay->CopyInputs(recorded_inputs);
        replay_lock.Leave();
    }
}

void CNetworkBase::SaveWatchReplay() {
    if (GetGameConfig()->replay_save_mode == 0 || GetGameConfig()->replay_save_mode == 2) {
        SectionGuard guard(replay_lock);
        // The live playback queue has already consumed some of the round.
        // Rebuild it from the retained inputs for this save only.
        replay->ClearInputs();
        for (std::deque<unsigned short>::iterator i = recorded_inputs.begin();
             i != recorded_inputs.end(); ++i) {
            replay->PushInput(*i);
        }
        char path[MAX_PATH];
        replay->MakePath(path, identity.names[0], identity.names[1]);
        replay->Save(path);
        replay->ClearInputs();
    }
}
