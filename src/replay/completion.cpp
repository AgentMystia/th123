#include "replay/replay.h"

bool Replay::Finished() {
    SectionGuard guard(lock);
    // Both conditions are evaluated while the current round is locked.
    return current->Empty() & (last_round == playback_round);
}
