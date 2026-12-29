#pragma once

namespace MarisaObjects {

typedef CharacterObjectManager<Marisa, MarisaObject> Manager;

MarisaObject& Spawn(Marisa& actor, short action, int sequence, float angle = 0, float extra = 0) {
    float args[] = {angle, 8, static_cast<float>(sequence), extra};
    return CreateAtTestPoint<MarisaObject>(actor, action, args);
}

void TestSpray(Marisa& actor, Manager& pool) {
    SeedRandom(893);
    float heading = 80.0f - RandomRange(160);
    float magnitude = RandomRange(250) * 0.1f + 10;
    float delay = static_cast<float>(RandomRange(45));
    float rotation = static_cast<float>(RandomRange(360));
    SeedRandom(893);
    MarisaObject& source = Spawn(actor, 811, 0);
    assert(pool.Active().size() == 18 && source.linked_children.empty());
    assert(source.collision_limit == 1 && source.speed.x == 8 && source.speed.y == 0);
    std::list<CharacterObject*>::iterator it = pool.Active().begin();
    assert(*it++ == &source);
    assert((*it)->parameters[0] == heading && (*it)->parameters[1] == magnitude);
    assert((*it)->parameters[3] == delay && (*it)->rotation.z == rotation);
    for (int i = 0; i < 16; ++i, ++it) {
        assert((*it)->sequence == 3 && (*it)->scale.x >= 1 && (*it)->scale.x < 5);
        assert((*it)->action_values[0] >= -10 && (*it)->action_values[0] < 10);
    }
    assert((*it)->sequence == 4 && (*it)->action_values[0] == 1);
    pool.ClearObjects();
}

void TestBeams(Marisa& actor, Manager& pool) {
    const int ids[] = {803, 826, 854, 854, 920, 920};
    const int sequences[] = {4, 10, 7, 9, 10, 12};
    for (int i = 0; i < 6; ++i) {
        CharacterFrameData& frame = g_CommonCharacterPatterns[ids[i]][sequences[i]].frames[0];
        frame.x = 7;
        frame.y = 9;
    }
    MarisaObject& beam = Spawn(actor, 803, 4);
    assert(beam.collision_limit == 10 && beam.action_values[2] == 35);
    assert(beam.linked_children.front()->sequence == 3);
    assert(beam.linked_children.back()->sequence == 5);
    pool.ClearObjects();
    MarisaObject& skill = Spawn(actor, 826, 10, 1.5f);
    assert(skill.scale.y == 1.5f && skill.linked_children.size() == 2);
    assert(skill.linked_children.front()->scale.x == 1.5f);
    assert(skill.linked_children.back()->scale.y == 1.5f);
    pool.ClearObjects();
    MarisaObject& paired = Spawn(actor, 854, 2);
    assert(paired.action_values[0] == 10 && paired.action_values[1] == 7.5f);
    assert(paired.linked_children.size() == 2 && pool.Active().size() == 5);
    assert(paired.linked_children.front()->position.x == 50);
    assert(paired.linked_children.front()->linked_children.size() == 2);
    assert(paired.linked_children.back()->scale.y == 0.2f);
    pool.ClearObjects();
    for (int i = 10; i <= 12; i += 2) {
        MarisaObject& story = Spawn(actor, 920, i, 35, 1.75f);
        assert(story.collision_limit == 99 && story.scale.y == 1.75f);
        assert(story.linked_children.front()->sequence == 9);
        assert(story.linked_children.back()->sequence == 11);
        assert(story.linked_children.front()->scale.x == 1.75f);
        if (i == 12) {
            assert(story.rotation.z == 35 && story.mask && story.mask->scale.x == 25);
            assert(story.mask->position.x == 640 && story.mask->direction == -1);
        } else {
            assert(!story.mask);
        }
        pool.ClearObjects();
    }
}

void TestDispatch(Marisa& actor, Manager& pool) {
    MarisaObject& moving = Spawn(actor, 821, 24, 1);
    assert(moving.sequence == 1 && moving.speed.x == 8 && moving.speed.y == 24 && moving.shadow);
    MarisaObject& pair = Spawn(actor, 821, 0, 5);
    assert(pair.sequence == 5 && pair.speed.y == 8 && pool.Active().back()->sequence == 8);
    assert(pool.Active().back()->layer == -1);
    pool.ClearObjects();
    MarisaObject& timed = Spawn(actor, 858, 0);
    assert(timed.collision_limit == 1 && timed.linked_children.empty());
    assert(pool.Active().size() == 2 && pool.Active().back()->sequence == 4);
    assert(pool.Active().back()->frame == 0);
    pool.ClearObjects();
    MarisaObject& ring = Spawn(actor, 862, 1, 45);
    assert(ring.rotation.z == 45 && pool.Active().size() == 10);
    assert(pool.Active().back()->sequence == 3 && pool.Active().back()->rotation.x == 80);
    pool.ClearObjects();
    const int counts[] = {120, 120, 180, 240};
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        assert(Spawn(actor, 900, 12).action_data[1] == counts[i]);
    }
    MarisaObject& trail = Spawn(actor, 910, 0);
    assert(trail.trail && trail.trail->radius == 40 && trail.trail->max_samples == 60);
    assert(trail.speed.x == 8 && trail.speed.y == 0);
    pool.ClearObjects();
}

void Run() {
    ObjectFixture<Marisa, MarisaObject> test(kMarisa, 25);
    TestSpray(test.actor, test.pool);
    TestBeams(test.actor, test.pool);
    TestDispatch(test.actor, test.pool);
}

} // namespace MarisaObjects
