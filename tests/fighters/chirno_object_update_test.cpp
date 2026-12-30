#include "object_setup_fixture.h"
#include "battle/battle_manager.h"
#include "fighters/chirno.h"

#include <list>

CBattleManagerBase* g_BattleManager;
void CBattleManagerBase::ApplyDamage(AttackObject*, Character*, int, int, short, bool) {
    assert(false);
}

template CHandleManagerEx<ChirnoObject>::~CHandleManagerEx();
void Chirno::Update() { assert(false); }
void Chirno::InitializeAction() { assert(false); }
void Chirno::HandleInput() { assert(false); }
void Chirno::CpuInput() { assert(false); }
void Chirno::StoryInput() { assert(false); }
bool Chirno::HandleCustomEvent(int) { assert(false); return false; }

namespace {

typedef ObjectFixture<Chirno, ChirnoObject> Fixture;

// The pool runs the real action initializer. Hold the first frame until a
// check explicitly selects a transition or advances the animation.
ChirnoObject& Hold(Fixture& test, short action, int sequence, float angle = 0,
                   float speed = 4, float extra = 0, char direction = 1) {
    float args[] = {angle, speed, static_cast<float>(sequence), extra};
    ChirnoObject& object = CreateAtTestPoint<ChirnoObject>(test.actor, action, args, direction);
    object.duration = 1000;
    return object;
}

int Count(Fixture& test, int action, int sequence) {
    int count = 0;
    std::list<CharacterObject*>& objects = test.pool.Active();
    for (std::list<CharacterObject*>::iterator i = objects.begin(); i != objects.end(); ++i) {
        if ((*i)->action == action && (*i)->sequence == sequence) {
            ++count;
        }
    }
    return count;
}

bool Near(float a, float b) {
    return std::fabs(a - b) < 0.0001f;
}

void TestShot(Fixture& test) {
    test.actor.sounds[1] = 81;
    ChirnoObject& shot = Hold(test, 800, 0);
    shot.Update();
    assert(shot.position.x == 104 && shot.position.y == 60);
    assert(shot.parameters[1] == 4.25f && shot.sequence_time == 1);
    shot.position.y = 0;
    shot.Update();
    assert(!shot.lifetime && shot.sequence_time == 1 && shot.position.x == 104);
    assert(shot.parameters[1] == 4.5f && played_sound == 81);
    assert(Count(test, 800, 4) == 2 && Count(test, 800, 5) == 3 && Count(test, 800, 6) == 3);
    ChirnoObject& edge = Hold(test, 800, 7);
    edge.position.x = 1380;
    edge.Update();
    assert(edge.lifetime && edge.position.x == 1384);
    edge.Update();
    assert(!edge.lifetime && edge.sequence_time == 1);
}

void TestShotBounce(Fixture& test) {
    ChirnoObject& piece = Hold(test, 800, 4);
    piece.position.y = 0;
    piece.speed.y = -1.5f;
    piece.speed.x = 8;
    piece.action_data[0] = 1;
    piece.channels.alpha = 10;
    piece.Update();
    assert(piece.position.x == 104 && piece.position.y == 1.5f && piece.channels.alpha == 10);
    piece.Update();
    assert(!piece.channels.alpha && piece.lifetime && piece.sequence_time == 2);
    piece.Update();
    assert(!piece.lifetime && piece.sequence_time == 2);
}

void TestHeavyTrail(Fixture& test) {
    ChirnoObject& shot = Hold(test, 801, 0, 0, 22);
    shot.Update();
    assert(shot.position.x == 122 && shot.parameters[1] == 22.5f);
    assert(test.pool.Active().size() == 4);
    assert(Count(test, 801, 1) == 1 && Count(test, 801, 2) == 1 && Count(test, 801, 3) == 1);
    shot.collision = AttackObject::kHitContact;
    shot.Update();
    assert(shot.parameters[1] == 3 && shot.action_data[0] == 1);
    shot.Update();
    assert(!shot.collision && !shot.action_data[0] && shot.parameters[1] == 3);
    shot.collision = AttackObject::kClashLost;
    shot.Update();
    assert(!shot.lifetime && !shot.collision_limit && shot.sequence_time == 3);
    assert(Count(test, 801, 4) + Count(test, 801, 5) + Count(test, 801, 6) == 8);
}

void TestGroundSpray(Fixture& test) {
    ChirnoObject& shot = Hold(test, 802, 7, 0, 6);
    shot.position.y = 0;
    shot.Update();
    assert(!shot.lifetime && !shot.sequence_time && test.pool.Active().size() == 31);
    assert(Count(test, 802, 1) == 1 && Count(test, 802, 0) == 5);
    assert(Count(test, 802, 2) == 12 && Count(test, 802, 3) == 12);
    int front = 0, back = 0;
    std::list<CharacterObject*>::iterator i = test.pool.Active().begin();
    for (; i != test.pool.Active().end(); ++i) {
        if ((*i)->sequence == 2) {
            assert((*i)->parameters[1] == 25);
            if ((*i)->layer < 0) {
                ++back;
            } else {
                ++front;
            }
        }
    }
    assert(front && back && front + back == 12);
}

void TestCrystal(Fixture& test) {
    ChirnoObject& crystal = Hold(test, 805, 0, 0, 8);
    crystal.sequence_time = 45;
    crystal.Update();
    assert(crystal.lifetime && crystal.sequence_time == 46 && Near(crystal.speed.x, 7.36f));
    crystal.Update();
    assert(!crystal.lifetime && crystal.sequence_time == 46);
    ChirnoObject& flake = Hold(test, 805, 1);
    flake.sequence_time = 39;
    flake.channels.alpha = 16;
    flake.Update();
    assert(flake.scale.x == 0.2f && flake.scale.y == 0.2f && flake.channels.alpha == 16);
    flake.Update();
    assert(!flake.channels.alpha && flake.lifetime && flake.speed.y == -0.3f);
}

void TestHoming(Fixture& test) {
    ChirnoObject& shot = Hold(test, 806, 0);
    shot.Update();
    assert(shot.parameters[0] == -1 && shot.speed.y > 0);
    assert(test.pool.Active().size() == 4 && Count(test, 806, 4) == 1 && Count(test, 806, 5) == 1);
    ChirnoObject& trail = Hold(test, 806, 5);
    trail.sequence_time = 40;
    trail.Update();
    assert(!trail.lifetime && trail.sequence_time == 40);
    assert(Count(test, 806, 3) == 1 && Count(test, 806, 4) == 4);
    ChirnoObject& flash = Hold(test, 806, 3);
    flash.sequence_time = 1;
    flash.Update();
    assert(flash.collision_limit == 1);
    flash.Update();
    assert(!flash.collision_limit);
}

void TestHandThrow(Fixture& test) {
    test.actor.action = 412;
    test.actor.sounds[3] = 83;
    test.actor.frame = 4;
    ChirnoObject& shot = Hold(test, 807, 0, 0, 4, 0, -1);
    shot.Update();
    assert(played_sound == 83 && shot.sequence == 1 && !shot.sequence_time);
    assert(shot.position.x == 380 && shot.position.y == 48);
    assert(shot.speed.x == 5 && shot.speed.y == 17.5f);
    shot.duration = 1000;
    shot.sequence_time = 1;
    shot.Update();
    assert(shot.rotation.z == -12 && shot.extra_box);
    assert(shot.position.x == 375 && shot.position.y == 65 && shot.speed.y == 17);

    test.actor.sequence = 4;
    test.actor.frame = 2;
    ChirnoObject& second = Hold(test, 807, 0);
    second.Update();
    assert(second.sequence == 2 && second.speed.x == 2.5f && second.speed.y == 35);
}

void TestInheritedThrow(Fixture& test) {
    test.actor.action = 416;
    test.actor.sequence = 2;
    test.actor.frame = 1;
    test.actor.speed.x = 2;
    test.actor.speed.y = -3;
    ChirnoObject& shot = Hold(test, 808, 0);
    shot.Update();
    assert(shot.sequence == 1 && shot.speed.x == 9.5f && shot.speed.y == 7);
    assert(shot.position.x == 420 && shot.position.y == 48 && Count(test, 808, 4) == 1);
    shot.hp = -1000;
    shot.Update();
    assert(!shot.lifetime && Count(test, 808, 6) == 4 && Count(test, 808, 7) == 4);
}

void TestSkillCharge(Fixture& test) {
    test.actor.action = 503;
    test.actor.action_data[0] = 2;
    ChirnoObject& charge = Hold(test, 810, 0);
    charge.sequence_time = 15;
    charge.Update();
    assert(charge.position.x == 400 && charge.position.y == 280);
    assert(charge.action_values[0] == 0.51f && Count(test, 810, 1) == 1);
    test.actor.sequence = 2;
    charge.Update();
    assert(charge.action_data[0] && charge.channels.alpha == 255);
    charge.Update();
    assert(charge.channels.alpha == 245 && charge.sequence_time == 18);

    ChirnoObject& shot = Hold(test, 810, 5);
    shot.collision = AttackObject::kHitContact;
    shot.Update();
    assert(!shot.lifetime && Count(test, 810, 8) + Count(test, 810, 9) == 4);
}

void TestTrapRange(Fixture& test) {
    test.actor.sounds[7] = 87;
    ChirnoObject& trap = Hold(test, 811, 10);
    test.actor.position.x = 250;
    trap.Update();
    assert(trap.lifetime && Count(test, 811, 2) == 2);
    test.actor.position.x = 249;
    test.actor.position.y = 160;
    trap.Update();
    assert(trap.lifetime && trap.sequence_time == 2);
    test.actor.position.y = 159;
    trap.Update();
    assert(!trap.lifetime && trap.sequence_time == 2 && played_sound == 87);
    assert(Count(test, 811, 5) == 6 && Count(test, 811, 6) == 3 && Count(test, 811, 11) == 1);
}

void TestTrapDelay(Fixture& test) {
    test.actor.skill_levels[4] = 2;
    ChirnoObject& trap = Hold(test, 811, 10, 0, 0, 5.75f);
    trap.sequence_time = 364;
    trap.Update();
    assert(trap.lifetime && trap.sequence_time == 365);
    trap.Update();
    assert(!trap.lifetime && trap.sequence_time == 365);
    test.actor.action = 506;
    ChirnoObject& cancel = Hold(test, 811, 10);
    cancel.Update();
    assert(!cancel.lifetime && !cancel.sequence_time);
}

void TestBeam(Fixture& test) {
    g_CommonCharacterPatterns[812]->frames[0].x = 7;
    g_CommonCharacterPatterns[812]->frames[0].y = 9;
    test.actor.action = 514;
    test.actor.skill_levels[8] = 4;
    ChirnoObject& beam = Hold(test, 812, 0);
    beam.Update();
    assert(beam.extra_box && beam.position.x == 100 && beam.action_values[1] == 15);
    assert(beam.action_values[0] == 600 && !beam.action_data[4]);
    test.actor.sequence = 5;
    beam.Update();
    assert(beam.action_data[4] && beam.action_values[0] == 15 && beam.position.x == 104);
    beam.collision_limit = 0;
    beam.Update();
    assert(beam.action_data[0] && beam.position.x == 104 && beam.sequence_time == 2);
    beam.Update();
    assert(beam.scale.y == 0.85f && beam.position.x == 108 && beam.sequence_time == 3);
}

void TestRolling(Fixture& test) {
    test.actor.action = 520;
    test.actor.sequence = 1;
    test.actor.speed.x = 6;
    ChirnoObject& ball = Hold(test, 815, 5);
    ball.sequence_time = 1;
    ball.Update();
    assert(ball.extra_box && ball.collision_limit == 99 && Count(test, 815, 0) == 1);
    assert(ball.scale.x == 1.02f && ball.scale.y == ball.scale.x);
    ball.collision = AttackObject::kHitContact;
    ball.action_data[1] = 14;
    ball.Update();
    assert(ball.action_data[1] == 15 && test.actor.collision == ball.collision);
    ball.Update();
    assert(!ball.action_data[1] && !test.actor.collision && !ball.collision);
    test.actor.sequence = 3;
    ball.Update();
    assert(ball.sequence == 7 && ball.speed.x == 8 && ball.collision_limit == 1);
}

void TestCarriedIce(Fixture& test) {
    test.actor.action = 525;
    test.actor.sequence = 1;
    ChirnoObject& left = Hold(test, 816, 5);
    ChirnoObject& right = Hold(test, 817, 6);
    right.sequence_time = left.sequence_time = 1;
    left.Update();
    right.Update();
    assert(left.position.x == 400 && right.position.y == 60);
    test.actor.sequence = 2;
    left.Update();
    test.actor.sequence = 1;
    test.actor.action = 529;
    right.Update();
    assert(!left.lifetime && !right.lifetime && left.sequence_time == 2 && right.sequence_time == 2);
    for (int action = 816; action <= 817; ++action) {
        assert(Count(test, action, 8) + Count(test, action, 9) == 12 && Count(test, action, 2) == 8);
    }
}

void TestThrow(Fixture& test) {
    test.actor.action = 540;
    test.actor.sequence = 2;
    test.actor.frame = 1;
    ChirnoObject& ball = Hold(test, 820, 5);
    ball.Update();
    assert(ball.action_data[0] && ball.collision_limit == 1 && !ball.sequence_time);
    assert(ball.position.x == 420 && ball.position.y == 48 && ball.speed.x == 6 && ball.speed.y == 12);
    ball.Update();
    assert(ball.position.x == 432 && ball.position.y == 71 && ball.speed.y == 11.5f);
}

void TestDoubleMotion(Fixture& test) {
    for (short action = 820; action <= 822; action += 2) {
        ChirnoObject& chip = Hold(test, action, 6);
        chip.Update();
        assert(chip.position.x == 108 && Near(chip.position.y, 59.3f));
        assert(chip.speed.y == -0.35f && chip.sequence_time == 1);
        chip.collision = AttackObject::kClashLost;
        chip.Update();
        assert(!chip.lifetime && chip.sequence_time == 1 && chip.position.x == 108);
    }
    // Both objects scatter the fragments of action 820.
    assert(Count(test, 820, 8) + Count(test, 820, 9) == 6 && Count(test, 820, 2) == 4);
}

void TestOrb(Fixture& test) {
    test.actor.sounds[15] = 95;
    test.actor.position.x = 280;
    test.actor.position.y = -40;
    test.actor.skill_levels[6] = 4;
    ChirnoObject& orb = Hold(test, 821, 0, 0, 1);
    orb.sequence_time = 20;
    orb.Update();
    assert(orb.lifetime && orb.position.x == 101 && orb.parameters[1] == 1);
    assert(Count(test, 821, 2) == 1 && Count(test, 821, 6) == 1);
    orb.Update();
    assert(!orb.lifetime && orb.sequence_time == 21 && played_sound == 95);
    assert(Count(test, 821, 3) == 16);
    int index = 0;
    std::list<CharacterObject*>::iterator i = test.pool.Active().begin();
    for (; i != test.pool.Active().end(); ++i) {
        if ((*i)->sequence == 3) {
            // Each division truncates before multiplying by the shot index.
            assert((*i)->parameters[0] == index * 22 + 11);
            ++index;
        }
    }
}

void TestFreeze(Fixture& test) {
    test.actor.action = 551;
    test.actor.skill_levels[10] = 3;
    ChirnoObject& shot = Hold(test, 822, 0);
    shot.collision = AttackObject::kHitContact;
    shot.sequence_time = 12;
    shot.Update();
    assert(test.actor.action_data[0] == 1 && shot.position.x == 104);
    shot.Update();
    assert(!shot.lifetime && shot.sequence_time == 13 && shot.position.x == 104);
    assert(Count(test, 822, 2) == 2 && Count(test, 822, 3) == 2);
}

void TestCrystalTrail(Fixture& test) {
    ChirnoObject& shot = Hold(test, 825, 0, 0, 0.5f);
    shot.sequence_time = 12;
    shot.Update();
    assert(shot.position.x == 101 && shot.parameters[1] == 1 && Count(test, 825, 4) == 1);
    shot.Update();
    assert(shot.lifetime && shot.sequence_time == 14);
    shot.Update();
    assert(!shot.lifetime && shot.position.x == 102 && Count(test, 825, 4) == 2);
}

void TestLance(Fixture& test) {
    test.actor.action = 569;
    test.actor.sequence = 2;
    test.actor.frame = 4;
    ChirnoObject& lance = Hold(test, 826, 6);
    lance.Update();
    assert(lance.position.x == 125 && lance.action_values[0] == 25 && !lance.sequence_time);
    assert(lance.collision_limit == 1 && lance.action_data[0] == 1);
    assert(lance.parameters[1] >= 35 && lance.parameters[1] < 60);
    lance.Update();
    assert(Count(test, 826, 3) == 1 && lance.position.x == 125 + lance.parameters[1]);
    lance.collision = AttackObject::kClashLost;
    lance.Update();
    assert(!lance.lifetime && Count(test, 826, 8) + Count(test, 826, 9) == 8);
}

void TestFanStop(Fixture& test) {
    test.actor.action = 572;
    test.actor.sequence = 2;
    test.actor.frame = 4;
    test.actor.hit_stop = 2;
    ChirnoObject& fan = Hold(test, 827, 12);
    fan.Update();
    assert(fan.lifetime && fan.position.x == 400 && !fan.sequence_time);
    test.actor.hit_stop = 0;
    fan.Update();
    assert(fan.sequence_time == 1);
    test.actor.frame = 5;
    fan.Update();
    assert(!fan.lifetime && fan.sequence_time == 1);
}

void TestFrozenGround(Fixture& test) {
    const short actions[] = {811, 826, 851};
    for (int i = 0; i < 3; ++i) {
        ChirnoObject& ball = Hold(test, actions[i], 0);
        ball.action_data[0] = 1;
        ball.position.y = -1;
        ball.Update();
        assert(!ball.lifetime && !ball.sequence_time);
        assert(Count(test, 811, 10) == 1 && Count(test, 811, 4) == 1);
        assert(Count(test, 811, 2) == 8 && Count(test, 811, 3) == 15);
#ifndef TH123_MATCH_RETAIL_LAYOUT
        std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
        for (; it != test.pool.Active().end(); ++it) {
            if ((*it)->sequence == 10) {
                assert((*it)->parameters[3] == 0);
                (*it)->Update();
                assert((*it)->lifetime && (*it)->sequence_time == 1);
                break;
            }
        }
#endif
        test.pool.ClearObjects();
    }
}

void TestMist(Fixture& test) {
    test.actor.action = 321;
    test.actor.frame = 9;
    test.actor.direction = -1;
    test.actor.hit_stop = 1;
    ChirnoObject& mist = Hold(test, 848, 4);
    mist.Update();
    assert(mist.direction == -1 && mist.position.x == 380 && mist.position.y == 48);
    assert(mist.sequence_time == 1 && Count(test, 848, 3) == 1 && Count(test, 848, 5) == 1);
    test.actor.frame = 10;
    mist.Update();
    assert(mist.scale.x == 0.98f && mist.sequence_time == 2);
}

void TestGraze(Fixture& test) {
    test.actor.action = 526;
    test.actor.sequence = 1;
    test.actor.hit_stop = 1;
    ChirnoObject& ice = Hold(test, 849, 3);
    ice.collision = AttackObject::kGrazed;
    ice.Update();
    assert(!ice.collision && ice.collision_limit == 6 && !ice.sequence_time);
    ice.collision = AttackObject::kHitContact;
    ice.action_data[0] = 4;
    ice.Update();
    assert(ice.action_data[0] == 5 && ice.collision && !ice.sequence_time);
    test.actor.hit_stop = 0;
    ice.Update();
    assert(!ice.action_data[0] && !ice.collision && ice.sequence_time == 1);
}

void TestSpellCharge(Fixture& test) {
    test.actor.action = 650;
    test.actor.direction = -1;
    ChirnoObject& ice = Hold(test, 850, 0);
    ice.Update();
    assert(ice.position.x == 380 && ice.position.y == 48 && Count(test, 850, 1) == 1);
    test.actor.sequence = 2;
    ice.Update();
    assert(ice.action_data[0] && ice.channels.alpha == 255);
    ice.Update();
    assert(ice.channels.alpha == 245 && ice.sequence_time == 3);
}

void TestPillars(Fixture& test) {
    ChirnoObject& runner = Hold(test, 851, 10);
    runner.sequence_time = 12;
    runner.Update();
    assert(runner.position.x == 130 && runner.position.y == 0);
    assert(Count(test, 851, 2) == 2 && Count(test, 851, 5) == 1 && Count(test, 851, 6) == 1);
    assert(test.pool.Active().size() == 6);
    runner.position.x = 1350;
    runner.Update();
    assert(!runner.lifetime && runner.position.x == 1380 && runner.sequence_time == 13);
}

void TestOrbit(Fixture& test) {
    test.actor.sounds[15] = 95;
    ChirnoObject& orbit = Hold(test, 852, 1);
    orbit.sequence_time = 12;
    orbit.Update();
    assert(!Count(test, 852, 5) && !orbit.action_values[0]);
    orbit.sequence_time = 15;
    orbit.Update();
    assert(Count(test, 852, 4) == 1 && Count(test, 852, 5) == 1 && orbit.action_values[0] == 1);
    orbit.sequence_time = 180;
    orbit.action_values[0] = 56;
    orbit.Update();
    assert(!orbit.lifetime && played_sound == 95 && orbit.action_values[0] == 57);
    assert(Count(test, 852, 4) == 20 && Count(test, 852, 5) == 20);
    assert(Count(test, 852, 7) == 2 && Count(test, 852, 3) == 123);
}

void TestShortOrbit(Fixture& test) {
    test.actor.sounds[15] = 95;
    ChirnoObject& orbit = Hold(test, 855, 1);
    orbit.Update();
    assert(Count(test, 855, 5) == 1 && orbit.action_values[0] == 1);
    orbit.sequence_time = 120;
    orbit.action_values[0] = 37;
    orbit.Update();
    assert(!orbit.lifetime && !played_sound && orbit.action_values[0] == 37);
    assert(Count(test, 855, 4) == 19 && Count(test, 855, 5) == 19);
    assert(Count(test, 852, 7) == 2 && !Count(test, 855, 7));
}

void TestBlizzard(Fixture& test) {
    test.actor.action = 654;
    test.actor.sequence = 1;
    test.actor.sounds[102] = 92;
    ChirnoObject& source = Hold(test, 854, 0);
    source.Update();
    assert(!source.ignore_time_stop && source.position.x == 420 && source.position.y == 48);
    assert(played_sound == 92 && Count(test, 854, 1) == 1 && Count(test, 854, 2) == 1);
    assert(Count(test, 854, 3) == 1 && Count(test, 854, 4) == 1 && Count(test, 854, 15) == 1);
    test.actor.sequence = 2;
    test.actor.frame = 9;
    source.Update();
    assert(source.action_data[0] && Count(test, 854, 4) == 2);
}

void TestEllipse(Fixture& test) {
    test.actor.action = 606;
    test.actor.sequence = 4;
    test.actor.sequence_time = 119;
    ChirnoObject& ellipse = Hold(test, 856, 0);
    ellipse.sequence_time = 18;
    SeedRandom(5489);
    ellipse.Update();
    assert(ellipse.extra_box && ellipse.position.x == 400 && ellipse.position.y == 175);
    assert(Count(test, 856, 1) == 1 && Count(test, 856, 4) == 1 && Count(test, 852, 3) == 6);
    CharacterObject* flake = ellipse.linked_children.back();
    assert(flake->sequence == 4 && flake->layer == -1);
    // The fifth and sixth draws give 25 for y and 193 for x. The unsigned
    // subtraction wraps before the y displacement is scaled.
    assert(Near(flake->position.x, 502.3f) && flake->position.y > 1.4e9f);
    test.actor.sequence_time = 120;
    ellipse.Update();
    assert(ellipse.action_data[0] && ellipse.channels.alpha == 255);
    ellipse.Update();
    assert(ellipse.channels.alpha == 247);
}

void TestChipStop(Fixture& test) {
    test.actor.action = 607;
    test.actor.sequence = 2;
    test.actor.frame = 10;
    test.actor.hit_stop = 1;
    ChirnoObject& chip = Hold(test, 857, 9);
    chip.Update();
    assert(chip.lifetime && chip.position.x == 400 && !chip.sequence_time);
    test.actor.frame = 11;
    chip.Update();
    assert(!chip.lifetime && !chip.sequence_time);
}

void TestChipBurst(Fixture& test) {
    test.actor.action = 608;
    test.actor.frame = 10;
    g_CommonCharacterPatterns[858]->frames.resize(2);
    ChirnoObject& source = Hold(test, 858, 0);
    source.duration = 1;
    source.Update();
    assert(source.action_data[0] && source.frame == 1 && source.position.x == 400);
    assert(Count(test, 858, 1) + Count(test, 858, 2) == 16);
    assert(Count(test, 858, 4) == 8 && Count(test, 858, 5) == 1);
    source.duration = 1000;
    source.Update();
    assert(source.channels.alpha == 245 && Count(test, 858, 5) == 1);
}

void TestAura(Fixture& test) {
    test.actor.action = 610;
    test.actor.effect_timer = 1;
    ChirnoObject& aura = Hold(test, 860, 0);
    aura.Update();
    assert(aura.position.y == 170 && aura.channels.alpha == 10);
    assert(Count(test, 860, 2) == 1 && !Count(test, 860, 6));
    test.actor.action = 0;
    test.actor.effect_timer = 0;
    aura.sequence_time = 8;
    aura.Update();
    assert(aura.action_data[0] && Count(test, 860, 6) == 1);
    aura.Update();
    assert(aura.channels.alpha == 10 && aura.sequence_time == 10);
}

void TestBeamAim(Fixture& test) {
    g_CommonCharacterPatterns[863]->frames[0].x = 7;
    g_CommonCharacterPatterns[863]->frames[0].y = 9;
    test.actor.action = 663;
    test.actor.input.horizontal = 1;
    ChirnoObject& beam = Hold(test, 863, 0, -15.5f);
    beam.Update();
    assert(beam.extra_box && beam.position.x == 420 && beam.position.y == 48);
    assert(beam.action_values[1] == 35 && beam.rotation.z == -15);
    beam.parameters[0] = 74.5f;
    test.actor.input.horizontal = -1;
    beam.Update();
    assert(beam.action_values[1] == 70 && beam.rotation.z == 75);
    beam.collision = AttackObject::kClashLost;
    beam.Update();
    assert(!beam.collision_limit && beam.action_data[0] && beam.sequence_time == 2);
}


void TestEllipseOrbit(Fixture& test) {
    ChirnoObject& center = Hold(test, 856, 0);
    center.position.x = 400;
    center.position.y = 200;
    center.scale.x = 2;
    center.scale.y = 0.5f;
    const int sequences[] = {1, 10, 11};
    for (int i = 0; i < 3; ++i) {
        const float args[] = {i ? -85.0f : -6.0f, 20, static_cast<float>(sequences[i])};
        ChirnoObject* child = static_cast<ChirnoObject*>(
            center.SpawnChild(856, 0, 0, -1, 1, args, 3));
        assert(child && child->linked_parent == &center);
        child->duration = 1000;
        child->rotation.z = 10;
        child->action_values[0] = i ? -5.0f : 6.0f;
        child->action_values[1] = 1;
        child->action_values[2] = -2;
        child->Update();
        assert(child->parameters[0] == (i ? -90 : 0));
        assert(Near(child->position.x, i ? 400.0f : 360.0f));
        assert(Near(child->position.y, i ? 210.0f : 200.0f));
        assert(child->layer == (i ? 1 : -1) && child->rotation.z == (i ? 8 : 10));
        assert(child->action_values[1] == (i ? 0.999f : 0.95f));
        assert(child->channels.alpha == 246 && child->sequence_time == 1);

        ChirnoObject& detached = Hold(test, 856, sequences[i]);
        detached.Update();
        assert(!detached.lifetime && !detached.sequence_time);
    }
}
void TestStoryHover(Fixture& test) {
    test.actor.action = 712;
    test.actor.sequence = 2;
    ChirnoObject& high = Hold(test, 900, 0);
    ChirnoObject& low = Hold(test, 900, 14);
    high.Update();
    low.Update();
    assert(high.position.y == 280 && high.action_values[0] == 0.51f);
    assert(low.position.y == 160 && low.action_values[0] == 0.505f);
    test.actor.sequence = 3;
    high.Update();
    low.Update();
    assert(high.action_data[0] && !low.action_data[0]);
    test.actor.sequence = 4;
    high.Update();
    low.Update();
    assert(high.channels.alpha == 245 && low.channels.alpha == 255 && low.action_data[0]);
}

void TestStoryIce(Fixture& test) {
    test.actor.sounds[1] = 81;
    ChirnoObject& first = Hold(test, 910, 5);
    ChirnoObject& second = Hold(test, 900, 6);
    first.Update();
    second.Update();
    assert(first.speed.y == -0.05f && second.speed.y == -0.1f);
    first.position.y = 0;
    second.position.y = 0;
    first.Update();
    assert(!first.lifetime && !played_sound && Count(test, 900, 8) + Count(test, 900, 9) == 2);
    second.Update();
    assert(!second.lifetime && played_sound == 81 && Count(test, 900, 8) + Count(test, 900, 9) == 4);
}

void TestStoryBurst(Fixture& test) {
    const int counts[4][3] = {{3, 1, 0}, {4, 2, 1}, {3, 2, 2}, {3, 3, 3}};
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        ChirnoObject& shot = Hold(test, 910, 6, 45, 1);
        shot.sequence_time = 180;
        shot.hp = 0;
        shot.Update();
        assert(!shot.lifetime && shot.sequence_time == 180 && shot.parameters[1] == 1);
        assert(Count(test, 910, 2) == 1 && Count(test, 910, 15) == 1);
        assert(Count(test, 910, 16) + Count(test, 910, 17) == 8);
        int groups[3] = {0, 0, 0};
        std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
        for (; it != test.pool.Active().end(); ++it) {
            if ((*it)->sequence == 5) {
                const float* args = (*it)->parameters;
                int band = args[1] >= 10 ? 0 : args[1] >= 6.5f ? 1 : 2;
                assert(args[0] >= 30 - 5 * band && args[0] < 60 + 5 * band);
                ++groups[band];
            }
        }
        for (int i = 0; i < 3; ++i) {
            assert(groups[i] == counts[level][i]);
        }
        test.pool.ClearObjects();
    }
}

void TestStoryBreak(Fixture& test) {
    ChirnoObject& shot = Hold(test, 910, 6);
    shot.sequence_time = 180;
    shot.hp = -1;
    shot.Update();
    assert(!shot.lifetime && !Count(test, 910, 5) && !Count(test, 910, 15));
    assert(Count(test, 910, 16) + Count(test, 910, 17) == 4);
#ifndef TH123_MATCH_RETAIL_LAYOUT
    test.pool.ClearObjects();
    g_Difficulty = 4;
    ChirnoObject& invalid = Hold(test, 910, 6);
    invalid.sequence_time = 180;
    invalid.hp = 0;
    invalid.Update();
    assert(!invalid.lifetime && !Count(test, 910, 5) && !Count(test, 910, 15));
    assert(Count(test, 910, 16) + Count(test, 910, 17) == 4);
#endif
}

void TestParticles(Fixture& test) {
    ChirnoObject& emitter = Hold(test, 980, 0, 0, 2);
    emitter.Update();
    assert(Count(test, 980, 1) == 1 && emitter.sequence_time == 1);
    emitter.Update();
    emitter.Update();
    assert(!emitter.lifetime && emitter.sequence_time == 3 && Count(test, 980, 1) == 1);
}

void TestColorEffect(Fixture& test) {
    test.actor.action = 300;
    test.actor.hit_stop = 2;
    ChirnoObject& light = Hold(test, 989, 0, 20, 80, 0, -1);
    light.sequence_time = 119;
    light.channels.blue = 245;
    light.Update();
    assert(light.sequence_time == 119 && light.channels.blue == 245);
    test.actor.hit_stop = 0;
    light.Update();
    assert(light.position.x == 380 && light.position.y == 140 && light.channels.blue == 250);
    light.Update();
    assert(light.sequence == 2 && !light.sequence_time && light.linked_children.size() == 2);
    assert(light.linked_children.front()->sequence == 1 && light.linked_children.back()->sequence == 3);
    assert(light.channels.blue == 255 && light.channels.green == 255 && light.channels.red == 255);
}

void TestHandEffect(Fixture& test) {
    g_CommonCharacterPatterns[990]->frames.resize(8);
    test.actor.action = 696;
    test.actor.frame = 13;
    test.actor.direction = -1;
    ChirnoObject& hand = Hold(test, 990, 0);
    hand.Update();
    assert(hand.direction == -1 && hand.position.x == 380 && hand.position.y == 48);
    test.actor.frame = 14;
    hand.Update();
    assert(hand.frame == 7 && !hand.frame_time && hand.sequence_time == 1);
}

void TestGuard(Fixture& test) {
    test.actor.guard_effect_active = 1;
    test.actor.action = 150;
    ChirnoObject& guard = Hold(test, 998, 0);
    guard.Update();
    assert(guard.position.x == 457 && guard.position.y == 154);
    test.actor.action = 157;
    guard.Update();
    assert(guard.position.y == 120);
    test.actor.action = 158;
    guard.Update();
    assert(guard.position.y == 160 && test.actor.guard_effect_active);
    test.actor.action = 159;
    guard.Update();
    assert(!test.actor.guard_effect_active && guard.sequence == 1 && guard.channels.alpha == 245);
}

void TestDeparture(Fixture& test) {
    ChirnoObject& launch = Hold(test, 999, 0);
    launch.duration = 1;
    launch.Update();
    assert(test.actor.position.x == 100 && launch.sequence == 1);
    assert(launch.speed.x == 15 && launch.speed.y == 15 && launch.gravity.y == 0.2f);
    launch.duration = 1000;
    launch.position.x = 1480;
    launch.Update();
    assert(test.actor.position.x == 1480 && launch.position.x == 1495 && Near(launch.position.y, 74.8f));
    launch.Update();
    assert(!launch.lifetime && test.actor.position.x == 1495);
}

void Run(void (*check)(Fixture&)) {
    Fixture test(kChirno, 18);
    CharacterFrameData point;
    point.effect_x = 20;
    point.effect_y = 12;
    point.unknown_a0[1] = 6;
    point.unknown_a0[2] = 12;
    test.actor.attack_frame = &point;
    test.actor.action = 0;
    test.actor.sequence = 0;
    test.actor.frame = 0;
    test.actor.frame_time = 0;
    test.actor.sequence_time = 0;
    test.actor.direction = 1;
    test.actor.position.x = 400;
    test.actor.position.y = 60;
    test.actor.speed.x = test.actor.speed.y = 0;
    test.actor.hp = 1000;
    std::fill(test.actor.skill_levels, test.actor.skill_levels + Character::kSkillCount, static_cast<char>(0));
    test.actor.action_data[0] = 0;
    test.actor.hit_stop = 0;
    test.actor.effect_timer = 0;
    check(test);
    test.pool.ClearObjects();
    test.actor.attack_frame = 0;
}

} // namespace

int main() {
    Run(TestShot);
    Run(TestShotBounce);
    Run(TestHeavyTrail);
    Run(TestGroundSpray);
    Run(TestCrystal);
    Run(TestHoming);
    Run(TestHandThrow);
    Run(TestInheritedThrow);
    Run(TestSkillCharge);
    Run(TestTrapRange);
    Run(TestTrapDelay);
    Run(TestBeam);
    Run(TestRolling);
    Run(TestCarriedIce);
    Run(TestThrow);
    Run(TestDoubleMotion);
    Run(TestOrb);
    Run(TestFreeze);
    Run(TestCrystalTrail);
    Run(TestLance);
    Run(TestFanStop);
    Run(TestFrozenGround);
    Run(TestMist);
    Run(TestGraze);
    Run(TestSpellCharge);
    Run(TestPillars);
    Run(TestOrbit);
    Run(TestShortOrbit);
    Run(TestBlizzard);
    Run(TestEllipse);
    Run(TestChipStop);
    Run(TestChipBurst);
    Run(TestAura);
    Run(TestBeamAim);
    Run(TestEllipseOrbit);
    Run(TestStoryHover);
    Run(TestStoryIce);
    Run(TestStoryBurst);
    Run(TestStoryBreak);
    Run(TestParticles);
    Run(TestColorEffect);
    Run(TestHandEffect);
    Run(TestGuard);
    Run(TestDeparture);
    return 0;
}
