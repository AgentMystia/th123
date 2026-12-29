#pragma once

namespace UdongeObjects {

typedef CharacterObjectManager<Udonge, UdongeObject> Manager;

UdongeObject& Spawn(Udonge& actor, short action, int sequence, float angle = 0,
                    float extra = 0) {
    float args[] = {angle, 4, static_cast<float>(sequence), extra};
    return CreateAtTestPoint<UdongeObject>(actor, action, args);
}

void TestStory(Udonge& actor, Manager& pool) {
    actor.sounds[2] = 41;
    // Each of the five spawned sprites samples its own scale before the next
    // heading is chosen. Verify this ordering with the real object pool.
    SeedRandom(281);
    const float turn = static_cast<float>(RandomRange(360));
    RandomRange(20);
    float angles[5], lengths[5], sizes[5];
    for (int i = 0; i < 5; ++i) {
        angles[i] = static_cast<float>(RandomRange(360));
        lengths[i] = static_cast<float>(RandomRange(15) + 10);
        sizes[i] = RandomRange(50) * 0.01f + 0.5f;
    }
    unsigned int next = RandomU32();

    SeedRandom(281);
    UdongeObject& root = Spawn(actor, 910, 4, 60);
    assert(played_sound == 41 && root.channels.alpha == 128);
    assert(root.collision_limit == 0 && root.linked_children.size() == 1);
    UdongeObject* child = root.linked_children.front();
    assert(child->sequence == 3 && child->rotation.z == 60 && child->scale.x == 2);
    assert(child->linked_parent == &root && child->layer == -1);
    assert(pool.Active().size() == 8 && RandomU32() == next);
    std::list<CharacterObject*>::iterator it = pool.Active().begin();
    assert(*it++ == &root && *it++ == child);
    UdongeObject& flash = *static_cast<UdongeObject*>(*it++);
    assert(!flash.linked_parent && flash.sequence == 1 && flash.rotation.z == turn);
    for (int i = 0; i < 5; ++i, ++it) {
        CharacterObject& spark = **it;
        assert(spark.action == 800 && spark.sequence == 2 && spark.layer == 1);
        assert(spark.parameters[0] == angles[i] && spark.parameters[1] == lengths[i]);
        assert(spark.scale.x == sizes[i] && spark.scale.y == sizes[i]);
    }
    pool.ClearObjects();

    played_sound = 0;
    UdongeObject& moving = Spawn(actor, 920, 14);
    assert(played_sound == 41 && moving.speed.x == 4 && moving.speed.y == 0);
    assert(moving.collision_limit == 1 && moving.linked_children.size() == 1);
    assert(moving.linked_children.front()->sequence == 17);
    assert(moving.linked_children.front()->layer == -1);
    assert(pool.Active().size() == 5);
    actor.position.x = 90;
    actor.position.y = -40;
    assert(Spawn(actor, 911, 0).action_values[1] == 0);
    assert(Spawn(actor, 912, 4).scale.x == 35);
    pool.ClearObjects();
}

void TestSpread(Udonge& actor, Manager& pool) {
    for (int level = 0; level <= 3; ++level) {
        UdongeObject& root = Spawn(actor, 826, 1, 45, static_cast<float>(level));
        assert(root.rotation.z == 45 && root.center.y == 80 && root.collision_limit == 1);
        const unsigned int count = level ? level * 2 - 1 : 0;
        assert(root.children.size() == count && root.linked_children.size() == count);
        std::list<UdongeObject*>::iterator it = root.linked_children.begin();
        for (; it != root.linked_children.end(); ++it) {
            UdongeObject& child = **it;
            assert(child.parent == &root && child.linked_parent == &root);
            assert(child.parameters[3] == 0 && child.linked_children.empty());
            assert(child.collision_limit == 1 && child.rotation.z == -child.parameters[0] *
                   child.direction);
        }
        pool.ClearObjects();
    }
}

void TestTrail(Udonge& actor, Manager& pool) {
    // The same action supplies two strips. Make the frame selection visible
    // through the UV rectangle in the real strip initializer.
    CharacterPatternData* strip = g_CommonCharacterPatterns[991];
    CharacterFrameData larger;
    larger.width = 290;
    larger.height = 40;
    strip->frames.push_back(larger);
    UdongeObject& basic = Spawn(actor, 800, 4);
    UdongeObject& second = Spawn(actor, 860, 1);
    assert(basic.trail && basic.trail->radius == 10 && basic.trail->max_samples == 5);
    assert(basic.trail->uv_width == 0.5f && basic.trail->uv_height == 0.5f);
    assert(second.trail && second.trail->radius == 5 && second.trail->max_samples == 120);
    assert(second.trail->uv_width == 1 && second.trail->uv_height == 1);
    assert(second.action_data[0] == 255 && second.trail->blend == kBlendAdd);
    pool.ClearObjects();
}

void TestBurst(Udonge& actor, Manager& pool) {
    SeedRandom(83);
    UdongeObject& origin = Spawn(actor, 859, 6);
    assert(origin.collision_limit == 1 && origin.linked_children.empty());
    assert(pool.Active().size() == 36);
    std::list<CharacterObject*>::iterator it = pool.Active().begin();
    assert(*it++ == &origin);
    for (int i = 0; i < 3; ++i, ++it) {
        assert((*it)->sequence == 7);
    }
    for (int arm = 0; arm < 4; ++arm) {
        for (int n = 0; n < 8; ++n, ++it) {
            CharacterObject& part = **it;
            assert(part.sequence == 10 && part.action_values[0] >= 11);
            assert(part.parameters[0] >= -arm * 60 - 35 && part.parameters[0] < -arm * 60 + 35);
            assert(part.parameters[1] >= n * 7 + 12 && part.parameters[1] < n * 7 + 18);
        }
    }
    assert(it == pool.Active().end());
    actor.boost_level = 3;
    assert(Spawn(actor, 859, 4).channels.alpha == 180);
    pool.ClearObjects();
}

void Run() {
    ObjectFixture<Udonge, UdongeObject> test(kUdonge, 18);
    TestStory(test.actor, test.pool);
    TestSpread(test.actor, test.pool);
    TestTrail(test.actor, test.pool);
    TestBurst(test.actor, test.pool);
}

} // namespace UdongeObjects
