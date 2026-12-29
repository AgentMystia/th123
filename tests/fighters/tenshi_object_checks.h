#pragma once

namespace TenshiObjects {

typedef CharacterObjectManager<Tenshi, TenshiObject> Manager;

TenshiObject& Spawn(Tenshi& actor, short action, int sequence, float angle = 0, float extra = 0) {
    float args[] = {angle, 4, static_cast<float>(sequence), extra};
    return CreateAtTestPoint<TenshiObject>(actor, action, args);
}

void TestGround(Tenshi& actor, Manager& pool) {
    g_GroundHeight[100] = 18;
    TenshiObject& fixed = Spawn(actor, 920, 0, 17.75f);
    assert(fixed.action_data[0] == 17 && fixed.action_values[0] == 200);
    assert(fixed.mask && fixed.mask->position.x == 100 && fixed.mask->position.y == 18);
    assert(fixed.mask->scale.x == 4 && fixed.mask->scale.y == 4 && fixed.mask->direction == -1);
    TenshiObject& rising = Spawn(actor, 920, 1, 21);
    assert(rising.mask && rising.mask->position.y == 18 && rising.mask->scale.x == 1);
    assert(rising.scale.x == 1.5f && rising.speed.x == 0 && rising.speed.y == 4);
    TenshiObject& moving = Spawn(actor, 920, 9);
    assert(moving.mask && moving.speed.x == 4 && moving.linked_children.size() == 1);
    TenshiObject& below = *moving.linked_children.front();
    assert(below.sequence == 10 && below.layer == -1 && below.channels.alpha == 0);
    assert(below.position.y == 18 && below.linked_parent == &moving);
    for (int i = 0; i <= 4; ++i) {
        actor.skill_levels[1] = static_cast<char>(i);
        TenshiObject& column = Spawn(actor, 815, 8);
        assert(column.skill_index == 1 && column.hp == (i + 1) * 400);
        assert(column.mask->scale.x == 10 && column.mask->position.y == 18);
    }
    pool.ClearObjects();
}

void TestRadial(Tenshi& actor, Manager& pool) {
    actor.sounds[56] = 37;
    TenshiObject& source = Spawn(actor, 940, 13);
    assert(source.sequence_time == 0 && source.linked_children.size() == 1);
    assert(played_sound == 37 && pool.Active().size() == 3);
    TenshiObject& parent = *source.linked_children.front();
    assert(parent.position.x == 0 && parent.position.y == 60 && parent.parameters[1] == 180);
    assert(parent.sequence == 9 && parent.collision_limit == 1);
    assert(parent.linked_children.size() == 1);
    TenshiObject& light = *parent.linked_children.front();
    assert(light.sequence == 11 && light.position.x == 0 && light.position.y == 60);

    actor.position.x = 40;
    actor.position.y = 12;
    TenshiObject& orbit = Spawn(actor, 940, 1, -90);
    assert(orbit.ignore_time_stop && !orbit.channels.alpha);
    assert(orbit.position.x == 40 && orbit.position.y == 16);
    TenshiObject& upper = Spawn(actor, 854, 3, -90);
    assert(upper.position.x == 40 && upper.position.y == 116);
    pool.ClearObjects();
}

void TestWeather(Tenshi& actor, Manager& pool) {
    assert(Spawn(actor, 960, 0).color == 0xffffffff);
    g_VisibleWeather = 19;
    TenshiObject& tinted = Spawn(actor, 961, 0);
    assert(tinted.color == 0xff8080ff && tinted.mask->position.y == 0);
    assert(tinted.mask->scale.x == 1.05f && tinted.mask->scale.y == 1);
    assert(!Spawn(actor, 961, 8).mask);
    pool.ClearObjects();

    actor.unknown_914 = 32;
    g_GroundHeight[100] = 7;
    SeedRandom(49);
    TenshiObject& effect = Spawn(actor, 962, 0);
    assert(effect.mask->position.y == -32 && effect.linked_children.empty());
    assert(pool.Active().size() == 9);
    std::list<CharacterObject*>::iterator it = pool.Active().begin();
    assert(*it++ == &effect);
    for (int i = 0; i < 8; ++i, ++it) {
        CharacterObject& child = **it;
        assert(child.action == 815 && child.sequence == 4 && child.position.y == 7);
        const float angle = child.parameters[0];
        assert(angle >= 45 * i && angle < 45 * i + 30);
        assert(child.layer == (angle <= 180 ? 1 : -1));
    }
    g_VisibleWeather = 0;
    pool.ClearObjects();
}

void TestLimits(Tenshi& actor, Manager& pool) {
    const int limits[] = {1, 1, 0, 0, 1, 1, 0, 0, 0, 1, 1, 1, 3, 3};
    for (int i = 0; i < 14; ++i) {
        assert(Spawn(actor, 822, i).collision_limit == limits[i]);
    }
    assert(Spawn(actor, 800, 4).collision_limit == 6);
    assert(Spawn(actor, 817, 4, 0, 1).collision_limit == 8);
    pool.ClearObjects();
}

void Run() {
    ObjectFixture<Tenshi, TenshiObject> test(kTenshi, 14);
    TestGround(test.actor, test.pool);
    TestRadial(test.actor, test.pool);
    TestWeather(test.actor, test.pool);
    TestLimits(test.actor, test.pool);
}

} // namespace TenshiObjects
