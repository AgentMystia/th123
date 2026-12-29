#pragma once

namespace ChirnoObjects {

typedef CharacterObjectManager<Chirno, ChirnoObject> Manager;

ChirnoObject& Spawn(Chirno& actor, short action, int sequence, float angle = 0) {
    float args[] = {angle, 8, static_cast<float>(sequence), 0};
    return CreateAtTestPoint<ChirnoObject>(actor, action, args);
}

void TestSprays(Chirno& actor, Manager& pool) {
    Spawn(actor, 800, 1);
    assert(pool.Active().size() == 13);
    int index = 0;
    std::list<CharacterObject*>::iterator it = pool.Active().begin();
    for (++it; it != pool.Active().end(); ++it, ++index) {
        CharacterObject& flake = **it;
        assert(flake.action == 800 && flake.sequence == (index < 6 ? 2 : 6));
        assert(flake.parameters[1] >= (index < 6 ? 2 : 6));
    }
    pool.ClearObjects();

    const short actions[] = {810, 816, 826, 850, 851, 900, 910};
    const short fragments[] = {810, 810, 810, 850, 810, 900, 910};
    for (int i = 0; i < 7; ++i) {
        Spawn(actor, actions[i], 1);
        assert(pool.Active().size() == 5);
        assert(pool.Active().back()->sequence == 2);
        assert(pool.Active().back()->action == fragments[i]);
        assert(pool.Active().back()->ignore_time_stop == (actions[i] == 850));
        pool.ClearObjects();

        Spawn(actor, actions[i], 4);
        assert(pool.Active().size() == 7);
        int angle = 0;
        it = pool.Active().begin();
        for (++it; it != pool.Active().end(); ++it, angle += 60) {
            assert((*it)->action == fragments[i] && (*it)->sequence == 3);
            assert((*it)->parameters[0] >= angle && (*it)->parameters[0] <= angle + 40);
            assert((*it)->parameters[1] >= 5 && (*it)->parameters[1] <= 15);
        }
        pool.ClearObjects();
    }
}

void TestSkills(Chirno& actor, Manager& pool) {
    const short health[] = {800, 1300, 1450, 1600, 1800};
    CharacterFrameData& beam = g_CommonCharacterPatterns[812]->frames[0];
    beam.x = 7;
    beam.y = 9;
    CharacterPatternData& column = g_CommonCharacterPatterns[820][5];
    column.frames.resize(3);
    for (int level = 0; level <= 4; ++level) {
        actor.skill_levels[1] = actor.skill_levels[2] = actor.skill_levels[8] =
            static_cast<char>(level);
        ChirnoObject& wall = Spawn(actor, 815, 5);
        assert(wall.hp == health[level] && wall.skill_index == 1);
        assert(Spawn(actor, 815, 6).hp == wall.hp);
        ChirnoObject& ice = Spawn(actor, 820, 5);
        assert(ice.frame == level / 2 && ice.collision_limit == 0);
        assert(ice.attack_frame == &column.frames[level / 2]);
        ChirnoObject& source = Spawn(actor, 812, 0, 22);
        assert(source.rotation.z == 22 && source.action_values[0] == 300 + 150 * (level / 2));
        assert(source.linked_children.size() == 2);
        assert(source.linked_children.front()->sequence == 1);
        assert(source.linked_children.back()->sequence == 2);
        pool.ClearObjects();
    }
    ChirnoObject& vertical = Spawn(actor, 811, 6, 25);
    ChirnoObject& horizontal = Spawn(actor, 826, 6, 25);
    assert(vertical.mask->position.y == 300 && horizontal.mask->position.y == 180);
    assert(vertical.rotation.z == 115 && horizontal.rotation.z == 25);
    assert(vertical.scale.x == vertical.scale.y);
    assert(horizontal.scale.x == 2 * horizontal.scale.y);
    pool.ClearObjects();
}

void TestLayers(Chirno& actor, Manager& pool) {
    for (int i = 0; i < 2; ++i) {
        short action = i ? 855 : 852;
        ChirnoObject& spray = Spawn(actor, action, 1);
        assert(spray.linked_children.size() == 1 && pool.Active().size() == 5);
        ChirnoObject& back = *spray.linked_children.front();
        assert(back.sequence == 0 && back.layer == -1 && back.channels.alpha == 128);
        std::list<CharacterObject*>::reverse_iterator last = pool.Active().rbegin();
        CharacterObject& flake = **++last;
        assert(flake.parameters[0] == back.parameters[0]);
        assert(flake.parameters[1] == back.parameters[1]);
        ChirnoObject& edge = Spawn(actor, action, 5, 90);
        assert(std::fabs(edge.speed.y + 4) < 0.0001f);
        assert(std::fabs(edge.scale.x - 0.5f) < 0.0001f && edge.collision_limit == 1);
        pool.ClearObjects();
    }
    ChirnoObject& ellipse = Spawn(actor, 856, 0);
    float args[] = {0, 32, 1};
    CharacterObject* child = ellipse.SpawnChild(856, 100, 60, -1, 1, args, 3);
    assert(child->position.x == 68 && child->position.y == 60);
    args[0] = 90;
    args[2] = 11;
    child = ellipse.SpawnChild(856, 100, 60, -1, 1, args, 3);
    assert(std::fabs(child->position.y - 52) < 0.0001f);
    pool.ClearObjects();
    ChirnoObject& marker = Spawn(actor, 989, 0, 15);
    assert(marker.linked_children.front()->channels.alpha == 0);
    assert(marker.channels.red == 0 && marker.channels.green == 0 && marker.channels.blue == 0);
    pool.ClearObjects();
}

void Run() {
    ObjectFixture<Chirno, ChirnoObject> test(kChirno, 18);
    TestSprays(test.actor, test.pool);
    TestSkills(test.actor, test.pool);
    TestLayers(test.actor, test.pool);
}

} // namespace ChirnoObjects
