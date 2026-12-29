#pragma once

namespace YuyukoObjects {

typedef CharacterObjectManager<Yuyuko, YuyukoObject> Manager;

YuyukoObject& Spawn(Yuyuko& actor, short action, int sequence, float angle = 0,
                    char direction = -1) {
    float args[] = {angle, 4, static_cast<float>(sequence), 30};
    return CreateAtTestPoint<YuyukoObject>(actor, action, args, direction);
}

void TestFan(Yuyuko& actor, Manager& pool) {
    for (int level = 0; level <= 4; ++level) {
        actor.skill_levels[4] = static_cast<char>(level);
        YuyukoObject& parent = Spawn(actor, 811, 14, 25);
        int count = level <= 1 ? 3 : level + 2;
        assert(parent.skill_index == 4 && parent.action_data[4] == count);
        assert(parent.linked_children.size() == count);
        assert(pool.Active().size() == 2 * count + 1);
        int index = 0;
        std::list<YuyukoObject*>::iterator it = parent.linked_children.begin();
        for (; it != parent.linked_children.end(); ++it, ++index) {
            YuyukoObject& segment = **it;
            assert(segment.sequence == index % 4 && segment.linked_parent == &parent);
            assert(segment.rotation.z == index * 15 - 25);
            assert(segment.parameters[1] == 20 && segment.linked_children.size() == 1);
            YuyukoObject& tip = *segment.linked_children.front();
            assert(tip.sequence == segment.sequence + 8 && tip.linked_parent == &segment);
            assert(tip.scale.x == 0 && tip.scale.y == 2 && tip.collision_limit == 1);
            assert(tip.action_values[0] == 100 && tip.action_values[1] == 60);
        }
        pool.ClearObjects();
    }
}

void TestOrbit(Yuyuko& actor, Manager& pool) {
    // Story mode places the sprite relative to the spawn point.
    for (int side = -1; side <= 1; side += 2) {
        char direction = static_cast<char>(side);
        YuyukoObject& horizontal = Spawn(actor, 920, 0, 0, direction);
        assert(horizontal.position.x == 100 + 4 * side && horizontal.position.y == 60);
        assert(horizontal.action_values[0] == 100 && horizontal.action_values[1] == 60);
        assert(horizontal.channels.alpha == 0);
        YuyukoObject& up = Spawn(actor, 920, 0, -90, direction);
        assert(up.position.x == 100 && up.position.y == 64 && up.rotation.z == -90);
    }
    // Action 869 orbits the current owner and takes its layer from the phase.
    actor.position.x = 50;
    actor.position.y = 20;
    actor.action_values[0] = 0;
    YuyukoObject& front = Spawn(actor, 869, 2);
    assert(front.position.x == 46 && front.position.y == 20);
    assert(front.rotation.z == -60 && front.layer == 1);
    assert(front.linked_children.front()->sequence == 1);
    actor.action_values[0] = 90;
    YuyukoObject& back = Spawn(actor, 869, 4);
    assert(back.position.x == 50 && fabs(back.position.y - 19.4f) < 0.0001f);
    assert(back.rotation.z == -90 && back.layer == -1);
    assert(back.linked_children.front()->sequence == 3);
    assert(back.linked_children.front()->layer == -1);
    pool.ClearObjects();
}

void TestLayers(Yuyuko& actor, Manager& pool) {
    YuyukoObject& source = Spawn(actor, 816, 12);
    assert(source.speed.x == 4 && source.speed.y == 0);
    assert(pool.Active().size() == 3 && source.linked_children.empty());
    int seen = 0;
    std::list<CharacterObject*>& objects = pool.Active();
    std::list<CharacterObject*>::iterator it = objects.begin();
    for (; it != objects.end(); ++it) {
        YuyukoObject& part = *static_cast<YuyukoObject*>(*it);
        if (part.sequence == 13) {
            // Only 14 reads the second slot. The fade stays on sequence 13.
            assert(part.parameters[0] == 0 && part.parameters[2] == 13);
            assert(part.pattern->loop);
            for (int i = 0; i < 50; ++i) {
                assert(!part.Advance() && part.sequence == 13);
            }
            seen |= 1;
        } else if (part.sequence == 14) {
            assert(part.parameters[1] == 0.5f && part.parameters[2] == 14);
            seen |= 2;
        }
    }
    assert(seen == 3);
    pool.ClearObjects();
}

void TestDrift(Yuyuko& actor, Manager& pool) {
    for (unsigned int seed = 0; seed < 16; ++seed) {
        SeedRandom(seed);
        const float radius = RandomRange(10) + 10.0f;
        const int length = RandomRange(10) + 5;
        const int phase = RandomRange(360);
        const float size = static_cast<float>(RandomRange(100) * 0.01f) + 1;
        const float rate = static_cast<float>(RandomRange(5) + 3);
        // Sequence 5 samples the drift twice. The second pass overwrites the first.
        RandomRange(100);
        RandomRange(100);
        RandomRange(10);
        RandomRange(100);
        const float drift = static_cast<float>(RandomRange(100) * 0.1f) - 5;
        const float scale = RandomRange(10) * 0.1f + 0.5f;
        const unsigned int next = RandomU32();

        SeedRandom(seed);
        YuyukoObject& trail = Spawn(actor, 854, 1);
        assert(trail.trail && trail.trail->radius == radius && trail.trail->max_samples == length);
        assert(trail.trail->blend == kBlendAdd && trail.trail->texture == g_CardBannerTexture);
        assert(trail.sequence_time == phase && trail.action_values[1] == rate);
        assert(trail.scale.x == size && trail.scale.y == size && trail.speed.y == 4);
        YuyukoObject& drifting = Spawn(actor, 854, 5);
        assert(drifting.action_values[0] == drift && drifting.speed.x == 4);
        assert(drifting.scale.x == scale && drifting.scale.y == scale);
        assert(RandomU32() == next);
    }
    pool.ClearObjects();
}

void Run() {
    ObjectFixture<Yuyuko, YuyukoObject> test(kYuyuko, 17, 816, 13);
    TestFan(test.actor, test.pool);
    TestOrbit(test.actor, test.pool);
    TestLayers(test.actor, test.pool);
    TestDrift(test.actor, test.pool);
}

} // namespace YuyukoObjects
