#pragma once

namespace KomachiObjects {

typedef CharacterObjectManager<Komachi, KomachiObject> Manager;

KomachiObject& Spawn(Komachi& actor, short action, int sequence) {
    float args[] = {15, 5, static_cast<float>(sequence)};
    return CreateAtTestPoint<KomachiObject>(actor, action, args);
}

void TestSplit(Komachi& actor, Manager& pool) {
    for (int level = 0; level <= 4; ++level) {
        actor.skill_levels[11] = static_cast<char>(level);
        for (int mode = 0; mode <= 1; ++mode) {
            float args[] = {0, static_cast<float>(mode), 2};
            KomachiObject& root = CreateAtTestPoint<KomachiObject>(actor, 830, args);
            assert(root.skill_index == 11 && root.sequence == 2);
            int count = (level + 1) * (mode == 0 ? 3 : 1);
            assert(pool.Active().size() == static_cast<size_t>(count + 1));
            std::list<CharacterObject*>::iterator it = pool.Active().begin();
            assert(*it == &root);
            while (++it != pool.Active().end()) {
                CharacterObject& piece = **it;
                assert(piece.action == 830 && piece.sequence == 1);
                assert(piece.parameters[0] >= 0 && piece.parameters[0] < 360);
                assert(piece.parameters[1] >= 6 && piece.parameters[1] < 14);
                assert(piece.scale.x == 1.55f && piece.scale.y == piece.scale.x);
            }
            pool.ClearObjects();
        }
    }
}

void TestMotion(Komachi& actor, Manager& pool) {
    const short action[] = {801, 825};
    for (int i = 0; i < 2; ++i) {
        KomachiObject& trail = Spawn(actor, action[i], 0);
        assert(trail.trail && trail.trail->radius == 20 && trail.trail->max_samples == 30);
        assert(trail.action_values[0] == 100 && trail.action_values[1] == 60);
    }
    g_GroundHeight[100] = 28;
    assert(Spawn(actor, 812, 0).position.y == 28 && Spawn(actor, 812, 2).position.y == 28);
    assert(Spawn(actor, 810, 5).action_values[0] == 2);
    KomachiObject& spark = Spawn(actor, 817, 0);
    assert(spark.scale.x >= 15 && spark.scale.x < 15.5f && spark.scale.x == spark.scale.y);
    pool.ClearObjects();
}

void TestStory(Komachi& actor, Manager& pool) {
    const int duration[] = {240, 300, 480, 480};
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        KomachiObject& base = Spawn(actor, 902, 0);
        assert(base.rotation.z == 15 && base.action_data[0] == duration[i]);
        assert(base.collision_limit == 1 && pool.Active().size() == 3);
        std::list<CharacterObject*>::iterator it = pool.Active().begin();
        assert(*it == &base);
        ++it;
        assert((*it)->sequence == 2 && pool.Active().back()->sequence == 3);
        pool.ClearObjects();
    }
    Spawn(actor, 930, 1);
    assert(pool.Active().size() == 13);
    assert(pool.Active().back()->action == 930 && pool.Active().back()->sequence == 3);
    pool.ClearObjects();
}

void Run() {
    ObjectFixture<Komachi, KomachiObject> test(kKomachi, 14);
    TestSplit(test.actor, test.pool);
    TestMotion(test.actor, test.pool);
    TestStory(test.actor, test.pool);
}

} // namespace KomachiObjects
