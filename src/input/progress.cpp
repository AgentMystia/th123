#include "input/progress.h"

GameProgress* GetGameProgress() {
    return &g_GameProgress;
}

// The initial weather and track tables use these same container types.
// Instantiate cleanup outside LTCG so the progress tables and application
// startup share the public tree erase helpers, including their unwind code.
template GameProgress::CardCounts::~map();
template GameProgress::Rewards::~set();
