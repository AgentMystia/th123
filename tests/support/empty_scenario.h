#pragma once

#include "game/scenario.h"
#include "io/text_resource.h"

#include <assert.h>

// Fixtures that replace the scenario interpreter still construct its member
// objects. They do not load a script, portraits or any window textures.
template<>
TObjectManagerBase<SystemEffectObject, SystemEffectObjectBase>::~TObjectManagerBase() {
    assert(active.empty());
}

DialogueWindow::DialogueWindow() {}
DialogueWindow::~DialogueWindow() { assert(lines.empty()); }
ScenarioResults::ScenarioResults() : visible(false) {}
ScenarioResults::~ScenarioResults() { assert(design.objects.empty()); }
ScenarioPortrait::~ScenarioPortrait() { assert(false); }

bool __fastcall TextResource::Load(const char*) {
    assert(false);
    return false;
}
