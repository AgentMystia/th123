#pragma once

namespace SuikaObjects {

typedef CharacterObjectManager<Suika, SuikaObject> Manager;

SuikaObject& Spawn(Suika& actor, short action, int sequence, float angle = 0) {
    float args[] = {angle, 10, static_cast<float>(sequence), 2};
    return CreateAtTestPoint<SuikaObject>(actor, action, args);
}

void TestBursts(Suika& actor, Manager& pool) {
    const short actions[] = {810, 810, 855, 862, 921};
    const int sequences[] = {1, 5, 6, 1, 1};
    for (int i = 0; i < 5; ++i) {
        SuikaObject& root = Spawn(actor, actions[i], sequences[i]);
        assert(root.collision_limit == 1 && pool.Active().size() == 5);
        std::list<CharacterObject*>::iterator it = pool.Active().begin();
        assert(*it == &root);
        while (++it != pool.Active().end()) {
            CharacterObject& piece = **it;
            assert(piece.action == (actions[i] == 862 ? 810 : actions[i]));
            assert(piece.sequence == (actions[i] == 855 ? 8 : 3));
            assert(piece.parameters[0] >= 0 && piece.parameters[0] < 360);
            assert(piece.parameters[1] >= 4 && piece.parameters[1] < 12);
            assert(piece.action_values[0] >= -5 && piece.action_values[0] < 5);
        }
        pool.ClearObjects();
    }
    assert(Spawn(actor, 921, 5).sequence == 5 && pool.Active().size() == 1);
    pool.ClearObjects();
}

void TestMotion(Suika& actor, Manager& pool) {
    SuikaObject& linear = Spawn(actor, 800, 0, -2);
    assert(linear.speed.x == -2 && linear.speed.y == 10);
    SuikaObject& polar = Spawn(actor, 800, 3);
    assert(polar.speed.x == 10 && polar.speed.y == 0);
    assert(Spawn(actor, 811, 0).action_values[0] == -0.15f);
    assert(Spawn(actor, 811, 4, 180).action_values[0] == 0.15f);
    for (int level = 0; level <= 4; ++level) {
        actor.skill_levels[10] = static_cast<char>(level);
        SuikaObject& source = Spawn(actor, 822, 0);
        assert(source.action_values[1] == 0.25f * (1 + level / 2));
    }
    SuikaObject& center = Spawn(actor, 940, 14);
    assert(center.collision_limit == 1 && center.action_values[0] == 0.55f);
    float args[] = {0, 35, 10};
    SuikaObject* child = static_cast<SuikaObject*>(
        center.SpawnChild(940, 10, 30, -1, 1, args, 3));
    assert(child->linked_parent == &center && child->position.x == 135 && child->position.y == 60);
    assert(child->speed.x == 0 && child->speed.y == 0 && child->scale.x >= 0.5f);
    pool.ClearObjects();
}

void TestLayers(Suika& actor, Manager& pool) {
    const short actions[] = {821, 857, 910};
    for (int i = 0; i < 3; ++i) {
        SuikaObject& root = Spawn(actor, actions[i], i == 1 ? 9 : 0);
        assert(root.collision_limit == 1 && pool.Active().size() == 2);
        assert(root.speed.x == (i == 1 ? 6 : 10));
        CharacterObject* back = pool.Active().back();
        assert(back->sequence == 1 && back->layer == -1 && back->action == actions[i]);
        pool.ClearObjects();
    }
    SuikaObject& decelerated = Spawn(actor, 857, 6, -90);
    assert(decelerated.speed.y == 8);
    assert(Spawn(actor, 910, 6, -90).speed.y == 10);
    pool.ClearObjects();
}

void Run() {
    ObjectFixture<Suika, SuikaObject> test(kSuika, 19);
    TestBursts(test.actor, test.pool);
    TestMotion(test.actor, test.pool);
    TestLayers(test.actor, test.pool);
}

} // namespace SuikaObjects
