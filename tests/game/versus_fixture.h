#pragma once

#include "../battle/object_support.h"
#include "../support/hud_design.h"
#include "core/sound.h"
#include "fighters/character_object.h"
#include "fighters/object_trail.h"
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
bool skip_push;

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

// The battle step borrows these lists from the per-character managers.
// Objects themselves are owned by the individual test cases.
class TestObjects : public ICharacterObjectManager {
public:
    virtual CharacterObject* Create(CharacterObject*, Character*, short, float, float,
                                    char, char, const float*, int) { assert(false); return 0; }
    virtual void ClearObjects() { active.clear(); }
    virtual void BeginFrame() { assert(false); }
    virtual void Update() { assert(false); }
    virtual void Draw(char) { assert(false); }
    virtual void DrawShadows() { assert(false); }
    virtual void DrawCollision() { assert(false); }
    virtual void ReplaceOpponent(Character* old_opponent, Character* next) {
        assert((GameMode() == kArcadeMode || GameMode() == kStoryMode) && old_opponent != next);
        assert(old_opponent == g_BattleManager->players[0]->opponent);
        assert(next == g_CharacterManager->Get(1));
    }
    virtual std::list<CharacterObject*>& Active() { return active; }

private:
    std::list<CharacterObject*> active;
};

class Fighter : public Character {
public:
    explicit Fighter(char slot) {
        objects = new TestObjects;
        action = 0;
        owner = controller = this;
        hp = max_hp = 10000;
        pattern = &current_pattern;
        attack_frame = &current_frame;
        decoded = 0;
        use_attack = false;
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
    virtual void SetAction(short id) { action = id; }
    virtual void UpdateState() { assert(false); }
    virtual void Update() { assert(false); }
    virtual void InitializeAction() { assert(false); }
    virtual bool HandleEvent(int) { assert(false); return false; }
    virtual void HandleInput() { assert(false); }
    virtual void DecodeCommands() {
        ++decoded;
        // A single synthetic move lets a press in the replay arm a hitbox.
        if (use_attack && input.buttons[0] == 1) {
            collision = 0;
            collision_limit = 1;
        }
    }
    virtual void ResetRound() {
        Character::ResetRound();
        Trace(player_index ? "reset-right" : "reset-left");
    }

    CharacterPatternData current_pattern;
    CharacterFrameData current_frame;
    unsigned int decoded;
    bool use_attack;
    virtual void CpuInput() { assert(false); }
    virtual void StoryInput() {
        assert((GameMode() == kStoryMode || GameMode() == kScenarioMode) && player_index == 1);
        ++decoded;
    }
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
        if (GameMode() == kStoryMode) {
            assert((id == 64 || id == 66 || id == 67) && layer == 1 && !owner);
            story_effect = id;
            return 0;
        }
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
    virtual void Detach(AnimationObject* target) {
        assert(target == g_BattleManager->players[1]);
        Trace("detach");
    }

    float contact_x, contact_y;
    short story_effect;
};

} // namespace

CBattleManagerBase* g_BattleManager;
CharacterManager* g_CharacterManager;
std::map<unsigned int, short> g_TrackLabels;
unsigned int CurrentTrackKey() { Trace("track"); return 0; }
void PlayStageTrack(const char* path) {
    assert(!path);
    Trace("start");
}

ObjectTrail::~ObjectTrail() { assert(false); }
void ObjectTrail::Advance() { assert(false); }
void ObjectTrail::Draw() { assert(false); }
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

CharacterManager::CharacterManager() {
    release_event = CreateEvent(0, false, false, 0);
    assert(release_event);
}
CharacterManager::~CharacterManager() {
    BOOL closed = CloseHandle(release_event);
    assert(closed);
}
void CharacterManager::Update() {
    Trace("actors");
    // The simulation must refresh both push corrections before movement,
    // including when the current frame has no push box.
    for (int i = 0; i < 2; ++i) {
        g_BattleManager->players[i]->push_x = 999;
        g_BattleManager->players[i]->snapshot.collision_limit = -1;
    }
}
void CharacterManager::AdvanceFrame() {
    // A collision pass updates the snapshots of both players before
    // movement, even when the timeline has no active hit boxes.
    if (g_BattleManager->players[0]->snapshot.collision_limit != -1) {
        assert(g_BattleManager->players[1]->snapshot.collision_limit != -1);
        Trace("hits");
    }
    // Arcade results and story introductions omit the push pass.
    for (int i = 0; i < 2; ++i)
        assert(g_BattleManager->players[i]->push_x == (skip_push ? 999 : 0));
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
void CScenarioData::Initialize(CInputManager* device) {
    input = device;
    Trace("scenario-init");
}
void CScenarioData::Reset() { Trace("reset"); }
signed char CScenarioData::Update() {
    Trace("results");
    return result_status;
}
void CScenarioData::Draw() { Trace("results"); }
