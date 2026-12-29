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

typedef ObjectFixture<Aya, AyaObject> Fixture;

AyaObject& SpawnMoving(Aya& actor, short action, int sequence, float angle = 0, float speed = 4) {
    float args[] = {angle, speed, static_cast<float>(sequence), 0, 0};
    AyaObject& object = CreateAtTestPoint<AyaObject>(actor, action, args, 1);
    // Keep this synthetic frame for multiple ticks unless the update explicitly
    // requests a new sequence.
    object.duration = 200;
    return object;
}

void TestGust(Fixture& test) {
    AyaObject& gust = SpawnMoving(test.actor, 800, 0);
    gust.hit_stop = 1;
    gust.Tick();
    assert(!gust.hit_stop && gust.position.x == 100 && gust.sequence_time == 0);
    gust.Tick();
    assert(gust.position.x == 104 && gust.position.y == 60);
    assert(gust.sequence_time == 1 && !gust.sequence);
    gust.sequence_time = 60;
    gust.Tick();
    assert(gust.sequence == 1 && !gust.sequence_time && gust.position.x == 104);
    gust.Tick();
    assert(gust.parameters[1] == 3 && gust.position.x == 107);
    gust.collision = AttackObject::kClashCanceled;
    gust.Tick();
    assert(!gust.lifetime);
    test.pool.ClearObjects();
}

void TestGroundGust(Fixture& test) {
    for (int level = 0; level <= 4; ++level) {
        test.actor.skill_levels[0] = static_cast<char>(level);
        AyaObject& gust = SpawnMoving(test.actor, 810, 1, 25);
        gust.position.y = -2;
        gust.speed.y = -4;
        gust.Update();
        assert(gust.position.x == 100 && !gust.sequence_time);
        if (level == 0) {
            assert(gust.sequence == 3 && test.pool.Active().size() == 1);
        } else {
            assert(gust.sequence == 2 && !gust.rotation.z && !gust.position.y);
            assert(gust.parameters[1] == 15);
            assert(test.pool.Active().size() == (level < 4 ? 2u : 3u));
            CharacterObject& puff = *test.pool.Active().back();
            assert(puff.action == 810 && puff.sequence == 3 && puff.direction == 1);
            if (level == 4) {
                std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
                CharacterObject& split = **++it;
                assert(split.sequence == 2 && split.direction == -1);
                assert(split.parameters[1] == 15 && !split.position.y);
            }
            gust.duration = 200;
            gust.sequence_time = level * 15 - 1;
            gust.Update();
            assert(gust.sequence == 2 && gust.position.x == 115);
            gust.Update();
            assert(gust.sequence == 3 && gust.position.x == 115);
        }
        test.pool.ClearObjects();
    }
}

void TestFeatherCycle(Fixture& test) {
    Aya& actor = test.actor;
    actor.stored_feathers = 19;
    for (int i = 0; i < 2; ++i) {
        AyaObject& feather = SpawnMoving(actor, 827, 1);
        feather.position.y = 720;
        feather.Update();
        assert(!feather.lifetime && actor.stored_feathers == 20);
        test.pool.ClearObjects();
    }

    actor.stored_feathers = 1;
    AyaObject& storm = SpawnMoving(actor, 827, 5);
    storm.Update();
    assert(test.pool.Active().size() == 2 && actor.stored_feathers == 0);
    CharacterObject& drop = *test.pool.Active().back();
    assert(drop.action == 827 && drop.sequence == 3);
    assert(drop.position.x == storm.position.x && drop.position.y >= 700);
    assert(drop.speed.y == -20 && storm.action_data[0] == 1);
    storm.Update();
    assert(storm.lifetime && storm.sequence_time == 2);
    storm.sequence_time = 3;
    storm.Update();
    assert(!storm.lifetime);
    test.pool.ClearObjects();

    for (int sequence = 2; sequence <= 4; sequence += 2) {
        AyaObject& petal = SpawnMoving(actor, 827, sequence);
        petal.channels.alpha = 12;
        petal.Update();
        assert(petal.lifetime && !petal.channels.alpha && petal.scale.y == petal.scale.x);
        petal.Update();
        assert(!petal.lifetime);
        test.pool.ClearObjects();
    }
}

void TestLastFadeTick(Fixture& test) {
    AyaObject& gust = SpawnMoving(test.actor, 822, 2);
    gust.rotation.z = 30;
    gust.action_values[0] = 20;
    gust.channels.alpha = 20;
    gust.Update();
    assert(gust.lifetime && gust.sequence_time == 1 && gust.channels.alpha == 0);
    assert(gust.rotation.z == 50 && gust.action_values[0] == 19);
    gust.Update();
    assert(!gust.lifetime && gust.sequence_time == 1 && gust.rotation.z == 69);
    test.pool.ClearObjects();

    // Sequence eight also rejects the first five ticks even at full opacity.
    for (int tick = 4; tick <= 5; ++tick) {
        AyaObject& streak = SpawnMoving(test.actor, 903, 8);
        streak.sequence_time = tick;
        streak.channels.alpha = tick == 4 ? 255 : 20;
        streak.channels.red = 41;
        streak.channels.green = 42;
        streak.channels.blue = 43;
        streak.Update();
        if (tick == 4) {
            assert(!streak.lifetime && streak.sequence_time == 4 && streak.channels.alpha == 255);
        } else {
            assert(streak.lifetime && streak.sequence_time == 6 && !streak.channels.alpha);
            assert(streak.channels.red == 41 && streak.channels.green == 22);
            assert(streak.channels.blue == 23);
        }
        test.pool.ClearObjects();
    }
}

void TestCrosswind(Fixture& test) {
    Aya& actor = test.actor;
    actor.crosswind_time = 14;
    AyaObject& wind = SpawnMoving(actor, 852, 0);
    SeedRandom(123);
    wind.Update();
    assert(test.pool.Active().size() == 4);
    assert(wind.action_values[1] == 0.5f && actor.recoil_x == 0.5f);
    int counts[4] = {};
    for (std::list<CharacterObject*>::const_iterator it = test.pool.Active().begin();
         it != test.pool.Active().end(); ++it) {
        CharacterObject& child = **it;
        assert(child.action == 852 && child.sequence >= 0 && child.sequence < 4);
        ++counts[child.sequence];
        if (child.sequence == 2 || child.sequence == 3) {
            assert(child.position.x == -100 && child.direction == 1);
        }
    }
    for (int i = 0; i < 4; ++i) {
        assert(counts[i] == 1);
    }
    wind.direction = -1;
    wind.action_values[1] = 7;
    wind.Update();
    assert(wind.action_values[1] == 7 && actor.recoil_x == -7);
    actor.crosswind_time = 13;
    wind.Update();
    assert(wind.action_values[1] == 6.5f && actor.recoil_x == -6.5f);
    actor.crosswind_time = 0;
    wind.Update();
    assert(!wind.lifetime && wind.action_values[1] == 6);
    test.pool.ClearObjects();
}

void TestVortex(Fixture& test) {
    Aya& actor = test.actor;
    AyaObject& core = SpawnMoving(actor, 853, 9);
    core.sequence_time = 2;
    core.position.y = 75;
    core.Update();
    assert(test.pool.Active().size() == 2);
    AyaObject& next = *static_cast<AyaObject*>(test.pool.Active().back());
    assert(next.action == 853 && next.sequence == 9 && next.position.y == 0);
    next.sequence_time = 2;
    next.Update();
    assert(test.pool.Active().size() == 3);
    AyaObject& ground = *static_cast<AyaObject*>(test.pool.Active().back());
    assert(ground.sequence == 12 && ground.position.y == 0);
    ground.collision = AttackObject::kHitContact;
    ground.collision_limit = 0;
    ground.action_data[0] = 5;
    ground.Update();
    assert(test.pool.Active().size() == 5);
    assert(ground.collision_limit == 1 && !ground.collision && !ground.action_data[0]);
    ground.sequence_time = 70;
    ground.Update();
    assert(!ground.lifetime);

    for (int sequence = 13; sequence <= 14; ++sequence) {
        AyaObject& ring = SpawnMoving(actor, 853, sequence, 0, 0.5f);
        ring.scale.x = ring.scale.y = 1;
        ring.Update();
        assert(ring.scale.x == 1.5f && ring.scale.y == 1.5f);
        assert(ring.parameters[1] == 0.46f);
    }
    test.pool.ClearObjects();
}

void TestFeatherTrail(Fixture& test) {
    Aya& actor = test.actor;
    actor.position.x = 300;
    actor.position.y = 200;
    actor.speed_boost_time = 1;
    AyaObject& trail = SpawnMoving(actor, 857, 0);
    SeedRandom(7);  // The first roll is 7, low enough to create a feather.
    trail.Update();
    assert(trail.lifetime && trail.sequence_time == 1);
    assert(trail.position.x == 300 && trail.position.y == 200);
    assert(test.pool.Active().size() == 2);
    AyaObject& feather = *static_cast<AyaObject*>(test.pool.Active().back());
    assert(feather.action == 857 && (feather.sequence == 1 || feather.sequence == 2));
    assert(feather.channels.alpha == 0);
    feather.Update();
    assert(feather.channels.alpha == 20);
    actor.speed_boost_time = 0;
    actor.position.x = 370;
    trail.Update();
    assert(!trail.lifetime && trail.sequence_time == 1 && trail.position.x == 370);
    test.pool.ClearObjects();
}

void TestStoryFan(Fixture& test) {
    const int count[] = {2, 4, 5, 6};
    const float start[] = {170, 150, 140, 120};
    Aya& actor = test.actor;
    actor.action = 710;
    actor.sequence = 2;
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        actor.action_data[0] = 0;
        AyaObject& dash = SpawnMoving(actor, 900, 0);
        dash.position.x = 1276;
        dash.Update();
        assert(actor.position.x == 1280 && actor.position.y == 60);
        assert(dash.action_data[0] == 1 && dash.linked_children.size() == 1);
        AyaObject& child = *dash.linked_children.front();
        child.Update();
        assert(child.position.x == 1280 && child.position.y == 160);
        int found = 0;
        for (std::list<CharacterObject*>::const_iterator it = test.pool.Active().begin();
             it != test.pool.Active().end(); ++it) {
            CharacterObject& ray = **it;
            if (ray.sequence == 3) {
                assert(ray.position.y == 160 && ray.parameters[1] == 6);
                assert(ray.parameters[0] == start[i] + found * 20);
                ++found;
            }
        }
        assert(found == count[i]);
        dash.position.x = 1996;
        dash.Update();
        assert(!dash.lifetime && actor.action_data[0] == (i < 2 ? 3 : 1));
        assert(test.pool.Active().size() == static_cast<size_t>(count[i] + 2));
        test.pool.ClearObjects();
    }
}

void TestStoryWind(Fixture& test) {
    const int durations[] = {180, 320, 500, 600};
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        AyaObject& wind = SpawnMoving(test.actor, 902, 0, 0, 3);
        wind.SetSequence(1);
        wind.duration = 200;
        wind.position.x = 1240;
        wind.sequence_time = durations[i];
        wind.Update();
        assert(wind.direction == -1 && wind.position.x == 1237);
        assert(wind.sequence == 1 && wind.collision_limit == 1);
        wind.Update();
        assert(wind.sequence == 2 && wind.collision_limit == 0);
        assert(wind.position.x == 1234 && wind.sequence_time == 1);
        test.pool.ClearObjects();
    }
}

void TestGuard(Fixture& test) {
    Aya& actor = test.actor;
    actor.position.x = 300;
    actor.position.y = 25;
    actor.action = 154;
    actor.guard_effect_active = 1;
    AyaObject& wind = SpawnMoving(actor, 998, 0);
    wind.Update();
    assert(wind.position.x == 357 && wind.position.y == 85 && wind.rotation.z == 15);
    actor.action = 158;
    wind.Update();
    assert(wind.position.y == 125 && wind.rotation.z == 30);
    actor.action = 0;
    wind.Update();
    assert(wind.sequence == 1 && !actor.guard_effect_active && wind.channels.alpha == 245);
    wind.channels.alpha = 9;
    wind.Update();
    assert(!wind.lifetime);
    test.pool.ClearObjects();
}

void Run() {
    ObjectFixture<Aya, AyaObject> test(kAya, 15);
    TestSkills(test.actor, test.pool);
    TestAim(test.actor, test.pool);
    TestLayers(test.actor, test.pool);

    test.actor.position.x = test.actor.position.y = 0;
    test.actor.action = 0;
    test.actor.direction = 1;
    test.actor.hp = 10000;
    test.actor.hit_stop = test.actor.time_stop = 0;
    TestGust(test);
    TestGroundGust(test);
    TestFeatherCycle(test);
    TestLastFadeTick(test);
    TestCrosswind(test);
    TestVortex(test);
    TestFeatherTrail(test);
    TestStoryFan(test);
    TestStoryWind(test);
    TestGuard(test);
}

} // namespace AyaObjects
