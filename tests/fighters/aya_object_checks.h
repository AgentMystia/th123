#pragma once

namespace AyaObjects {

typedef CharacterObjectManager<Aya, AyaObject> Manager;

AyaObject& Spawn(Aya& actor, short action, int sequence, float angle = 25) {
    float args[] = {angle, 4, static_cast<float>(sequence)};
    return CreateAtTestPoint<AyaObject>(actor, action, args);
}

void TestSkills(Aya& actor, Manager& pool) {
    const short actions[] = {817, 822};
    for (int i = 0; i < 2; ++i) {
        AyaObject& origin = Spawn(actor, actions[i], 0);
        assert(origin.collision_limit == 1 && origin.skill_index == 9 + i);
        assert(origin.rotation.z == 25 && pool.Active().size() == 2);
        AyaObject* next = static_cast<AyaObject*>(pool.Active().back());
        assert(next->action == actions[i] && next->sequence == 1);
        assert(!next->linked_parent && next->position.x == origin.position.x);
        AyaObject& tilt = Spawn(actor, actions[i], 2);
        assert(tilt.rotation.x == -25 && tilt.scale.x == tilt.scale.y);
        assert(tilt.action_values[0] >= 10 && tilt.action_values[0] < 30);
        pool.ClearObjects();
    }
    for (int level = 2; level <= 4; ++level) {
        actor.skill_levels[7] = static_cast<char>(level);
        AyaObject& tilt = Spawn(actor, 826, 1);
        assert(tilt.collision_limit == level - 1 && tilt.scale.x == 0.25f);
        assert(tilt.rotation.x == 25 && tilt.rotation.y == 4);
    }
    pool.ClearObjects();
}

void TestAim(Aya& actor, Manager& pool) {
    actor.position.x = 10;
    actor.position.y = 100;
    AyaObject& aimed = Spawn(actor, 856, 1);
    assert(aimed.trail && aimed.trail->radius == 100 && aimed.trail->max_samples == 10);
    assert(aimed.rotation.z == -10 && aimed.parameters[0] == -10);
    actor.position.y = -200;
    assert(Spawn(actor, 856, 1).rotation.z == 10);
    AyaObject& plain = Spawn(actor, 856, 2);
    assert(!plain.trail && plain.rotation.z == 25 && plain.scale.x == 2);

    float args[] = {15, 3};
    AyaObject& band = CreateAtTestPoint<AyaObject>(actor, 862, args);
    assert(band.sequence == 3 && band.rotation.z == 15 && band.scale.x == 3);
    pool.ClearObjects();
}

void TestLayers(Aya& actor, Manager& pool) {
    SeedRandom(19);
    AyaObject& gust = Spawn(actor, 820, 2);
    unsigned int next = RandomU32();
    SeedRandom(19);
    AyaObject& frozen = Spawn(actor, 853, 3);
    assert(RandomU32() == next && frozen.ignore_time_stop);
    assert(gust.rotation.x == frozen.rotation.x && gust.rotation.y == frozen.rotation.y);
    assert(gust.rotation.z == frozen.rotation.z && gust.scale.x == frozen.scale.x);

    AyaObject& parent = Spawn(actor, 900, 0);
    assert(parent.linked_children.size() == 1 && parent.collision_limit == 1);
    AyaObject& child = *parent.linked_children.front();
    assert(child.sequence == 1 && child.linked_parent == &parent && child.position.y == 160);
    assert(child.scale.x == 3 && child.scale.y == 2);
    assert(Spawn(actor, 903, 4).channels.alpha == 0);
    AyaObject& puff = Spawn(actor, 903, 6);
    assert(puff.scale.x >= 1 && puff.scale.x < 1.5f);
    assert(puff.scale.y >= 1 && puff.scale.y < 1.5f);
    pool.ClearObjects();
}

void Run() {
    ObjectFixture<Aya, AyaObject> test(kAya, 15);
    TestSkills(test.actor, test.pool);
    TestAim(test.actor, test.pool);
    TestLayers(test.actor, test.pool);
}

} // namespace AyaObjects
