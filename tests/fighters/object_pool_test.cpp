#include "../battle/test_support.h"

#include "battle/player_info.h"
#include "core/character_id.h"
#include "fighters/object_manager.h"
#include "fighters/object_trail.h"
#include "fighters/reimu.h"
#include "../support/direct_input_stub.h"

template CHandleManagerEx<ReimuObject>::~CHandleManagerEx();

// Use the actual actor and pool. The action scripts are the test observations.
static int starts;
static int ticks;
static int trails;
static int collision_draws;

void Reimu::Update() {}
void Reimu::InitializeAction() {}
void Reimu::HandleInput() {}
void Reimu::CpuInput() {}
void Reimu::StoryInput() {}
bool Reimu::HandleCustomEvent(int) { return false; }

void ReimuObject::InitializeAction() {
    assert(action == 802 && frame_data && frame_data->duration == 5);
    assert(frame == 0 && !frame_time);
    ++starts;
}

void ReimuObject::Update() { ++ticks; }
void AttackObject::DrawCollision() { ++collision_draws; }
ObjectTrail::ObjectTrail() : vertices(0) {}
ObjectTrail::~ObjectTrail() { --trails; }
void ObjectTrail::Advance() { ++capture.samples; }
void ObjectTrail::Draw() { ++capture.draws; }

namespace {

typedef CharacterObjectManager<Reimu, ReimuObject> Manager;

ReimuObject* Spawn(Manager& manager, Reimu& controller) {
    float args[] = {2.0f, -5.0f, 1.25f};
    CharacterObject* result = manager.Create(0, &controller, 802, 100, 200, -1, 1, args, 3);
    assert(result->parameters != args && !memcmp(result->parameters, args, sizeof(args)));
    assert(result->position.x == 100 && result->position.y == 200);
    assert(result->direction == -1 && result->layer == 1);
    assert(result->controller == &controller && result->opponent == controller.opponent);
    return static_cast<ReimuObject*>(result);
}

void TestHierarchy(Manager& manager, Reimu& owner, Reimu& controller) {
    assert(manager.owner == &owner && manager.Active().empty());
    assert(manager.pool.entries.size() == 256 && manager.pool.free_slots.size() == 256);

    ReimuObject* parent = Spawn(manager, controller);
    assert(parent->owner == &owner && parent->fighter == &owner && parent->source == &owner);
    assert(parent->textures == owner.textures && parent->patterns == owner.patterns);
    assert(!parent->linked_parent && parent->linked_children.empty());
    ResourceHandle old = parent->handle;
    ReimuObject* child = static_cast<ReimuObject*>(
        parent->SpawnChild(802, 5, 7, 1, -1, 0, 0));
    assert(child->source_object == parent && child->linked_parent == parent);
    assert(parent->linked_children.size() == 1 && parent->linked_children.front() == child);
    assert(child->controller == &controller && child->fighter == &owner && !child->parameters);
    CharacterObject* independent = parent->Spawn(802, 10, 20, -1, 0, 0, 2);
    assert(independent->parameters && independent->controller == &controller);
    assert(parent->linked_children.size() == 1);
    assert(manager.Active().size() == 3 && starts == 3);
    assert(controller.objects->Active().empty());

    // End the parent first. The child survives without a live back-link.
    parent->lifetime = 0;
    manager.Update();
    assert(manager.Active().size() == 2 && !child->linked_parent);
    assert(manager.pool.generations[old.parts.index] == 0);
    ReimuObject* replacement = Spawn(manager, controller);
    assert(replacement->handle.parts.index == old.parts.index);
    assert(replacement->handle.parts.generation != old.parts.generation);
    manager.pool.Free(old);
    assert(manager.pool.generations[old.parts.index] == replacement->handle.parts.generation);
    assert(replacement->linked_children.empty());

    // End the child first. Detach it from the still running parent.
    CharacterObject* last = replacement->SpawnChild(802, 1, 2, 1, -1, 0, 0);
    last->lifetime = 0;
    manager.Update();
    assert(replacement->linked_children.empty());
    assert(manager.Active().size() == 3);
    manager.ClearObjects();
    assert(manager.Active().empty() && manager.pool.free_slots.size() == 256);
}

void TestUpdates(Manager& manager, Reimu& owner, Reimu& controller) {
    ReimuObject* child = Spawn(manager, controller);
    child->trail = new ObjectTrail;
    ++trails;
    ticks = 0;
    capture.samples = 0;
    child->hit_stop = 1;
    controller.time_stop = 1;
    manager.Update();
    assert(child->hit_stop == 1 && !ticks);
    child->ignore_time_stop = 1;
    manager.Update();
    assert(child->hit_stop == 1 && !ticks);
    controller.time_stop = 0;
    manager.Update();
    assert(!child->hit_stop && !ticks && !capture.samples);

    // The controller's time stop is independent from the owner's opponent.
    owner.opponent = &owner;
    controller.time_stop = 1;
    child->ignore_time_stop = 0;
    manager.Update();
    assert(!ticks);
    child->ignore_time_stop = 1;
    manager.Update();
    assert(ticks == 1 && capture.samples == 1);
    controller.time_stop = 0;
    owner.opponent = &controller;
    assert(child->opponent == &owner);
    manager.ReplaceOpponent(&controller, &owner);
    assert(child->opponent == &owner);
    manager.ReplaceOpponent(&owner, &controller);
    assert(child->opponent == &controller);

    capture.draws = 0;
    manager.Draw(-1);
    assert(capture.draws == 0);
    manager.Draw(1);
    assert(capture.draws == 2);
    manager.DrawCollision();
    assert(collision_draws == 1);
    manager.ClearObjects();
    assert(!trails);
}

void TestNextRound(Manager& manager, Reimu& owner, Reimu& controller) {
    ReimuObject* parent = Spawn(manager, controller);
    parent->SpawnChild(802, 0, 0, 1, 1, 0, 0);
    assert(manager.Active().size() == 2);
    owner.unknown_894[7] = 1.25f;
    owner.skill_106_active = true;
    owner.ResetRound();
    assert(owner.action == Character::kIdle && owner.shadow_offset == -6);
    assert(!owner.unknown_894[7] && !owner.skill_106_active);
    assert(manager.Active().empty() && manager.pool.free_slots.size() == 256);
    assert(!owner.base_skill_levels[3] && owner.base_skill_levels[4] == -1);
}

} // namespace

int main() {
    CharacterPatternData pattern;
    pattern.frames.resize(1);
    pattern.frames[0].duration = 5;
    pattern.frames[0].width = 32;
    pattern.frames[0].height = 32;
    pattern.loop = false;
    pattern.previous = pattern.next = 0;
    g_CommonCharacterPatterns[802] = &pattern;
    g_CommonCharacterPatterns[Character::kIdle] = &pattern;
    g_CommonCharacterTextures.push_back(111);

    PlayerInfo player;
    player.character = kReimu;
    player.palette = 0;
    player.player_index = 0;
    player.control_mode = 0;
    player.controller = 0;
    {
        Reimu owner(&player);
        player.player_index = 1;
        Reimu controller(&player);
        owner.time_stop = controller.time_stop = 0;
        owner.opponent = &controller;
        controller.opponent = &owner;
        Manager& manager = *static_cast<Manager*>(owner.objects);
        TestHierarchy(manager, owner, controller);
        TestUpdates(manager, owner, controller);
        TestNextRound(manager, owner, controller);
    }
    g_CommonCharacterPatterns.clear();
    g_CommonCharacterTextures.clear();
    return 0;
}
