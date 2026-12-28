#pragma once

#include "../battle/object_support.h"
#include "../support/hud_design.h"
#include "core/sound.h"
#include "game/character_manager.h"
#include "game/match.h"
#include "game/mode.h"
#include "game/state.h"
#include "game/versus.h"
#include "input/profile.h"
#include "sound/track.h"
#include "../support/empty_scenario.h"

#include <stdio.h>
#include <string>

// A single trace spans the virtual hooks and the subsystem boundaries.
// Keep the frame loop, contact helpers, HUD ownership and camera in production code.
namespace {

std::string calls;
signed char result_status;

void Trace(const char* what) {
    if (!calls.empty())
        calls += ' ';
    calls += what;
}

void Expect(const char* expected) {
    if (calls != expected)
        fprintf(stderr, "expected %s, got %s\n", expected, calls.c_str());
    assert(calls == expected);
    calls.clear();
}

class Fighter : public Character {
public:
    explicit Fighter(char slot) {
        attack_frame = &current_frame;
        decoded = 0;
        opponent = 0;
        input_device = 0;
        player_index = slot;
        background_time = 0;
        round_ready = false;
        knocked_out = false;
        hold_down = false;
        round_score = 0;
        direction = slot == 0 ? 1 : -1;
        position.x = slot == 0 ? 400.0f : 880.0f;
        position.y = 0;
    }
    virtual void UpdateState() { assert(false); }
    virtual void Update() { assert(false); }
    virtual void InitializeAction() { assert(false); }
    virtual bool HandleEvent(int) { assert(false); return false; }
    virtual void HandleInput() { assert(false); }
    virtual void DecodeCommands() { ++decoded; }
    virtual void ResetRound() { Trace(player_index ? "reset-right" : "reset-left"); }

    CharacterFrameData current_frame;
    unsigned int decoded;
    virtual void CpuInput() { assert(false); }
    virtual void NoCardInput() { assert(false); }
};

class TracedBattle : public CBattleManager {
public:
    virtual void SetPhase(int next) {
        Trace("phase");
        phase = next;
    }

    virtual void UpdateInputs() { Trace("inputs"); }

    virtual void ScoreRound() {
        Trace("score");
        CBattleManager::ScoreRound();
    }

    virtual void AdvanceFrame() {
        Trace("frame");
        CBattleManager::AdvanceFrame();
    }
};

class FrameHud : public CInfoManagerBase {
public:
    FrameHud() : cue(false) { slide_time = 0; }

    virtual void Initialize() { Trace("hud-init"); }
    virtual void Update() {
        Trace("hud");
        assert(!g_BattleManager->fight_ready);
        if (cue)
            g_BattleManager->fight_ready = 1;
    }
    virtual void Render() { Trace("hud"); }
    virtual void CreateSpiritEffect(int, int, int) { assert(false); }

    bool cue;
};

class FrameEffects : public IEffectManager {
public:
    virtual void Load(const char*, unsigned int) { assert(false); }
    virtual void Clear() { assert(false); }
    virtual EffectObjectBase* Create(short id, float x, float y, char direction, char layer,
                                     AnimationObject* owner) {
        assert(id == 81 && direction == -1 && layer == 1 && !owner);
        contact_x = x;
        contact_y = y;
        Trace("contact");
        return 0;
    }
    virtual void ClearObjects() { Trace("clear-effects"); }
    virtual void Update() { Trace("effects"); }
    virtual void Draw(char layer) {
        assert(layer == -1 || layer == 1);
        Trace(layer == -1 ? "effects:-1" : "effects:1");
    }
    virtual void Reserved() { assert(false); }
    virtual void Detach(AnimationObject*) { assert(false); }

    float contact_x, contact_y;
};

} // namespace

CBattleManagerBase* g_BattleManager;
CharacterManager* g_CharacterManager;
std::map<unsigned int, short> g_TrackLabels;
PlayerProfile* Profile(int) { assert(false); return 0; }
unsigned int CurrentTrackKey() { Trace("track"); return 0; }
void PlayStageTrack(const char* path) {
    assert(!path);
    Trace("start");
}

void CBattleManagerBase::ResolveAttacks() { Trace("hits"); }
void PracticeSettings::Update() { Trace("practice"); }
void BackgroundManager::Update() { Trace("background"); }
void BackgroundManager::DrawBack() { Trace("back"); }
void BackgroundManager::DrawMiddle() {
    assert(capture.filter == kFilterPoint);
    Trace("middle");
}
void BackgroundManager::DrawFront() { Trace("front"); }
void CRenderer::Clear() { Trace("clear"); }
void DrawFrameRate() { Trace("fps"); }

CharacterManager::CharacterManager() {}
CharacterManager::~CharacterManager() {}
void CharacterManager::Update() {
    Trace("actors");
    // The simulation must refresh both push corrections before movement,
    // including when the current frame has no push box.
    for (int i = 0; i < 2; ++i)
        g_BattleManager->players[i]->push_x = 999;
}
void CharacterManager::AdvanceFrame() {
    for (int i = 0; i < 2; ++i)
        assert(g_BattleManager->players[i]->push_x == 0);
    Trace("advance");
}
void CharacterManager::DrawShadows() {
    assert(capture.blend == kBlendAlpha && capture.filter == kFilterLinear);
    Trace("shadows");
}
void CharacterManager::DrawCharacters() { Trace("fighters"); }
void CharacterManager::DrawTrails() { Trace("trails"); }
void CharacterManager::DrawCutIns() { Trace("cut-ins"); }
void CharacterManager::DrawObjects(char layer) {
    switch (layer) {
    case -2: Trace("objects:-2"); break;
    case -1: Trace("objects:-1"); break;
    case 1: Trace("objects:1"); break;
    case 2: Trace("objects:2"); break;
    case 3: Trace("objects:3"); break;
    default: assert(false);
    }
}

template CHandleManagerEx<SystemEffectObject>::~CHandleManagerEx();

CScenarioData::CScenarioData() {}
CScenarioData::~CScenarioData() {}
void CScenarioData::Initialize(CInputManagerCluster* cluster) {
    input = cluster;
    Trace("scenario-init");
}
void CScenarioData::Reset() { Trace("reset"); }
signed char CScenarioData::Update() {
    Trace("results");
    return result_status;
}
void CScenarioData::Draw() { Trace("results"); }
