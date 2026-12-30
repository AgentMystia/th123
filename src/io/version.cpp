#include "io/game_config.h"

// WinMain checks for legacy content before initializing the application.
static bool m_Standalone = true;

void SetStandalone(bool standalone) {
    m_Standalone = standalone;
}

bool IsStandalone() {
    return m_Standalone;
}

unsigned int GameVersion() {
    const unsigned int version = 210;
    return m_Standalone ? version | 0x10000 : version;
}
