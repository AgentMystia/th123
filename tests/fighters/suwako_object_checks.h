#pragma once

namespace SuwakoObjects {

typedef CharacterObjectManager<Suwako, SuwakoObject> Manager;

SuwakoObject& Spawn(Suwako& actor, short action, int sequence, float extra = 0) {
    float args[] = {-90, 8, static_cast<float>(sequence), extra};
    return CreateAtTestPoint<SuwakoObject>(actor, action, args);
}

void TestFountain(Suwako& actor, Manager& pool) {
    for (int level = 0; level <= 1; ++level) {
        actor.skill_levels[2] = static_cast<char>(level);
        SuwakoObject& source = Spawn(actor, 820, 5);
        assert(source.skill_index == 2 && source.action_values[0] == 1);
        assert(source.collision_limit == 1 && pool.Active().size() == 29);
        std::list<CharacterObject*>::iterator it = pool.Active().begin();
        ++it;
        for (int i = 0; i < 28; ++i, ++it) {
            CharacterObject& child = **it;
            assert(child.action == 820 && child.parameters[2] == child.sequence);
            if (i < 10) {
                assert(child.sequence == 4);
                assert(child.parameters[0] >= i * 36 && child.parameters[0] < i * 36 + 20);
                assert(child.parameters[1] >= 15 && child.parameters[1] < 20);
                assert(child.layer == (i < 5 ? -1 : 1));
            } else if (i < 22) {
                assert((child.sequence == 2 || child.sequence == 3) && child.layer == 1);
                assert(child.position.x == 100 && child.position.y == 60);
            } else {
                assert(child.sequence == 1 && child.parameters[0] < 0);
                assert(child.direction == (i < 25 ? 1 : -1));
                assert(child.mask && child.mask->position.x == child.position.x);
                assert(std::fabs(child.mask->position.y - child.position.y - 150) < 0.0001f);
                assert(child.mask->scale.y == 10);
                assert(child.scale.x >= (level ? 0.75f : 0.35f));
                assert(child.scale.x <= (level ? 1.04f : 0.64f));
            }
        }
        pool.ClearObjects();
    }
}

void TestShadows(Suwako& actor, Manager& pool) {
    SuwakoObject& root = Spawn(actor, 989, 8, 1);
    assert(root.shadow && root.shadow_offset == -60 && root.collision_limit == 1);
    assert(root.children.size() == 3 && root.linked_children.size() == 3);
    const int x[] = {250, 10, 340};
    int i = 0;
    for (std::list<SuwakoObject*>::iterator it = root.linked_children.begin();
         it != root.linked_children.end(); ++it, ++i) {
        SuwakoObject& child = **it;
        assert(child.parent == &root && child.linked_parent == &root);
        assert(child.position.x == x[i] && child.position.y == (i ? 45 : 60));
        assert(child.layer == (i ? 1 : -2) && child.shadow);
        assert(child.shadow_offset == -child.position.y);
        assert(child.parameters[1] == 15 && child.parameters[2] == 8 && !child.parameters[3]);
        for (int t = 0; t < 30; ++t) {
            assert(!child.Advance() && child.sequence == 8);
        }
    }
    pool.ClearObjects();

    SuwakoObject& shared = Spawn(actor, 989, 5);
    assert(shared.shadow && shared.shadow_offset == 54 && shared.parent == &actor);
    assert(actor.children.size() == 1 && actor.children.front() == &shared);
    pool.ClearObjects();
    assert(actor.children.empty());
}

void TestPatterns(Suwako& actor, Manager& pool) {
    SuwakoObject& source = Spawn(actor, 860, 0);
    assert(source.collision_limit == 6 && source.frame == 0 && source.action_values[0] == 5);
    assert(source.linked_children.size() == 1 && pool.Active().size() == 3);
    assert(source.linked_children.front()->sequence == 4);
    assert(pool.Active().back() == source.linked_children.front());
    pool.ClearObjects();

    SuwakoObject& ring = Spawn(actor, 940, 5, 120);
    assert(ring.sequence_time == 120 && ring.speed.y == 8);
    assert(pool.Active().size() == 3 && ring.linked_children.empty());
    std::list<CharacterObject*>::iterator it = pool.Active().begin();
    ++it;
    CharacterObject& green = **it;
    assert(green.sequence == 1 && green.color == 0xff00ff00);
    assert(pool.Active().back()->sequence == 2);
    SuwakoObject& shot = Spawn(actor, 941, 0);
    assert(shot.scale.x >= 0.75f && shot.scale.x < 2 && shot.speed.y == 8);
    assert(shot.action_values[0] >= -5 && shot.action_values[0] <= -3);
    SuwakoObject& beam = Spawn(actor, 941, 2);
    assert(beam.scale.y == 10 && beam.collision_limit == 1);
    pool.ClearObjects();

    SuwakoObject& splash = Spawn(actor, 809, 0);
    assert(splash.mask->position.y == 60 && splash.action_values[0] == 8);
    assert(pool.Active().size() == 20);
    pool.ClearObjects();
}

void TestDifficulty(Suwako& actor, Manager& pool) {
    const int intervals[] = {0, 3, 6, 12};
    const int limits[] = {0, 5, 10, 20};
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        SuwakoObject& wave = Spawn(actor, 900, 10);
        assert(wave.action_values[0] == 640 && wave.action_data[2] == intervals[i]);
        assert(wave.mask->scale.x == 100 && wave.mask->scale.y == 10);
        assert(wave.mask->position.x == 100 && wave.mask->position.y == 0);
        SuwakoObject& tilted = Spawn(actor, 910, 0);
        assert(tilted.collision_limit == limits[i] && tilted.rotation.x == -65);
        assert(tilted.rotation.y == -25 && tilted.skill_index == 8);
        pool.ClearObjects();
    }
}

void Run() {
    ObjectFixture<Suwako, SuwakoObject> test(kSuwako, 21, 989, 8);
    TestFountain(test.actor, test.pool);
    TestShadows(test.actor, test.pool);
    TestPatterns(test.actor, test.pool);
    TestDifficulty(test.actor, test.pool);
}

} // namespace SuwakoObjects
