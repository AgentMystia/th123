#pragma once

namespace SanaeObjects {

typedef CharacterObjectManager<Sanae, SanaeObject> Manager;

SanaeObject& Spawn(Sanae& actor, short action, int sequence, float angle = 0,
                   float mode = 0, float speed = 8) {
    float args[] = {angle, speed, static_cast<float>(sequence), mode};
    return CreateAtTestPoint<SanaeObject>(actor, action, args);
}

void TestOrbit(Sanae& actor, Manager& pool) {
    SanaeObject& orbit = Spawn(actor, 805, 6, 23);
    assert(orbit.rotation.y == 60 && orbit.rotation.z == 8);
    assert(orbit.action_values[0] == 100 && orbit.action_values[1] == 60);
    assert(orbit.parameters[1] == 0 && orbit.action_values[3] == 2);
    assert(orbit.collision_limit == 5 && orbit.children.size() == 4);
    assert(orbit.linked_children.size() == 6 && pool.Active().size() == 11);
    int satellites = 0;
    std::list<SanaeObject*>::iterator it = orbit.linked_children.begin();
    for (; it != orbit.linked_children.end(); ++it) {
        SanaeObject& point = **it;
        if (point.sequence == 6) {
            ++satellites;
            assert(point.parameters[3] == 72 * satellites && point.parameters[0] == 23);
            assert(point.rotation.z == 8 && point.parent == &orbit);
            assert(point.linked_children.size() == 1 && point.children.empty());
            assert(point.linked_children.front()->sequence == 1);
        } else {
            assert(point.sequence == 1 || point.sequence == 2);
            assert(point.channels.blue == 0 && point.channels.green == 0);
        }
    }
    assert(satellites == 4);
    pool.ClearObjects();

    SanaeObject& ring = Spawn(actor, 855, 2, 10);
    assert(pool.Active().size() == 36 && ring.linked_children.size() == 7);
    assert(ring.children.size() == 7 && ring.linked_children.front()->parameters[0] == 55);
    for (it = ring.linked_children.begin(); it != ring.linked_children.end(); ++it) {
        assert((*it)->parent == &ring && (*it)->sequence == 0);
        assert((*it)->parameters[1] == 40 && (*it)->scale.x == 2);
    }
    pool.ClearObjects();
}

void TestSkills(Sanae& actor, Manager& pool) {
    for (int level = 0; level <= 4; ++level) {
        actor.skill_levels[1] = actor.skill_levels[10] = static_cast<char>(level);
        assert(Spawn(actor, 815, 5).collision_limit == level + 10);
        assert(Spawn(actor, 853, 5).collision_limit == 14);
        SanaeObject& source = Spawn(actor, 822, 4, 0, 1);
        assert(source.skill_index == 10 && source.shadow && source.shadow_offset == -6);
        assert(source.speed.y == -45 && source.gravity.y == 0.5f);
        assert(source.children.size() == 1 + level / 2 * 2);
        assert(source.linked_children.size() == source.children.size());
        assert(source.linked_children.front()->position.x == 300);
        assert(source.linked_children.back()->position.x == 300 + 75 * (level / 2));
        if (level == 4) {
            std::list<SanaeObject*>::iterator it = source.linked_children.begin();
            ++it;
            assert((*it)->position.x == 25 && (*it)->direction == -1);
        }
        pool.ClearObjects();
    }

    SanaeObject& trail = Spawn(actor, 816, 1);
    assert(trail.linked_children.front()->action_data[4] == 255);
    assert(trail.linked_children.front()->trail->radius == 40);
    assert(trail.linked_children.front()->trail->max_samples == 20);
    pool.ClearObjects();
    g_GroundHeight[100] = 14;
    SanaeObject& splash = Spawn(actor, 808, 0);
    assert(splash.mask->position.y == 14 && splash.mask->scale.x == 10);
    assert(pool.Active().size() == 16 && pool.Active().back()->position.y == 14);
    pool.ClearObjects();
    Spawn(actor, 854, 0, 0, 0, 0.49f);
    assert(pool.Active().size() == 1);
    assert(Spawn(actor, 854, 0, 0, 0, 0.5f).position.y == 14);
    assert(pool.Active().size() == 6);
    pool.ClearObjects();
}

void TestStory(Sanae& actor, Manager& pool) {
    const float steps[] = {0, 0.5f, 1, 2};
    for (g_Difficulty = 0; g_Difficulty < 4; ++g_Difficulty) {
        assert(Spawn(actor, 900, 0).action_data[0] == 10 + 5 * g_Difficulty);
        SanaeObject& story = Spawn(actor, 900, 1);
        assert(story.action_values[0] == steps[g_Difficulty]);
        assert(story.linked_children.size() == 1 && story.linked_children.front()->trail);
        pool.ClearObjects();
    }
    g_Difficulty = 0;
    assert(Spawn(actor, 901, 11).collision_limit == 1);
    assert(Spawn(actor, 901, 19, 47).rotation.z == 47);
    SanaeObject& part = Spawn(actor, 913, 3);
    assert(part.action_values[0] == -8 && part.scale.x == 0.5f);
    assert(Spawn(actor, 913, 4).scale.x == 1);
    SanaeObject& column = Spawn(actor, 920, 11);
    assert(column.linked_children.size() == 3);
    assert(column.linked_children.front()->sequence == 10);
    assert(column.linked_children.back()->parameters[3] == 0.4f);
    actor.wind_angle = 37;
    SanaeObject& wind = Spawn(actor, 950, 0);
    assert(wind.screen_space && wind.ignore_time_stop && wind.rotation.z == -37);
    assert(wind.position.x == 320 && wind.position.y == 240);
    pool.ClearObjects();
}

void Run() {
    ObjectFixture<Sanae, SanaeObject> test(kSanae, 20);
    TestOrbit(test.actor, test.pool);
    TestSkills(test.actor, test.pool);
    TestStory(test.actor, test.pool);
}

} // namespace SanaeObjects
