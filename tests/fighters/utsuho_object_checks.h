#pragma once

namespace UtsuhoObjects {

typedef CharacterObjectManager<Utsuho, UtsuhoObject> Manager;

UtsuhoObject& Spawn(Utsuho& actor, short action, int sequence, float extra = 0) {
    float args[] = {-90, 8, static_cast<float>(sequence), extra};
    return CreateAtTestPoint<UtsuhoObject>(actor, action, args);
}

void TestSatellites(Utsuho& actor, Manager& pool) {
    const float step[] = {0.5f, 0.5f, 0.75f, 1.0f};
    for (int level = 0; level <= 3; ++level) {
        g_Difficulty = level;
        UtsuhoObject& cloud = Spawn(actor, 920, 6);
        assert(cloud.action_data[2] == level * 20 && cloud.action_values[3] == step[level]);
        UtsuhoObject& root = Spawn(actor, 930, 0, 2);
        const unsigned count = 3 + level * 2;
        assert(root.linked_children.size() == count + 1);
        assert(root.action_values[0] == 100 && root.action_values[1] == 60);
        assert(root.channels.blue == 128 && root.channels.green == 128);
        std::list<UtsuhoObject*>::iterator it = root.linked_children.begin();
        float last_angle = 0;
        for (unsigned i = 1; i <= count; ++i, ++it) {
            const UtsuhoObject& child = **it;
            last_angle = i * 360.0f / (count + 1) - 90;
            assert(child.sequence == 2 && child.action == 930);
            assert(child.linked_parent == &root && child.parameters[0] == last_angle);
            assert(child.parameters[1] == 0 && child.parameters[3] == 2);
            assert(child.action_values[0] == 100 && child.action_values[1] == 60);
        }
        assert((*it)->sequence == 5 && (*it)->parameters[0] == last_angle);
        assert((*it)->parameters[3] == 2);
        pool.ClearObjects();
    }
}

void TestWings(Utsuho& actor, Manager& pool) {
    for (int wings = 0; wings <= 1; ++wings) {
        UtsuhoObject& burst = Spawn(actor, 802, 0, static_cast<float>(wings));
        assert(burst.collision_limit == 6 && burst.rotation.z == -90);
        assert(pool.Active().size() == (wings ? 23 : 15));
        assert(burst.linked_children.size() == (wings ? 9 : 1));
        assert(burst.linked_children.front()->sequence == 5);
        assert(burst.children.size() == (wings ? 8 : 0));
        int i = 0;
        for (std::list<AttackObject*>::iterator it = burst.children.begin();
             it != burst.children.end(); ++it, ++i) {
            UtsuhoObject& wing = *static_cast<UtsuhoObject*>(*it);
            assert(wing.sequence == 6 && wing.parent == &burst && wing.linked_parent == &burst);
            assert(wing.parameters[0] == -90 && wing.parameters[1] == i * 45);
            assert(wing.trail && wing.trail->radius == 60 && wing.trail->max_samples == 15);
            assert(wing.trail->steps == 1 && wing.trail->blend == kBlendAdd);
        }
        pool.ClearObjects();
    }

    UtsuhoObject& flare = Spawn(actor, 809, 0, 1);
    assert(flare.children.empty() && flare.linked_children.size() == 1);
    assert(pool.Active().size() == 15 && flare.linked_children.front()->sequence == 5);
    pool.ClearObjects();
}

void TestColumns(Utsuho& actor, Manager& pool) {
    UtsuhoObject& outer = Spawn(actor, 816, 3);
    assert(outer.mask && outer.mask->position.x == 100 && outer.mask->position.y == 60);
    assert(outer.mask->scale.x == 10 && outer.mask->scale.y == 10);
    assert(outer.skill_index == 5 && outer.collision_limit == 1);
    assert(outer.linked_children.size() == 1 && outer.linked_children.front()->layer == -1);
    pool.ClearObjects();

    UtsuhoObject& inner = Spawn(actor, 856, 0);
    assert(inner.collision_limit == 99 && inner.action_values[1] == 10);
    assert(inner.linked_children.size() == 2);
    UtsuhoObject& top = *inner.linked_children.front();
    UtsuhoObject& bottom = *inner.linked_children.back();
    assert(top.sequence == 1 && top.position.y == 60 && top.layer == 1);
    assert(bottom.sequence == 5 && bottom.position.y == 0 && bottom.layer == -1);
    assert(bottom.channels.alpha == 0 && bottom.channels.green == 0 && bottom.channels.blue == 0);
    pool.ClearObjects();

    g_GroundHeight[100] = 17;
    UtsuhoObject& wave = Spawn(actor, 864, 0);
    assert(wave.ignore_time_stop && wave.linked_children.size() == 1);
    UtsuhoObject& base = *wave.linked_children.front();
    assert(base.position.y == 17 && base.sequence == 5 && base.layer == 1);
    assert(base.channels.alpha == 255 && base.action_values[0] == 0.2f);
    pool.ClearObjects();
    g_GroundHeight[100] = 0;
}

void TestRings(Utsuho& actor, Manager& pool) {
    UtsuhoObject& center = Spawn(actor, 853, 0);
    assert(center.ignore_time_stop && center.linked_children.size() == 12);
    assert(pool.Active().size() == 25);
    int i = 0;
    for (std::list<UtsuhoObject*>::iterator it = center.linked_children.begin();
         it != center.linked_children.end(); ++it, ++i) {
        UtsuhoObject& satellite = **it;
        assert(satellite.sequence == 2 && satellite.action_values[0] == i * 30);
        assert(satellite.position.x == 100 && satellite.position.y == 60);
        assert(satellite.channels.green == satellite.channels.blue);
        assert(satellite.linked_children.size() == 1);
        UtsuhoObject& glow = *satellite.linked_children.front();
        assert(glow.sequence == 1 && glow.rotation.x == 0 && glow.rotation.y == 0);
        assert(glow.channels.green == 127 && glow.channels.blue == 127);
    }
    pool.ClearObjects();

    for (int level = 2; level <= 3; ++level) {
        actor.skill_levels[6] = static_cast<char>(level);
        UtsuhoObject& source = Spawn(actor, 821, 7);
        assert(source.skill_index == 6 && source.linked_children.size() == 1);
        UtsuhoObject& child = *source.linked_children.front();
        assert(child.sequence == (level == 2 ? 10 : 13));
        assert(child.parent == &source && child.scale.x == 0 && child.collision_limit == 1);
        assert(child.linked_children.size() == 1 && child.linked_children.front()->sequence == 12);
        pool.ClearObjects();
    }
}

void Run() {
    ObjectFixture<Utsuho, UtsuhoObject> test(kUtsuho, 20);
    TestWings(test.actor, test.pool);
    TestColumns(test.actor, test.pool);
    TestRings(test.actor, test.pool);
    TestSatellites(test.actor, test.pool);
}

} // namespace UtsuhoObjects
