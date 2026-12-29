#pragma once

namespace MeirinObjects {

typedef CharacterObjectManager<Meirin, MeirinObject> Manager;

MeirinObject& Spawn(Meirin& actor, short action, int sequence, float extra = 0) {
    float args[] = {0, 4, static_cast<float>(sequence), extra};
    return CreateAtTestPoint<MeirinObject>(actor, action, args);
}

void TestRings(Meirin& actor, Manager& pool) {
    const short action[] = {820, 820, 902};
    const int sequence[] = {4, 5, 2};
    const int layer[] = {1, 1, 1, 1, 1, 0, 0};
    for (int i = 0; i < 3; ++i) {
        MeirinObject& origin = Spawn(actor, action[i], sequence[i]);
        assert(origin.collision_limit == 1 && origin.action_values[0] == 0.3f);
        assert(pool.Active().size() == 8);
        std::list<CharacterObject*>::iterator it = pool.Active().begin();
        assert(*it == &origin);
        for (int j = 0; j < 7; ++j) {
            CharacterObject& piece = **++it;
            assert(piece.action == 820 && piece.sequence == 6 && piece.layer == layer[j]);
            assert(piece.parameters[0] == static_cast<float>(j * 360.0 / 7));
            assert(piece.parameters[1] == (i ? 22.5f : 15));
        }
        pool.ClearObjects();
    }
}

void TestSkills(Meirin& actor, Manager& pool) {
    MeirinObject& trail = Spawn(actor, 806, 0);
    assert(trail.trail && trail.trail->radius == 40);
    assert(trail.linked_children.size() == 1 && trail.linked_children.front()->sequence == 2);
    g_GroundHeight[100] = 9;
    MeirinObject& floor = Spawn(actor, 821, 1);
    assert(floor.mask && floor.position.y == 40 && floor.mask->position.y == 9);
    const int values[] = {0, 2, 5, 10};
    for (int i = 0; i < 4; ++i) {
        MeirinObject& root = Spawn(actor, 826, 3, static_cast<float>(values[i]));
        assert(root.collision_limit == 3 + i && root.linked_children.size() == 1);
        assert(root.linked_children.front()->sequence == 4);
    }
    assert(Spawn(actor, 901, 0, 1).parent == 0);
    assert(Spawn(actor, 901, 0, 2).parent == &actor);
    pool.ClearObjects();
    assert(actor.children.empty());
}

void TestEffects(Meirin& actor, Manager& pool) {
    MeirinObject& spin = Spawn(actor, 855, 4);
    assert(spin.parameters[0] == spin.transformed_angle);
    assert(spin.parameters[1] == 4 && spin.transformed_length == 4);
    assert(spin.scale.x == 2);
    MeirinObject& offset = Spawn(actor, 858, 0);
    assert(offset.action_values[0] == 100 && offset.action_values[1] == 60);
    assert(offset.position.x == 96 && offset.position.y == 100);
    pool.ClearObjects();

    Spawn(actor, 857, 4);
    assert(pool.Active().size() == 27);
    std::list<CharacterObject*>::iterator it = pool.Active().begin();
    while (++it != pool.Active().end()) {
        assert((*it)->action == 858 && (*it)->sequence >= 3 && (*it)->sequence <= 9);
        assert((*it)->parameters[0] >= -149 && (*it)->parameters[0] <= -30);
    }
    pool.ClearObjects();
}

void Run() {
    ObjectFixture<Meirin, MeirinObject> test(kMeirin, 15);
    TestRings(test.actor, test.pool);
    TestSkills(test.actor, test.pool);
    TestEffects(test.actor, test.pool);
}

} // namespace MeirinObjects
