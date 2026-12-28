#include "replay/replay.h"

Replay g_Replay;

Replay::Replay() {
    playback_controllers[0].manager = &playback[0];
    playback_controllers[1].manager = &playback[1];
}
