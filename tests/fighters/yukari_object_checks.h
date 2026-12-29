#pragma once

namespace YukariObjects {

typedef CharacterObjectManager<Yukari, YukariObject> Manager;

YukariObject& Spawn(Yukari& actor, short action, int sequence, float value = 0) {
    float args[] = {value, 4, static_cast<float>(sequence), 1};
    return CreateAtTestPoint<YukariObject>(actor, action, args);
}

void TestMasks(Yukari& actor, Manager& pool) {
    g_GroundHeight[100] = 27;
    YukariObject& floor = Spawn(actor, 800, 1);
    assert(floor.mask && floor.mask->position.y == 24 && floor.mask->position.x == 100);
    assert(Spawn(actor, 800, 2).mask->position.y == 50);
    assert(Spawn(actor, 810, 0).position.y == 677);
    assert(Spawn(actor, 810, 5, 8).collision_limit == 8);
    YukariObject& falling = Spawn(actor, 811, 1);
    assert(falling.speed.y == -25 && falling.mask && falling.mask->direction == -1);
    assert(falling.mask->position.x == 95 && falling.mask->position.y == 60);
    assert(falling.mask->scale.x == 4 && falling.mask->scale.y == 4);
    assert(Spawn(actor, 816, 3).sequence == 3);
    assert(Spawn(actor, 848, 2).sequence == 2);

    actor.direction = 1;
    YukariObject& source = Spawn(actor, 825, 2);
    assert(!source.mask && actor.mask && actor.mask->direction == -1);
    assert(actor.mask->position.x == source.position.x && actor.mask->position.y == 60);
    assert(actor.mask->scale.x == 4 && actor.mask->scale.y == 2);
    YukariObject& later = Spawn(actor, 899, 0);
    assert(!later.mask && actor.mask->direction == 1);
    assert(actor.mask->scale.x == 2 && actor.mask->scale.y == 2);
    pool.ClearObjects();
}

void TestPairs(Yukari& actor, Manager& pool) {
    const int near_gap[] = {75, 50};
    const int far_gap[] = {125, 80};
    for (int sequence = 0; sequence <= 1; ++sequence) {
        for (int level = 2; level <= 4; ++level) {
            actor.skill_levels[9] = static_cast<char>(level);
            float args[] = {0, 0, static_cast<float>(sequence)};
            char direction = sequence ? 1 : -1;
            YukariObject& origin = CreateAtTestPoint<YukariObject>(actor, 817, args, direction);
            assert(origin.linked_children.size() == static_cast<size_t>((level - 2) * 2));
            assert(origin.children.size() == origin.linked_children.size());
            int index = 0;
            for (std::list<YukariObject*>::iterator it = origin.linked_children.begin();
                 it != origin.linked_children.end(); ++it, ++index) {
                YukariObject& child = **it;
                assert(child.linked_parent == &origin && child.parent == &origin);
                assert(child.sequence == sequence && child.parameters[1] == 1);
                assert(child.position.x == (direction == -1 ? 1280 : 0));
                int gap = index < 2 ? near_gap[sequence] : far_gap[sequence];
                assert(child.position.y == origin.position.y + (index % 2 ? -gap : gap));
            }
            pool.ClearObjects();
        }
    }
    YukariObject& faded = Spawn(actor, 822, 2, 20);
    assert(!faded.channels.alpha && !faded.channels.green && !faded.channels.blue);
    assert(faded.linked_children.size() == 1);
    YukariObject& copy = *faded.linked_children.front();
    assert(copy.sequence == 3 && copy.parameters[0] == 20 && copy.parameters[3] == 1);
    assert(!copy.channels.alpha && !copy.channels.green && !copy.channels.blue);
    pool.ClearObjects();
}

void TestPortals(Yukari& actor, Manager& pool) {
    actor.position.y = 74;
    const short actions[] = {826, 910};
    for (int i = 0; i < 2; ++i) {
        YukariObject& source = Spawn(actor, actions[i], 9);
        assert(source.speed.x == (i ? 0 : 6) && source.speed.y == (i ? 20 : 30));
        assert(source.mask && source.mask->position.y == 74);
        assert(source.linked_children.size() == 1 && source.action_values[0] == -230);
        YukariObject& child = *source.linked_children.front();
        assert(child.sequence == 0 && child.position.y == 190);
        assert(child.mask && child.mask->position.y == 74 && child.mask->scale.x == 10);
        pool.ClearObjects();
    }
    const short gates[] = {812, 857, 930};
    for (int i = 0; i < 3; ++i) {
        YukariObject& gate = Spawn(actor, gates[i], 4);
        assert(gate.action_values[0] == 1 && gate.scale.x == 0 && gate.scale.y == 0);
        assert(pool.Active().size() == 2 && pool.Active().back()->sequence == 5);
        pool.ClearObjects();
    }
    YukariObject& burst = Spawn(actor, 910, 12);
    assert(burst.collision_limit == 1 && pool.Active().size() == 4);
    assert(pool.Active().back()->sequence == 13);
    assert(Spawn(actor, 856, 0).ignore_time_stop == 1);
    assert(Spawn(actor, 920, 0).ignore_time_stop == 0);
    pool.ClearObjects();
}

void Run() {
    ObjectFixture<Yukari, YukariObject> test(kYukari, 14);
    TestMasks(test.actor, test.pool);
    TestPairs(test.actor, test.pool);
    TestPortals(test.actor, test.pool);
}

} // namespace YukariObjects
