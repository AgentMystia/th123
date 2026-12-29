#pragma once

namespace PatchouliObjects {

typedef CharacterObjectManager<Patchouli, PatchouliObject> Manager;

PatchouliObject& Spawn(Patchouli& actor, short action, int sequence, float extra = 0,
                       char direction = -1) {
    float args[] = {30, 4, static_cast<float>(sequence), extra};
    return CreateAtTestPoint<PatchouliObject>(actor, action, args, direction);
}

void TestFrameOffsets(Patchouli& actor, Manager& pool) {
    actor.position.x = 21;
    actor.position.y = 62;
    CharacterFrameData& frame = g_CommonCharacterPatterns[822]->frames[0];
    frame.effect_x = 11;
    frame.effect_y = 25;
    actor.attack_frame = &frame;
    for (int i = 3; i <= 4; ++i) {
        PatchouliObject& source = Spawn(actor, 822, i, 1);
        assert(source.skill_index == 12 && source.collision_limit == 1);
        assert(source.linked_children.size() == 1 && source.children.size() == 1);
        PatchouliObject& child = *source.linked_children.front();
        assert(child.sequence == i && child.action == 822);
        assert(child.position.x == 10 && child.position.y == 87);
        assert(child.parent == &source && child.linked_parent == &source);
        assert(child.rotation.z == 210 && !child.parameters[3]);
        assert(child.linked_children.empty());
    }
    PatchouliObject& sprite = Spawn(actor, 970, 0);
    assert(sprite.action_values[1] == 10 && sprite.action_values[2] == 37);
    PatchouliObject& offset = Spawn(actor, 825, 0);
    assert(offset.action_values[0] == 79 && offset.action_values[1] == -2);
    assert(offset.linked_children.empty() && pool.Active().back()->sequence == 2);
    actor.attack_frame = 0;
    pool.ClearObjects();
}

void TestColumns(Patchouli& actor, Manager& pool) {
    g_GroundHeight[100] = 19;
    SeedRandom(123);
    PatchouliObject& base = Spawn(actor, 830, 0);
    assert(base.speed.y == 60 && base.collision_limit == 1);
    assert(base.mask->position.x == 100 && base.mask->position.y == 19);
    assert(pool.Active().size() == 7 && base.linked_children.empty());
    std::list<CharacterObject*>::iterator it = pool.Active().begin();
    ++it;
    SeedRandom(123);
    for (int i = 0; i < 6; ++i, ++it) {
        CharacterObject& particle = **it;
        float angle = i * 60.0f + (RandomRange(40) - 20);
        assert(particle.sequence == 3 && particle.parameters[0] == angle);
        assert(particle.parameters[1] == 15 && particle.parameters[3] == 0);
        assert(particle.rotation.z == static_cast<float>(RandomRange(360)));
        const float scale = RandomRange(60) * 0.01f + 0.7f;
        assert(std::fabs(particle.scale.x - scale) < 0.000001f);
    }
    pool.ClearObjects();

    for (int level = 3; level <= 4; ++level) {
        actor.skill_levels[9] = static_cast<char>(level);
        PatchouliObject& source = Spawn(actor, 831, 0, 0, 1);
        assert(pool.Active().size() == 14 && source.linked_children.size() == 1);
        assert(source.mask->position.y == 380 && source.mask->scale.y == 2);
        PatchouliObject& mirror = *source.linked_children.front();
        assert(mirror.direction == -1 && mirror.parent == &source);
        assert(mirror.linked_children.empty() && mirror.speed.y == 80);
        if (level == 3) {
            assert(mirror.sequence == 0 && mirror.mask->scale.x == 2);
            assert(mirror.position.x == 121 && mirror.mask->position.y == 62);
        } else {
            assert(mirror.sequence == 3 && mirror.mask->scale.x == 3);
            assert(mirror.position.x == 131 && mirror.mask->position.y == 22);
        }
        pool.ClearObjects();
    }

    PatchouliObject& wide = Spawn(actor, 862, 0);
    float args[] = {0, 0, 3};
    PatchouliObject* child = static_cast<PatchouliObject*>(
        wide.SpawnChild(862, 90, 40, 1, 1, args, 3));
    assert(child->parent == &wide && child->mask->position.y == 520);
    assert(wide.mask->scale.x == 4 && wide.mask->scale.y == 10);
    assert(pool.Active().size() == 14 && pool.Active().back()->action == 831);
    pool.ClearObjects();
}

void TestSpells(Patchouli& actor, Manager& pool) {
    PatchouliObject& layers = Spawn(actor, 854, 0);
    assert(layers.linked_children.size() == 2 && layers.rotation.x == 75);
    assert(layers.linked_children.front()->channels.alpha == 0);
    assert(layers.linked_children.back()->layer == -1);
    float args[] = {-90, 10, 4};
    PatchouliObject* center = static_cast<PatchouliObject*>(
        layers.SpawnChild(854, 0, 0, 1, 1, args, 3));
    assert(center->position.x == 100 && center->position.y == 62);
    assert(center->collision_limit == 99 && center->linked_children.size() == 2);
    assert(center->linked_children.front()->sequence == 5);
    assert(center->linked_children.back()->sequence == 6);
    PatchouliObject& faded = Spawn(actor, 854, 9, 1.25f);
    assert(faded.color == 0x04040404 && faded.scale.y == 1.25f);
    PatchouliObject& arcs = Spawn(actor, 863, 5);
    assert(arcs.linked_children.size() == 5);
    int angle = 0;
    for (std::list<PatchouliObject*>::iterator it = arcs.linked_children.begin();
         it != arcs.linked_children.end(); ++it) {
        PatchouliObject& segment = **it;
        assert(segment.sequence == 4 && segment.parameters[0] == angle);
        assert(segment.trail && segment.trail->radius == 30 && segment.trail->steps == 2);
        angle += 72;
    }
    pool.ClearObjects();
}

void TestDifficulty(Patchouli& actor, Manager& pool) {
    const int delays[] = {60, 40, 30, 20};
    const int ranges[] = {30, 20, 10, 5};
    const int speeds[] = {8, 9, 10, 12};
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        PatchouliObject& ring = Spawn(actor, 900, 3, 6);
        assert(ring.action_values[0] == speeds[i] && ring.linked_children.size() == 6);
        int angle = 0;
        for (std::list<PatchouliObject*>::iterator it = ring.linked_children.begin();
             it != ring.linked_children.end(); ++it) {
            PatchouliObject& child = **it;
            assert(child.rotation.z == angle && child.sequence == 0);
            assert(child.action_data[1] >= delays[i] && child.action_data[1] < delays[i] + ranges[i]);
            angle += 60;
        }
        pool.ClearObjects();
    }
}

void Run() {
    ObjectFixture<Patchouli, PatchouliObject> test(kPatchouli, 25);
    TestFrameOffsets(test.actor, test.pool);
    TestColumns(test.actor, test.pool);
    TestSpells(test.actor, test.pool);
    TestDifficulty(test.actor, test.pool);
}

} // namespace PatchouliObjects
