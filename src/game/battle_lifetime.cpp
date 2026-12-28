#include "game/versus.h"

// The derived destructor is implicit. The base owns the six contact lists.
CBattleManager::CBattleManager() {}

CBattleManagerBase::CBattleManagerBase() {}
CBattleManagerBase::~CBattleManagerBase() {}
