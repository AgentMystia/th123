#pragma once

namespace SakuyaObjects {

typedef CharacterObjectManager<Sakuya, SakuyaObject> Manager;

SakuyaObject& Spawn(Sakuya& actor, short action, int sequence, float angle = 0,
                    float mode = 0, char direction = -1) {
    float args[] = {angle, 8, static_cast<float>(sequence), mode};
    return CreateAtTestPoint<SakuyaObject>(actor, action, args, direction);
}

void TestRing(Sakuya& actor, Manager& pool) {
    for (int level = 0; level <= 4; ++level) {
        actor.skill_levels[4] = static_cast<char>(level);
        SakuyaObject& source = Spawn(actor, 815, 0, 0, 9, 1);
        int count = level + 8;
        assert(source.collision_limit == 4 + level / 2);
        assert(source.action_data[0] == 100 && source.action_data[1] == 60);
        assert(pool.Active().size() == 2 * count);
        assert(source.children.size() == 2 * count - 1);
        assert(source.linked_children.size() == source.children.size());
        int i = 1;
        std::list<SakuyaObject*>::iterator it = source.linked_children.begin();
        for (; it != source.linked_children.end(); ++it, ++i) {
            SakuyaObject& part = **it;
            assert(part.linked_parent == &source && part.parent == &source);
            assert(part.direction == (i < count ? 1 : -1));
            assert(std::fabs(part.rotation.z - (i % count) * 360.0 / count) < 0.0001);
            assert(part.parameters[1] == 8 && part.parameters[3] == 9);
        }
        pool.ClearObjects();
    }
    assert(Spawn(actor, 815, 0).linked_children.empty());
    assert(Spawn(actor, 815, 0, 30, 0, 1).linked_children.empty());
    pool.ClearObjects();
}

void TestSkill(Sakuya& actor, Manager& pool) {
    for (int level = 0; level <= 4; ++level) {
        actor.skill_levels[5] = static_cast<char>(level);
        for (int mode = 0; mode < 2; ++mode) {
            SakuyaObject& first = Spawn(actor, 816, 0, 0, static_cast<float>(mode));
            SakuyaObject& later = Spawn(actor, 816, 4, 0, static_cast<float>(mode));
            assert(first.collision_limit == 5 + (level == 4) + mode);
            assert(later.collision_limit == 3 + (level >= 3) + (level == 4) + mode * 2);
            assert(first.speed.x == 8 && later.speed.x == 8);
            assert(first.linked_children.size() == 1 && later.linked_children.size() == 1);
            assert(later.linked_children.front()->sequence == 3);
            pool.ClearObjects();
        }
    }
    for (int i = 0; i < 2; ++i) {
        SakuyaObject& trail = Spawn(actor, 860, i == 0 ? 4 : 8);
        assert(trail.collision_limit == (i == 0 ? 10 : 8));
        assert(trail.trail && trail.trail->radius == 15 && trail.trail->max_samples == 20);
        assert(trail.speed.x == 8 && trail.linked_children.size() == 3);
        assert(trail.linked_children.front()->sequence == 1);
        assert(trail.linked_children.back()->sequence == 6);
        pool.ClearObjects();
    }
}

void TestLayers(Sakuya& actor, Manager& pool) {
    const short actions[] = {859, 862, 901};
    for (int i = 0; i < 3; ++i) {
        SakuyaObject& source = Spawn(actor, actions[i], 0);
        assert(source.linked_children.size() == 3 && source.speed.x == 8);
        assert(source.channels.alpha == 128 && source.scale.x == 0);
        int sequence = 1;
        std::list<SakuyaObject*>::iterator it = source.linked_children.begin();
        for (; it != source.linked_children.end(); ++it, ++sequence) {
            assert((*it)->action == (i == 2 ? 901 : 859) && (*it)->sequence == sequence);
            assert((*it)->direction == 1 && (*it)->layer == -1);
        }
        pool.ClearObjects();
    }
    SakuyaObject& burst = Spawn(actor, 862, 1);
    assert(burst.ignore_time_stop && burst.linked_children.size() == 2);
    assert(pool.Active().size() == 6);
    assert(pool.Active().back()->parameters[1] == -15);
    assert(pool.Active().back()->action_values[0] == 0.9f);
    pool.ClearObjects();
    for (int i = 0; i < 2; ++i) {
        SakuyaObject& story = Spawn(actor, i == 0 ? 920 : 930, 1);
        assert(story.ignore_time_stop && story.collision_limit == 1);
        assert(std::fabs(story.action_values[0]) >= 20 && story.action_values[1] == 10);
        assert(story.speed.x == 8 && story.linked_children.front()->sequence == 3);
        pool.ClearObjects();
    }
}

void Run() {
    ObjectFixture<Sakuya, SakuyaObject> test(kSakuya, 11);
    TestRing(test.actor, test.pool);
    TestSkill(test.actor, test.pool);
    TestLayers(test.actor, test.pool);
}

} // namespace SakuyaObjects
