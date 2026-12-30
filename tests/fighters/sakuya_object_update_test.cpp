#include "object_setup_fixture.h"
#include "battle/battle_manager.h"
#include "fighters/sakuya.h"

#include <list>

CBattleManagerBase* g_BattleManager;
void CBattleManagerBase::ApplyDamage(AttackObject*, Character*, int, int, short, bool) {
    assert(false);
}

template CHandleManagerEx<SakuyaObject>::~CHandleManagerEx();
void Sakuya::Update() { assert(false); }
void Sakuya::InitializeAction() { assert(false); }
void Sakuya::HandleInput() { assert(false); }
void Sakuya::CpuInput() { assert(false); }
void Sakuya::StoryInput() { assert(false); }
bool Sakuya::HandleCustomEvent(int) { assert(false); return false; }

namespace {

typedef ObjectFixture<Sakuya, SakuyaObject> Fixture;

// Start through the real action initializer, then hold the synthetic frame
// for the duration of a test unless it needs an animation transition.
SakuyaObject& Hold(Sakuya& actor, short action, int sequence, float angle = 0,
                   float speed = 4, float extra = 0) {
    float args[] = {angle, speed, static_cast<float>(sequence), extra};
    SakuyaObject& object = CreateAtTestPoint<SakuyaObject>(actor, action, args, 1);
    object.duration = 1000;
    return object;
}

void PrepareFrames(short action, int count) {
    CharacterPatternData& sequence = g_CommonCharacterPatterns[action][0];
    sequence.frames.resize(count);
    for (int i = 0; i < count; ++i) {
        sequence.frames[i].duration = 1000;
    }
}

void TestShot(Fixture& test) {
    PrepareFrames(800, 3);
    test.actor.sounds[3] = 73;
    SakuyaObject& shot = Hold(test.actor, 800, 0);
    SakuyaObject& layer = *shot.linked_children.front();
    shot.Update();
    assert(shot.parameters[1] == 4.5f && shot.position.x == 104 && shot.speed.x == 4);
    layer.Update();
    assert(layer.position.x == 104 && layer.position.y == 60);
    shot.collision = AttackObject::kBlocked;
    shot.Update();
    assert(shot.frame == 2 && !shot.frame_time && shot.sequence_time == 1);
    assert(shot.speed.x < 0 && shot.speed.y >= 5 && shot.speed.y < 8);
    assert(played_sound == 73 && shot.position.x == 104);
    layer.Update();
    assert(!layer.lifetime);
    shot.channels.alpha = 10;
    shot.Update();
    assert(!shot.lifetime && shot.rotation.z == -30 && shot.position.x == 104);

    SakuyaObject& canceled = Hold(test.actor, 800, 0);
    canceled.collision = AttackObject::kClashCanceled;
    canceled.Update();
    assert(!canceled.lifetime && canceled.position.x == 100 && !canceled.sequence_time);
}

void TestTrail(Fixture& test) {
    PrepareFrames(802, 5);
    SakuyaObject& shot = Hold(test.actor, 802, 0);
    shot.SetFrame(1);
    shot.duration = 1;
    shot.Update();
    assert(shot.frame == 2 && !shot.frame_time && shot.position.x == 100.2f);
    assert(shot.trail && shot.trail->max_samples == 10 && shot.linked_children.size() == 1);
    assert(shot.linked_children.front()->sequence == 3);
    shot.duration = 1;
    shot.Update();
    assert(!shot.lifetime && shot.frame == 3 && shot.speed.x == 4);
}

void TestRicochet(Fixture& test) {
    SakuyaObject& shot = Hold(test.actor, 803, 3);
    shot.position.x = g_Camera.right;
    shot.Update();
    assert(shot.sequence == 4 && shot.speed.x == -4 && shot.position.x == 1276);
    assert(shot.sequence_time == 1 && shot.trail);
    shot.collision_limit = 0;
    shot.action_values[1] = 20;
    shot.Update();
    assert(!shot.channels.alpha && shot.lifetime == 1 && shot.action_values[1] == 0);
    shot.Update();
    assert(!shot.lifetime && shot.channels.alpha == 236 && shot.action_values[1] == -20);
}

void TestBounce(Fixture& test) {
    const short actions[] = {811, 856, 900};
    for (int i = 0; i < 3; ++i) {
        PrepareFrames(actions[i], 2);
        SakuyaObject& shot = Hold(test.actor, actions[i], 0);
        shot.SetFrame(1);
        shot.position.y = 1;
        shot.speed.y = -1.5f;
        shot.sequence_time = 29;
        shot.channels.alpha = 20;
        shot.Update();
        assert(shot.speed.y == 1 && shot.position.y == 2 && shot.sequence_time == 30);
        assert(shot.channels.alpha == 20 && shot.lifetime == 1);
        shot.Update();
        assert(!shot.lifetime && shot.speed.y == 0.5f && shot.position.y == 2);
    }
}

void TestOrbitLayers(Fixture& test) {
    Sakuya& actor = test.actor;
    actor.action = 500;
    actor.sequence = 3;
    actor.speed.x = 5;
    actor.speed.y = 2;
    SakuyaObject& center = Hold(actor, 810, 1);
    SakuyaObject& ring = Hold(actor, 810, 2);
    center.Update();
    ring.Update();
    // Only the outer layers compare the fighter's sequence to two.
    assert(center.position.x == 405 && center.position.y == 62 && center.channels.alpha == 255);
    assert(ring.parameters[0] == 10 && ring.action_values[0] == 4 && ring.channels.alpha == 235);
    actor.sequence = 1;
    ring.Update();
    assert(ring.channels.alpha == 235 && ring.rotation.z == -80 && ring.layer == -1);
}

void TestClockHand(Fixture& test) {
    PrepareFrames(815, 4);
    test.actor.skill_levels[4] = 1;
    SakuyaObject& hand = Hold(test.actor, 815, 0, 30, 4, 10);
    hand.Update();
    assert(hand.action_values[0] == 4 && hand.action_values[1] == 3);
    assert(hand.parameters[1] == 3.5f && hand.rotation.z == 3);
    hand.SetFrame(1);
    hand.sequence_time = 24;
    hand.Update();
    assert(!hand.action_data[3] && hand.linked_children.size() == 1);
    assert(hand.linked_children.front()->sequence == 1 && hand.sequence_time == 25);
    hand.Update();
    assert(hand.action_data[3] == 1 && hand.action_values[0] == 10.5f);
    hand.collision_limit = 0;
    hand.Update();
    assert(hand.frame == 3 && !hand.sequence_time && hand.speed.y >= 6 && hand.speed.y < 10);
    assert(hand.action_values[0] == 12.5f && hand.parameters[1] == 2);
}

void TestClockFade(Fixture& test) {
    SakuyaObject& spark = Hold(test.actor, 815, 3);
    spark.channels.alpha = 10;
    spark.channels.green = spark.channels.blue = 10;
    spark.sequence_time = 5;
    spark.Update();
    assert(!spark.channels.green && !spark.channels.blue && spark.channels.alpha == 10);
    assert(spark.scale.x == 1.5f && spark.scale.y == 1.5f && spark.rotation.z == 4);
    spark.Update();
    assert(!spark.channels.alpha && spark.lifetime == 1);
    spark.Update();
    assert(!spark.lifetime && spark.sequence_time == 7);
}

void TestRedirect(Fixture& test) {
    test.actor.skill_levels[5] = 3;
    SakuyaObject& shot = Hold(test.actor, 816, 4);
    shot.position.x = g_Camera.right;
    shot.Update();
    assert(shot.sequence == 5 && shot.speed.x == -4 && !shot.sequence_time);
    assert(shot.position.x == 1280 && !shot.trail);
    shot.position.x = g_Camera.left;
    shot.Update();
    assert(shot.sequence == 6 && !shot.sequence_time && shot.trail && shot.trail->max_samples == 20);
    assert(shot.action_values[0] == 8 && shot.parameters[1] == 30 && shot.position.x == 0);
    shot.duration = 1000;
    shot.Update();
    assert(test.pool.Active().back()->sequence == 8 && shot.sequence_time == 1);
}

void TestRingThreshold(Fixture& test) {
    // The ricochet spark retires at eight. The clock ring takes one more step.
    SakuyaObject& spark = Hold(test.actor, 816, 8, 0, 0.25f);
    SakuyaObject& ring = Hold(test.actor, 862, 8, 0, 0.25f);
    spark.scale.x = ring.scale.x = 1;
    spark.channels.alpha = ring.channels.alpha = 8;
    spark.Update();
    ring.Update();
    assert(!spark.lifetime && spark.channels.alpha == 8 && !spark.sequence_time);
    assert(ring.lifetime == 1 && !ring.channels.alpha && ring.sequence_time == 1);
    assert(spark.parameters[1] == 0.2375f && ring.parameters[1] == 0.2375f);
    assert(spark.scale.x == 1.25f && spark.scale.y == 1.25f);
    assert(ring.scale.x == 1.25f && ring.scale.y == 1.25f);
    ring.Update();
    assert(!ring.lifetime && ring.sequence_time == 1);
}

void TestFrozenShot(Fixture& test) {
    PrepareFrames(818, 5);
    SakuyaObject& shot = Hold(test.actor, 818, 0);
    shot.SetFrame(1);
    test.actor.time_stop = 1;
    shot.Update();
    assert(shot.frame == 1 && shot.ignore_time_stop && !shot.speed.x && shot.position.x == 100);
    test.actor.time_stop = 0;
    shot.Update();
    assert(shot.frame == 2 && !shot.ignore_time_stop && shot.position.x == 100);
    assert(shot.trail && shot.linked_children.front()->sequence == 1 && shot.sequence_time == 1);
    shot.Update();
    assert(shot.speed.x == 4 && shot.position.x == 104 && shot.sequence_time == 2);
}

void TestOrbitRelease(Fixture& test) {
    Sakuya& actor = test.actor;
    CharacterFrameData frame;
    CharacterFrameData* saved = actor.attack_frame;
    actor.attack_frame = &frame;
    for (short mode = 1; mode <= 4; ++mode) {
        actor.orbit_count = 5;
        actor.release_orbit = mode != 4;
        frame.unknown_a0[0] = mode;
        frame.unknown_a0[1] = 35;
        SakuyaObject& shot = Hold(actor, 820, 0, 0, 4, mode == 4 ? 0.0f : 5.0f);
        shot.Update();
        assert(shot.sequence == (mode == 1 ? 1 : mode + 3) && !shot.ignore_time_stop);
        assert(shot.rotation.z == (mode == 4 ? 0 : 35) && shot.parameters[1] == 10 + mode * 5);
        assert(!actor.release_orbit && actor.orbit_count == 4 && !shot.sequence_time);
        assert(shot.trail && shot.trail->max_samples == (mode == 1 ? 4 : 8));
        assert(shot.linked_children.size() == (mode == 1 ? 1 : 2));
    }
    actor.attack_frame = saved;
}

void TestFan(Fixture& test) {
    for (int level = 0; level <= 4; level += 2) {
        test.actor.skill_levels[9] = static_cast<char>(level);
        SakuyaObject& source = Hold(test.actor, 821, 0, 0, 4, 1);
        source.sequence_time = 60;
        source.Update();
        int shots = 10 + 2 * level;
        assert(source.lifetime == 1 && test.pool.Active().size() == 2 + 2 * shots);
        std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
        ++it;
        for (int i = 0; i < shots; ++i) {
            CharacterObject& shot = **++it;
            assert(shot.sequence == 1 && shot.action == 821);
            float offset = (i < 6 + level ? 20.0f : 25.0f) - level * 2;
            int pair = (i < 6 + level ? i : i - 6 - level) / 2;
            float expected = source.parameters[0] + (i % 2 ? -1 : 1) * (offset + pair * 10);
            assert(std::fabs(shot.parameters[0] - expected) < 0.0001f);
            assert((*++it)->sequence == 2);
        }
        source.sequence_time = 80;
        source.Update();
        assert(!source.lifetime && source.sequence_time == 80);
        assert(test.pool.Active().size() == 2 + 4 * shots);
        test.pool.ClearObjects();
    }
}

void TestSpiral(Fixture& test) {
    test.actor.action = 551;
    test.actor.sequence = 1;
    test.actor.skill_levels[10] = 4;
    SakuyaObject& source = Hold(test.actor, 822, 0, 10, 4, 3);
    for (int tick = 0; tick < 3; ++tick) {
        source.Update();
    }
    assert(source.rotation.z == 19 && source.parameters[1] == 4.75f);
    assert(!source.action_data[3] && source.action_data[4] == 2 && test.pool.Active().size() == 4);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    ++it;
    SakuyaObject& shot = *static_cast<SakuyaObject*>(*++it);
    SakuyaObject& layer = *shot.linked_children.front();
    shot.duration = 1000;
    shot.channels.alpha = 252;
    shot.Update();
    assert(shot.channels.alpha == 255 && shot.render_mode == kGrayscale && !shot.trail);
    layer.Update();
    assert(layer.channels.alpha == 20);
    shot.Update();
    assert(shot.trail && shot.render_mode == kNormal && shot.collision_limit == 1);
    assert(!shot.parameters[1] && shot.action_data[0] == 1);
    shot.Update();
    assert(shot.parameters[1] == 0.5f);
}

void TestApproach(Fixture& test) {
    for (int sequence = 3; sequence <= 7; sequence += 4) {
        test.actor.action = sequence == 3 ? 570 : 571;
        SakuyaObject& shot = Hold(test.actor, 823, sequence);
        shot.direction = sequence == 3 ? 1 : -1;
        shot.speed.x = 0;
        shot.position.x = test.actor.position.x - shot.direction * 201;
        shot.Update();
        assert(shot.sequence == sequence && shot.sequence_time == 1);
        shot.position.x += shot.direction;
        shot.Update();
        assert(shot.sequence == sequence + 1 && !shot.sequence_time);
        test.actor.action = 0;
        shot.Update();
        assert(!shot.lifetime && !shot.sequence_time);
    }
}

void TestBrake(Fixture& test) {
    for (int sequence = 5; sequence <= 9; sequence += 4) {
        test.actor.action = sequence == 5 ? 570 : 571;
        SakuyaObject& shot = Hold(test.actor, 823, sequence);
        shot.speed.x = 0.75f;
        shot.channels.alpha = 10;
        shot.Update();
        assert(shot.speed.x == 0.25f && shot.position.x == 100.25f && !shot.channels.alpha);
        shot.Update();
        assert(!shot.speed.x && !shot.lifetime && shot.sequence_time == 1);
    }
}

void TestSplit(Fixture& test) {
    test.actor.sounds[13] = 115;
    SakuyaObject& source = Hold(test.actor, 853, 0, 0, 1, 1);
    source.Update();
    assert(source.parameters[1] == 0.5f && source.position.x == 100.5f);
    assert(test.pool.Active().size() == 1);
    source.Update();
    assert(!source.lifetime && source.position.x == 101 && source.sequence_time == 2);
    assert(played_sound == 115 && test.pool.Active().size() == 12);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    for (int i = 0; i < 3; ++i) {
        CharacterObject& shot = **++it;
        assert(shot.sequence == 1 && shot.parameters[0] == 15 - i * 15);
        assert(shot.parameters[1] == 30 && shot.parameters[3] == 90);
        assert((*++it)->sequence == 4);
        assert((*++it)->sequence == 5);
    }
    assert((*++it)->sequence == 6);
    assert((*++it)->sequence == 7);
}

void TestBurst(Fixture& test) {
    SakuyaObject& source = Hold(test.actor, 853, 8, 45);
    source.sequence_time = 30;
    source.Update();
    assert(source.sequence == 9 && !source.sequence_time && source.parameters[1] == 30);
    assert(test.pool.Active().size() == 3 && source.linked_children.size() == 1);
    SakuyaObject& child = *source.linked_children.front();
    assert(child.sequence == 11 && child.parameters[0] == 45);
    source.sequence_time = 10;
    source.Update();
    assert(source.sequence == 10 && !source.sequence_time && source.collision_limit == 1);
    assert(test.pool.Active().size() == 5);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    for (int i = 1; i < 5; ++i) {
        CharacterObject& shot = **++it;
        if (i == 2) {
            assert(&shot == &child);
        } else {
            assert(shot.sequence == (i == 3 ? 6 : 7));
            assert(shot.parameters[1] == 30 && shot.parameters[3] == 90);
#ifndef TH123_MATCH_RETAIL_LAYOUT
            assert(shot.parameters[0] == 0);
#endif
        }
    }
}

void TestHalo(Fixture& test) {
    Sakuya& actor = test.actor;
    actor.opponent_freeze_time = 0;
    SakuyaObject& halo = Hold(actor, 859, 0, 0, 0);
    halo.action_data[0] = 1;
    halo.scale.x = halo.scale.y = 1;
    halo.position.x = 310;
    halo.position.y = 160;
    halo.Update();
    assert(!actor.opponent_freeze_time && halo.action_data[1] == 1 && halo.parameters[1] == 1);
    halo.position.x += 1;
    halo.action_data[1] = 359;
    halo.Update();
    assert(actor.opponent_freeze_time == 2 && halo.action_data[0] == 2);
    assert(halo.channels.alpha == 118 && halo.scale.x == 0.975f && halo.position.x == 312);
    SakuyaObject& layer = *halo.linked_children.front();
    layer.Update();
    assert(layer.position.x == halo.position.x && layer.channels.alpha == 118);
    assert(layer.scale.x == halo.scale.x && layer.rotation.z == -2);
}

void TestRay(Fixture& test) {
    test.actor.sounds[57] = 101;
    for (int side = 0; side < 4; ++side) {
        for (int fast = 0; fast < 2; ++fast) {
            SakuyaObject& ray = Hold(test.actor, 860, 0, 0, 4, static_cast<float>(fast));
            ray.sequence_time = fast ? 60 : 240;
            ray.position.x = side == 0 ? 1280.0f : side == 1 ? 0.0f : 100.0f;
            ray.position.y = side == 2 ? 960.0f : side == 3 ? 0.0f : 60.0f;
            ray.speed.x = side == 0 ? 4.0f : side == 1 ? -4.0f : 0.0f;
            ray.speed.y = side == 2 ? 4.0f : side == 3 ? -4.0f : 0.0f;
            ray.Update();
            assert(!ray.lifetime && played_sound == 101 && test.pool.Active().size() == 5);
            SakuyaObject& beam = *static_cast<SakuyaObject*>(*++test.pool.Active().begin());
            assert(beam.sequence == (fast ? 8 : 4) && beam.parameters[1] == 80);
            assert(beam.position.x == ray.position.x && beam.position.y == ray.position.y);
            assert(beam.linked_children.size() == 3);
            test.pool.ClearObjects();
        }
    }
}

void TestRayReflection(Fixture& test) {
    test.actor.sounds[56] = 103;
    SakuyaObject& ray = Hold(test.actor, 860, 0, 0, 4, 1);
    ray.position.x = 1280;
    ray.sequence_time = 59;
    ray.Update();
    assert(ray.lifetime == 1 && ray.sequence_time == 60 && played_sound == 103);
    assert(ray.speed.x < 0 && ray.position.x < 1280);
    assert(test.pool.Active().size() == 3 && test.pool.Active().back()->sequence == 3);
}

void TestTimer(Fixture& test) {
    SakuyaObject& face = Hold(test.actor, 861, 0);
    test.actor.freeze_time = 1;
    face.Update();
    assert(face.channels.alpha == 25 && !face.action_data[0]);
    test.actor.freeze_time = 0;
    face.Update();
    assert(face.channels.alpha == 15 && face.action_data[0] == 1);
    test.actor.freeze_time = 30;
    face.Update();
    assert(face.channels.alpha == 5);
    face.Update();
    assert(!face.lifetime && face.sequence_time == 3);
}

void TestTimeStop(Fixture& test) {
    Sakuya& actor = test.actor;
    actor.sounds[53] = 113;
    actor.freeze_time = actor.opponent_freeze_time = actor.rate_bonus_time = 0;
    SakuyaObject& clock = Hold(actor, 862, 1, 720, 0);
    clock.action_values[0] = 90;
    clock.action_data[0] = 1;
    clock.Update();
    assert(clock.action_data[0] == 2 && clock.scale.x == 1 && !actor.freeze_time);
    clock.Update();
    assert(clock.action_data[1] == 1 && played_sound == 113 && test.pool.Active().size() == 9);
    assert(clock.position.x == 400 && clock.position.y == 160);
    assert(actor.freeze_time == 210 && actor.rate_bonus_time == 210 && !actor.opponent_freeze_time);
    assert(test.pool.Active().back()->action == 854 && test.pool.Active().back()->layer == -2);
    clock.channels.alpha = 20;
    clock.Update();
    assert(clock.scale.x == 1.15f && !clock.channels.alpha && clock.lifetime == 1);
    clock.Update();
    assert(!clock.lifetime);
}

void TestClockWaves(Fixture& test) {
    SakuyaObject& waves = Hold(test.actor, 862, 10);
    test.actor.opponent_freeze_time = 10;
    waves.sequence_time = 60;
    waves.Update();
    assert(test.pool.Active().size() == 3 && waves.position.x == 400 && waves.position.y == 160);
    assert((*++test.pool.Active().begin())->sequence == 8 && test.pool.Active().back()->sequence == 9);
    waves.sequence_time = 80;
    waves.Update();
    assert(test.pool.Active().size() == 4 && test.pool.Active().back()->sequence == 9);
    test.actor.opponent_freeze_time = 0;
    waves.Update();
    assert(!waves.lifetime && waves.sequence_time == 81);
}

void TestStoryHalo(Fixture& test) {
    test.actor.hit_stop = 0;
    SakuyaObject& halo = Hold(test.actor, 901, 0, 0, 0);
    halo.position.x = 400;
    halo.position.y = 160;
    halo.action_data[0] = 1;
    halo.action_data[2] = 180;
    halo.scale.x = halo.scale.y = 1;
    halo.Update();
    assert(test.actor.hit_stop == 2 && halo.action_data[0] == 1 && halo.action_data[2] == 181);
    halo.Update();
    assert(halo.action_data[0] == 2 && halo.action_data[2] == 182);
    assert(halo.parameters[1] == 1.5f && halo.channels.alpha == 118);
}

void TestStoryRelease(Fixture& test) {
    Sakuya& actor = test.actor;
    actor.freeze_time = 31;
    SakuyaObject& dart = Hold(actor, 920, 1);
    dart.Update();
    assert(dart.rotation.z == dart.action_values[0] && !dart.collision_limit && !dart.speed.x);
    actor.freeze_time = 30;
    dart.Update();
    assert(dart.sequence == 2 && !dart.sequence_time && dart.collision_limit == 1);
    assert(dart.parameters[1] >= 3 && dart.parameters[1] < 6 && dart.position.x == 100);
    dart.Update();
    assert(!dart.ignore_time_stop && dart.sequence_time == 1 && dart.position.x > 100);

    SakuyaObject& second = Hold(actor, 930, 0);
    actor.freeze_time = 60;
    second.Update();
    assert(second.sequence == 1 && !second.collision_limit && !second.sequence_time);
    actor.freeze_time = 1;
    second.Update();
    assert(second.collision_limit == 1 && second.sequence_time == 1);
}

void TestGuard(Fixture& test) {
    Sakuya& actor = test.actor;
    actor.action = 150;
    actor.guard_effect_active = 1;
    SakuyaObject& guard = Hold(actor, 998, 0);
    guard.Update();
    assert(guard.position.x == 457 && guard.position.y == 154);
    actor.action = 154;
    guard.Update();
    assert(guard.position.y == 120);
    actor.action = 158;
    guard.Update();
    assert(guard.position.y == 160);
    actor.action = 0;
    guard.Update();
    assert(guard.sequence == 1 && !actor.guard_effect_active && guard.channels.alpha == 245);
}

void TestEntrance(Fixture& test) {
    Sakuya& actor = test.actor;
    actor.unknown_86c[0] = 0;
    SakuyaObject& jump = Hold(actor, 999, 0);
    jump.duration = 1;
    jump.Update();
    assert(actor.position.x == 100 && jump.sequence == 1 && !jump.sequence_time);
    assert(jump.speed.x == 15 && jump.speed.y == 15 && jump.gravity.y == 0.2f);
    SakuyaObject& landing = Hold(actor, 999, 4, 2, -1);
    landing.position.y = 1;
    landing.Update();
    assert(actor.unknown_86c[0] == 1 && landing.sequence == 5 && !landing.position.y);
    assert(!landing.speed.x && !landing.speed.y && !landing.gravity.y);
}

void Run(void (*check)(Fixture&)) {
    Fixture test(kSakuya, 12);
    test.actor.action = 0;
    test.actor.direction = 1;
    test.actor.position.x = 400;
    test.actor.position.y = 60;
    test.actor.hp = 1000;
    for (int i = 0; i < Character::kSoundCount; ++i) {
        test.actor.sounds[i] = 0;
    }
    g_Camera.left = 0;
    g_Camera.right = 1280;
    g_Camera.top = 960;
    g_Camera.bottom = 0;
    check(test);
    test.pool.ClearObjects();
}

} // namespace

int main() {
    Run(TestShot);
    Run(TestTrail);
    Run(TestRicochet);
    Run(TestBounce);
    Run(TestOrbitLayers);
    Run(TestClockHand);
    Run(TestClockFade);
    Run(TestRedirect);
    Run(TestRingThreshold);
    Run(TestFrozenShot);
    Run(TestOrbitRelease);
    Run(TestFan);
    Run(TestSpiral);
    Run(TestApproach);
    Run(TestBrake);
    Run(TestSplit);
    Run(TestBurst);
    Run(TestHalo);
    Run(TestRay);
    Run(TestRayReflection);
    Run(TestTimer);
    Run(TestTimeStop);
    Run(TestClockWaves);
    Run(TestStoryHalo);
    Run(TestStoryRelease);
    Run(TestGuard);
    Run(TestEntrance);
    return 0;
}
