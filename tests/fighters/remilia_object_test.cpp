#include "object_setup_fixture.h"
#include "fighters/remilia.h"

template CHandleManagerEx<RemiliaObject>::~CHandleManagerEx();

// No battle tick or device is needed to initialize the objects.
void Remilia::Update() { assert(false); }
void Remilia::InitializeAction() { assert(false); }
void Remilia::HandleInput() { assert(false); }
void Remilia::CpuInput() { assert(false); }
void Remilia::StoryInput() { assert(false); }
bool Remilia::HandleCustomEvent(int) { assert(false); return false; }
void RemiliaObject::Update() { assert(false); }

namespace {

typedef CharacterObjectManager<Remilia, RemiliaObject> Manager;

RemiliaObject& Spawn(Remilia& actor, short action, int sequence, float extra = 0) {
    float args[] = {0, 4, static_cast<float>(sequence), 0, extra};
    CharacterObject* object = actor.objects->Create(0, &actor, action, 100, 60, -1, 1, args, 5);
    assert(object->action == action && object->owner == &actor);
    return *static_cast<RemiliaObject*>(object);
}

void TestChildren(Remilia& actor, Manager& pool) {
    RemiliaObject& parent = Spawn(actor, 800, 0);
    assert(parent.sequence == 0 && parent.speed.x == 4 && parent.speed.y == 0);
    assert(parent.collision_limit == 1 && parent.linked_children.size() == 1);
    assert(parent.trail && parent.trail->owner == &parent);
    assert(parent.trail->texture == g_CardBannerTexture && parent.trail->max_samples == 5);
    RemiliaObject* child = parent.linked_children.front();
    assert(child->sequence == 1 && child->duration == 2 && !child->trail);
    assert(child->linked_parent == &parent && child->layer == -1);
    assert(child->position.x == 100 && child->position.y == 60);
    assert(child->direction == -1 && child->parameters[2] == 1);
    pool.ClearObjects();
    assert(pool.Active().empty());

    RemiliaObject& second = Spawn(actor, 854, 2);
    assert(second.collision_limit == 5 && second.linked_children.size() == 1);
    child = second.linked_children.front();
    assert(child->sequence == 6 && child->duration == 7 && child->layer == 1);
    assert(child->linked_parent == &second && child->linked_children.empty());
    pool.ClearObjects();
}

void TestVariants(Remilia& actor, Manager& pool) {
    RemiliaObject& trail = Spawn(actor, 801, 2);
    assert(trail.trail && trail.trail->radius == 20 && trail.trail->max_samples == 20);
    assert(trail.collision_limit == 7 && trail.speed.x == 4);
    assert(Spawn(actor, 816, 4).collision_limit == 1);
    assert(Spawn(actor, 816, 5, 0).collision_limit == 0);
    assert(Spawn(actor, 816, 5, 1).collision_limit == 1);
    assert(Spawn(actor, 816, 6, -1).collision_limit == 1);
    assert(Spawn(actor, 816, 7, 1).collision_limit == 0);

    for (int level = 0; level <= 4; ++level) {
        actor.skill_levels[11] = static_cast<char>(level);
        RemiliaObject& arc = Spawn(actor, 827, 5);
        assert(arc.skill_index == 11 && arc.speed.x == 4);
        assert(arc.collision_limit == (level < 2 ? 3 : level == 2 ? 4 : 5));
    }

    RemiliaObject& masked = Spawn(actor, 853, 6);
    assert(masked.ignore_time_stop == 1 && masked.collision_limit == 1);
    assert(masked.speed.y == 30 && masked.mask);
    assert(masked.mask->scale.x == 10 && masked.mask->scale.y == 10);
    assert(masked.mask->position.x == 100 && masked.mask->position.y == 60);
    assert(masked.mask->direction == -1);
    assert(Spawn(actor, 855, 2).rotation.z == -120);
    assert(Spawn(actor, 856, 2).rotation.z == -60);
    assert(Spawn(actor, 858, 0).channels.alpha == 0);
    assert(Spawn(actor, 901, 6).rotation.x == 85);
    assert(Spawn(actor, 903, 7).channels.alpha == 0);
    assert(Spawn(actor, 1010, 2).sequence == 2);
    pool.ClearObjects();
}

void TestRotation(Remilia& actor, Manager& pool) {
    for (unsigned int seed = 0; seed < 16; ++seed) {
        SeedRandom(seed);
        const float z = static_cast<float>(RandomRange(360));
        const float x = -static_cast<float>(RandomRange(20) + 50);
        const float y = RandomRange(100) < 50 ? 180.0f : 0.0f;
        const float scale = RandomRange(40) * 0.01f + 0.8f;
        const unsigned int next = RandomU32();
        SeedRandom(seed);
        RemiliaObject& tilted = Spawn(actor, seed % 2 ? 826 : 901, 3);
        assert(tilted.rotation.x == x && tilted.rotation.y == y && tilted.rotation.z == z);
        assert(tilted.scale.x == tilted.scale.y && fabs(tilted.scale.x - scale) < 0.0001f);
        assert(RandomU32() == next);
    }
    pool.ClearObjects();
}

} // namespace

int main() {
    ObjectPatterns<11> patterns;
    PlayerInfo player;
    SetupPlayer(player, kRemilia);
    Remilia actor(&player);
    actor.opponent = &actor;
    Manager& pool = *static_cast<Manager*>(actor.objects);
    TestChildren(actor, pool);
    TestVariants(actor, pool);
    TestRotation(actor, pool);
    assert(pool.pool.free_slots.size() == 256);
    return 0;
}
