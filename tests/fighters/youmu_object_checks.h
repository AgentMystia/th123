#pragma once

#include <stdexcept>

namespace YoumuObjects {

typedef CharacterObjectManager<Youmu, YoumuObject> Manager;

YoumuObject& Spawn(Youmu& actor, short action, int sequence, float angle = 15) {
    float args[] = {angle, 4, static_cast<float>(sequence), 2, 5};
    return CreateAtTestPoint<YoumuObject>(actor, action, args);
}

void TestAim(Youmu& actor, Manager& pool) {
    actor.position.x = 10;
    actor.position.y = 100;
    YoumuObject& high = Spawn(actor, 800, 1);
    assert(high.parameters[0] == -5 && high.rotation.z == -5 && high.action_values[2] == 0);
    actor.position.y = -200;
    YoumuObject& low = Spawn(actor, 800, 1);
    assert(low.parameters[0] == 15 && low.rotation.z == 15);
    actor.position.y = -40;
    assert(Spawn(actor, 800, 1).rotation.z == 0);
    pool.ClearObjects();
}

void TestSkills(Youmu& actor, Manager& pool) {
    const short duration[] = {30, 50, 50, 50, 80};
    const int speed[] = {2, 3, 3, 3, 4};
    for (int level = 0; level <= 4; ++level) {
        actor.skill_levels[0] = static_cast<char>(level);
        YoumuObject& arc = Spawn(actor, 810, 2);
        assert(arc.action_data[0] == duration[level] && arc.speed.x == speed[level]);
        assert(arc.rotation.x == -30 && arc.rotation.y == -60 && arc.scale.x == 1.2f);
    }
    pool.ClearObjects();

    YoumuObject& pair = Spawn(actor, 810, 4, -25);
    assert(pair.sequence == 4 && pair.collision_limit == 1);
    assert(pool.Active().size() == 2 && pool.Active().back()->sequence == 5);
    assert(pool.Active().back()->rotation.z == -25);
    pool.ClearObjects();

    for (int sequence = 0; sequence <= 2; sequence += 2) {
        YoumuObject& arc = Spawn(actor, 817, sequence);
        assert(arc.parent == &actor && actor.children.back() == &arc);
        assert(arc.center.x == 220 && arc.scale.x == 2 && arc.scale.y == 2);
    }
    assert(actor.children.size() == 2);
    pool.ClearObjects();
    assert(actor.children.empty());
}

void TestEffects(Youmu& actor, Manager& pool) {
    const short action[] = {856, 902};
    for (int i = 0; i < 2; ++i) {
        YoumuObject& masked = Spawn(actor, action[i], 2);
        assert(masked.mask && masked.mask->direction == -1);
        assert(masked.mask->position.x == 100 && masked.mask->position.y == 60);
        assert(masked.mask->scale.x == 10 && masked.mask->scale.y == 10);
        assert(masked.scale.x >= 0.5f && masked.scale.x < 2);
    }
    const int burst_count[] = {4, 7, 10, 12};
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        YoumuObject& burst = Spawn(actor, 901, 6);
        assert(burst.action_data[1] == 30 - 5 * i && burst.action_data[2] == burst_count[i]);
    }
    SeedRandom(73);
    RandomRange(10);
    float wide = static_cast<float>(RandomU32() + 0.75f);
    SeedRandom(73);
    YoumuObject& effect = Spawn(actor, 855, 2);
    assert(effect.ignore_time_stop && effect.scale.x == wide);
    pool.ClearObjects();
}

void TestPose(Youmu& actor, Manager& pool) {
    YoumuObject& companion = Spawn(actor, 800, 0);
    CharacterFrameData& frame = g_CommonCharacterPatterns[812]->frames[0];
    frame.width = 112;
    frame.height = 48;
    frame.texture = 0;
    frame.type = FrameData::kActualSize;

    Youmu::Pose sample = {};
    sample.frame = &frame;
    sample.position.x = 103;
    sample.position.y = -4;
    sample.center.x = -11;
    sample.center.y = 14;
    sample.scale.x = 0.5f;
    sample.scale.y = 1.5f;
    sample.rotation.x = 10;
    sample.rotation.y = 20;
    sample.rotation.z = -30;
    sample.direction = 1;
    sample.collision_limit = 3;
    actor.poses.push_front(sample);
    sample.position.x = 130;
    sample.direction = -1;
    sample.collision_limit = 0;
    for (int i = 0; i < 10; ++i)
        actor.poses.push_front(sample);

    const int commits = capture.commits;
    companion.collision = AttackObject::kBlocked;
    companion.ApplyPose(10);
    assert(companion.attack_frame == &frame && companion.frame_data == &frame);
    assert(capture.commits == commits + 1 && capture.width == 112 && capture.height == 48);
    assert(companion.position.x == 103 && companion.position.y == -4);
    assert(companion.center.x == -11 && companion.center.y == 14);
    assert(companion.scale.x == 0.5f && companion.scale.y == 1.5f);
    assert(companion.rotation.x == 10 && companion.rotation.y == 20);
    assert(companion.rotation.z == -30 && companion.direction == 1);
    assert(companion.collision == AttackObject::kNoContact && companion.collision_limit == 3);

    // Reusing a frame updates the transform without rebuilding its sprite.
    companion.collision = AttackObject::kHitContact;
    companion.collision_limit = 2;
    companion.ApplyPose(0);
    assert(capture.commits == commits + 1);
    assert(companion.position.x == 130 && companion.direction == -1);
    assert(companion.collision == AttackObject::kHitContact && companion.collision_limit == 2);
    try {
        companion.ApplyPose(actor.poses.size());
        assert(false);
    } catch (const std::out_of_range&) {
        assert(companion.position.x == 130 && capture.commits == commits + 1);
    }
    actor.poses.clear();
    pool.ClearObjects();
}

void Run() {
    ObjectFixture<Youmu, YoumuObject> test(kYoumu, 11);
    TestAim(test.actor, test.pool);
    TestSkills(test.actor, test.pool);
    TestEffects(test.actor, test.pool);
    TestPose(test.actor, test.pool);
}

} // namespace YoumuObjects
