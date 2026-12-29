#pragma once

namespace ReimuObjects {

typedef CharacterObjectManager<Reimu, ReimuObject> Manager;

ReimuObject& Spawn(Reimu& actor, short action, int sequence, float extra = 0) {
    float args[] = {-90, 8, static_cast<float>(sequence), extra};
    return CreateAtTestPoint<ReimuObject>(actor, action, args);
}

void TestSkills(Reimu& actor, Manager& pool) {
    ReimuObject& hidden = Spawn(actor, 801, 0);
    assert(hidden.rotation.z == -90 && hidden.scale.x == 0 && hidden.scale.y == 0);
    assert(hidden.collision_limit == 3);
    ReimuObject& shown = Spawn(actor, 801, 2, 1);
    assert(shown.scale.x == 1 && shown.scale.y == 1 && shown.collision_limit == 6);
    pool.ClearObjects();

    for (int level = 2; level <= 4; ++level) {
        actor.skill_levels[4] = actor.skill_levels[10] = static_cast<char>(level);
        ReimuObject& wheel = Spawn(actor, 811, 0);
        assert(wheel.skill_index == 4 && wheel.collision_limit == level + 4);
        assert(wheel.action_values[0] == 1 && wheel.linked_children.size() == 1);
        ReimuObject& child = *wheel.linked_children.front();
        assert(child.sequence == 1 && child.linked_parent == &wheel && child.rotation.z == -90);
        ReimuObject& other = Spawn(actor, 822, 0);
        assert(other.skill_index == 10 && other.collision_limit == (level == 4));
        pool.ClearObjects();
    }

    ReimuObject& ring = Spawn(actor, 817, 9);
    assert(ring.speed.x == 8 && ring.linked_children.size() == 1);
    assert(ring.linked_children.front()->sequence == 2);
    pool.ClearObjects();
}

void TestSequences(Reimu& actor, Manager& pool) {
    // These actions use a single argument, even on a nested spawn.
    const float args[] = {0};
    ReimuObject& layer = CreateAtTestPoint<ReimuObject>(actor, 854, args);
    assert(layer.sequence == 0 && layer.scale.x == 0 && layer.collision_limit == 5);
    assert(pool.Active().size() == 2 && layer.linked_children.empty());
    CharacterObject& secondary = *pool.Active().back();
    assert(secondary.sequence == 3 && secondary.parameters[0] == 3);
    pool.ClearObjects();

    // The band uses sequence three's source rectangle as its pivot.
    CharacterFrameData& frame = g_CommonCharacterPatterns[920][3].frames[0];
    frame.x = 7;
    frame.y = 9;
    ReimuObject& pair = Spawn(actor, 920, 0);
    assert(pair.action_values[3] == 100 && pair.action_values[4] == 60);
    assert(pair.linked_children.size() == 1);
    ReimuObject& band = *pair.linked_children.front();
    assert(band.rotation.z == -225 && band.sequence == 3 && band.scale.y == 0.1f);
    pool.ClearObjects();

    for (int i = 0; i < 10; ++i) {
        ReimuObject& sprite = Spawn(actor, 908, i);
        assert(sprite.sequence == i);
        assert(sprite.action_values[0] == (i == 0 ? 1 : 0));
        assert(sprite.rotation.z == (i < 2 ? 0 : -90));
        assert(sprite.collision_limit == (i >= 4 && i <= 7));
        pool.ClearObjects();
    }
}

void TestStory(Reimu& actor, Manager& pool) {
    actor.position.x = 0;
    actor.position.y = 0;
    const float step[] = {1, 2, 3.5f, 5};
    const short interval[] = {600, 500, 500, 400};
    const int hits[] = {3, 4, 6, 7};
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        ReimuObject& emitter = Spawn(actor, 900, 2);
        assert(emitter.collision_limit == 8 && emitter.action_data[0] == 180 + 60 * level);
        const float args[] = {0, 9, 1};
        ReimuObject& aimed = CreateAtTestPoint<ReimuObject>(actor, 901, args);
        assert(aimed.sequence == 1 && aimed.scale.x == 2.5f && aimed.rotation.z == 0);
        assert(aimed.parameters[0] == -step[level] && args[0] == 0);
        ReimuObject& line = Spawn(actor, 910, 3);
        assert(line.action_data[2] == 2 * (level + 1) && line.action_data[4] == interval[level]);
        ReimuObject& arc = Spawn(actor, 930, 3);
        assert(arc.collision_limit == hits[level] && arc.speed.y == 8);
        ReimuObject& burst = Spawn(actor, 933, 0);
        assert(burst.collision_limit == 99);
        pool.ClearObjects();
    }
}

void Run() {
    ObjectFixture<Reimu, ReimuObject> test(kReimu, 18);
    TestSkills(test.actor, test.pool);
    TestSequences(test.actor, test.pool);
    TestStory(test.actor, test.pool);
}

} // namespace ReimuObjects
