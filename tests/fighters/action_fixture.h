#pragma once

#include "../battle/test_support.h"
#include "../support/direct_input_stub.h"

#include "battle/player_info.h"
#include "core/character_id.h"
#include "fighters/object_trail.h"

#include <cstring>

// Shared by the separate action-start and per-frame test executables.
// Rendering and sound never reach a device in either fixture.
void AttackObject::DrawCollision() { assert(false); }
ObjectTrail::~ObjectTrail() { assert(false); }
void ObjectTrail::Advance() { assert(false); }
void ObjectTrail::Draw() { assert(false); }

static ResourceHandle played_sound;
static unsigned played_sound_count;
void SoundManager::Play(ResourceHandle id) {
    played_sound = id;
    ++played_sound_count;
}
ResourceHandle SoundManager::Load(const char*) { assert(false); return 0; }

namespace {

struct Setup : public PlayerInfo {
    explicit Setup(int id) {
        character = id;
        player_index = palette = 0;
        controller = 0;
        control_mode = 0;
    }
};

void Prepare(CharacterEx& fighter) {
    std::memset(fighter.sounds, 0, sizeof(ResourceHandle) * Character::kSoundCount);
    fighter.opponent = &fighter;
    fighter.ResetRound();
    assert(fighter.action == Character::kIdle);
    assert(fighter.frame == 0 && fighter.duration == 5);
    assert(fighter.attack_frame == fighter.frame_data);
}

// Replace rendering with a log of the last effect created by an action.
struct EffectTrace : CEffectManager<EffectObject> {
    EffectTrace() : previous(g_EffectManager), calls(0) { g_EffectManager = this; }
    virtual ~EffectTrace() { g_EffectManager = previous; }

    virtual EffectObjectBase* Create(short id, float x, float y, char direction, char layer,
                                     AnimationObject* owner) {
        ++calls;
        last_id = id;
        last_x = x;
        last_y = y;
        last_direction = direction;
        last_layer = layer;
        last_owner = owner;
        return 0;
    }

    void Check(AnimationObject& owner, int id, float x, float y, int layer) const {
        assert(calls && last_id == id && last_owner == &owner);
        assert(last_x == x && last_y == y);
        assert(last_direction == owner.direction && last_layer == layer);
    }

    IEffectManager* previous;
    int calls;
    int last_id;
    float last_x;
    float last_y;
    char last_direction;
    char last_layer;
    AnimationObject* last_owner;
};

} // namespace
