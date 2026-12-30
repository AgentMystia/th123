#include "object_setup_fixture.h"
#include "battle/battle_manager.h"
#include "fighters/alice.h"
#include "core/math.h"

#include <algorithm>
#include <cmath>
#include <list>

CBattleManagerBase* g_BattleManager;
void CBattleManagerBase::ApplyDamage(AttackObject*, Character*, int, int, short, bool) {
    assert(false);
}

template CHandleManagerEx<AliceObject>::~CHandleManagerEx();
void Alice::Update() { assert(false); }
void Alice::InitializeAction() { assert(false); }
void Alice::HandleInput() { assert(false); }
void Alice::CpuInput() { assert(false); }
void Alice::StoryInput() { assert(false); }
bool Alice::HandleCustomEvent(int) { assert(false); return false; }

namespace {

typedef ObjectFixture<Alice, AliceObject> Fixture;

// The pool runs the real action initializer. Hold the first frame until a
// check explicitly selects a transition or advances the animation.
AliceObject& Hold(Fixture& test, short action, int sequence, float angle = 0,
                   float speed = 4, float extra = 0, char direction = 1) {
    float args[] = {angle, speed, static_cast<float>(sequence), extra};
    AliceObject& object = CreateAtTestPoint<AliceObject>(test.actor, action, args, direction);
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

class Effects : public IEffectManager {
public:
    Effects() : count(0) {}
    virtual void Load(const char*, unsigned int) { assert(false); }
    virtual void Clear() { assert(false); }
    virtual EffectObjectBase* Create(short id, float x, float y, char direction, char layer,
                                     AnimationObject* owner) {
        assert(id == 1 && x == 100 && y == 7 && layer == 1 && owner);
        assert(direction == 1);
        ++count;
        return 0;
    }
    virtual void ClearObjects() { assert(false); }
    virtual void Update() { assert(false); }
    virtual void Draw(char) { assert(false); }
    virtual void Reserved() { assert(false); }
    virtual void Detach(AnimationObject*) {}
    int count;
} effects;

AliceObject& FinishDoll(Fixture& test, float x) {
    AliceObject& doll = Hold(test, 805, 4);
    doll.position.x = x;
    doll.duration = 1;
    doll.Update();
    return doll;
}

void TestPlacement(Fixture& test) {
    for (int skill = 3; skill <= 11; skill += 8) {
        for (int level = 0; level <= 4; ++level) {
            test.actor.skill_levels[skill] = static_cast<char>(level);
            test.actor.doll_counts[Alice::kPlaced] = 0;
            const int limit = level == 4 ? 4 : level >= 2 ? 3 : 2;
            for (int i = 0; i < limit; ++i) {
                AliceObject& doll = FinishDoll(test, 100.0f + i * 20);
                assert(doll.sequence == 8 && doll.doll_slot == i);
                assert(doll.lifetime && !doll.sequence_time && test.actor.doll_counts[Alice::kPlaced] == i + 1);
                assert(test.actor.doll_x[i] == doll.position.x && test.actor.doll_y[i] == doll.position.y);
                doll.position.y += 20;
                doll.Update();
                assert(test.actor.doll_y[i] == 80);
            }
            AliceObject& extra = FinishDoll(test, 900);
            assert(extra.sequence == 5 && test.actor.doll_counts[Alice::kPlaced] == limit);
            assert(test.actor.doll_x[limit - 1] == 100 + (limit - 1) * 20);
            test.pool.ClearObjects();
        }
        test.actor.skill_levels[skill] = 0;
    }
}

void TestRecall(Fixture& test) {
    const int actions[] = {560, 609, 659, 566, 569};
    for (int i = 0; i < 5; ++i) {
        test.actor.action = 0;
        test.actor.sequence = 0;
        test.actor.release_doll = false;
        AliceObject& doll = FinishDoll(test, i == 3 ? 600.0f : 100.0f);
        test.actor.action = static_cast<short>(actions[i]);
        doll.Update();
        assert(doll.sequence == 8 && test.actor.doll_counts[Alice::kPlaced] == 1);
        test.actor.sequence = 1;
        test.actor.release_doll = true;
        doll.Update();
        assert(!test.actor.doll_counts[Alice::kPlaced] && !doll.sequence_time && doll.lifetime);
        if (!i) {
            assert(doll.action == 825 && doll.sequence == 1);
        } else if (i < 3) {
            assert(doll.action == 859 && doll.sequence == 1 && doll.collision_limit == 1 && !doll.action_data[0]);
        } else {
            assert(doll.action == 834 && doll.sequence == 7 && doll.direction == (i == 3 ? -1 : 1));
        }
        test.pool.ClearObjects();
    }
}

void TestAdvanceFlag(Fixture& test) {
    AliceObject& first = FinishDoll(test, 100);
    AliceObject& second = FinishDoll(test, 300);
    test.actor.advance_doll[1] = true;
    first.Update();
    assert(first.sequence == 8 && test.actor.advance_doll[1]);
    second.Update();
    assert(second.sequence == 9 && !test.actor.advance_doll[1]);
    assert(test.actor.doll_counts[Alice::kPlaced] == 2);
    second.SetSequence(10);
    second.sequence_time = 60;
    second.Update();
    assert(second.sequence == 5 && !second.sequence_time);
    second.position.x = test.actor.position.x;
    second.position.y = test.actor.position.y + 100;
    second.Update();
    assert(!second.lifetime);
}

#ifndef TH123_MATCH_RETAIL_LAYOUT
void CheckInvalidSlot(Fixture& test) {
    AliceObject& invalid = Hold(test, 805, 8);
    assert(invalid.doll_slot == -1);
    invalid.Update();
    assert(!invalid.lifetime && !test.actor.doll_counts[Alice::kPlaced]);
    AliceObject& past_end = Hold(test, 805, 8);
    past_end.doll_slot = 4;
    past_end.Update();
    assert(!past_end.lifetime && !test.actor.doll_counts[Alice::kPlaced]);
    test.actor.doll_counts[Alice::kPlaced] = -1;
    AliceObject& negative = FinishDoll(test, 0);
    assert(negative.sequence == 5 && test.actor.doll_counts[Alice::kPlaced] == -1);
}
#endif

void TestPlacementBounds(Fixture& test) {
    AliceObject& doll = FinishDoll(test, 100);
    doll.hp = -601;
    doll.Update();
    assert(doll.sequence == 6 && doll.lifetime);
#ifndef TH123_MATCH_RETAIL_LAYOUT
    test.actor.doll_counts[Alice::kPlaced] = 0;
    CheckInvalidSlot(test);
#endif
}

void TestImpact(Fixture& test) {
    test.actor.sounds[6] = 76;
    AliceObject& falling = Hold(test, 815, 0);
    falling.position.y = 6;
    falling.speed.y = -6;
    falling.speed.x = 10;
    falling.Update();
    assert(falling.position.y == 0 && falling.sequence == 1 && falling.render_mode == kGrayscale);
    assert(falling.speed.x == 2 && falling.speed.y == 6 && played_sound == 76);
    assert(Count(test, 815, 2) == 1 && Count(test, 815, 3) == 1 && Count(test, 815, 4) == 1);
    AliceObject& damaged = Hold(test, 815, 0);
    damaged.hp = -1;
    damaged.speed.x = 10;
    damaged.speed.y = 4;
    damaged.Update();
    assert(damaged.sequence == 1 && damaged.speed.x == -2 && damaged.speed.y == -4);
}

void TestBurstColor(Fixture& test) {
    AliceObject& ring = Hold(test, 815, 3);
    ring.channels.blue = 10;
    ring.channels.green = 20;
    ring.channels.alpha = 40;
    ring.Update();
    assert(ring.channels.blue == 10 && ring.channels.green == 20);
    ring.Update();
    assert(ring.channels.blue == 246 && !ring.channels.green && ring.channels.alpha == 40);
    ring.Update();
    assert(!ring.channels.green && !ring.channels.blue && ring.channels.alpha == 20);
    AliceObject& flash = Hold(test, 816, 4);
    flash.channels.blue = 29;
    flash.channels.alpha = 25;
    flash.Update();
    assert(!flash.channels.alpha && !flash.channels.blue && !flash.channels.green && flash.lifetime);
    flash.Update();
    assert(!flash.lifetime);
}

void TestDollRelease(Fixture& test) {
    Alice& actor = test.actor;
    actor.doll_counts[Alice::kStored] = 3;
    actor.orbit_angle = 0;
    actor.action = 565;
    actor.release_doll = true;
    AliceObject& one = Hold(test, 830, 1);
    AliceObject& two = Hold(test, 830, 2);
    AliceObject& three = Hold(test, 830, 3);
    one.Update();
    assert(one.action == 830 && one.action_values[0] == 20 && one.action_values[1] == 18.5f);
    assert(Near(one.position.x, 390) && one.layer == -1 && actor.release_doll);
    three.Update();
    assert(three.action == 831 && !three.sequence && !three.sequence_time);
    assert(actor.doll_counts[Alice::kStored] == 2 && !actor.release_doll);
    two.Update();
    assert(two.action == 830 && two.layer == 1);
    actor.action = 569;
    actor.release_doll = true;
    one.Update();
    assert(one.action == 834 && !one.sequence && actor.release_doll);
    two.Update();
    assert(two.action == 834 && !two.sequence && actor.release_doll);
    assert(!actor.doll_counts[Alice::kStored]);
}

void TestBeamDuration(Fixture& test) {
    test.actor.action = 565;
    for (int level = 1; level <= 4; ++level) {
        test.actor.skill_levels[7] = static_cast<char>(level);
        AliceObject& doll = Hold(test, 831, 1);
        doll.Update();
        assert(doll.position.x == 450 && doll.position.y == 175);
        assert(Count(test, 831, 5) == level && Count(test, 831, 6) == level);
        doll.sequence_time = 9 + 5 * level;
        doll.Update();
        assert(doll.sequence == 1);
        doll.action_values[0] = doll.action_values[1] = doll.action_values[2] = 9;
        doll.Update();
        assert(doll.sequence == 2 && !doll.sequence_time);
        assert(!doll.action_values[0] && !doll.action_values[1] && !doll.action_values[2]);
    }
    test.actor.action = 566;
    test.actor.orbit_angle = 0;
    AliceObject& orbit = Hold(test, 834, 1);
    orbit.sequence_time = 50;
    orbit.parameters[2] = 0;
    orbit.Update();
    assert(orbit.sequence == 1 && orbit.position.x == 495 && orbit.position.y == 160);
    test.actor.sequence = 3;
    orbit.Update();
    assert(orbit.sequence == 2);
}

void TestBeamContact(Fixture& test) {
    test.actor.action = 567;
    AliceObject& beam = Hold(test, 831, 6);
    beam.scale.y = 0.65f;
    beam.Update();
    assert(beam.action_data[0] == 1 && beam.collision_limit == 10 && !beam.sequence_time);
    beam.collision = AttackObject::kBlocked;
    beam.Update();
    beam.Update();
    assert(beam.collision == AttackObject::kBlocked && beam.action_data[1] == 2);
    beam.Update();
    assert(!beam.action_data[1] && beam.collision == AttackObject::kNoContact);
    test.actor.action = 0;
    beam.Update();
    assert(beam.action_data[0] == 2 && !beam.collision_limit && Near(beam.scale.y, 0.595f));
    beam.scale.y = 0.01f;
    beam.Update();
    assert(!beam.lifetime);
}

void TestDollVisits(Fixture& test) {
    for (int phase = 0; phase < 2; ++phase) {
        AliceObject& first = FinishDoll(test, 100);
        AliceObject& second = FinishDoll(test, 200);
        AliceObject& path = Hold(test, 827, phase ? 5 : 0, 0, 0);
        const int radius = phase ? 15 : 35;
        path.position.x = 200.0f + radius + 1;
        path.position.y = second.position.y;
        path.Update();
        assert(test.actor.doll_counts[Alice::kPlaced] == 2);
        path.position.x -= 1;
        path.Update();
        assert(test.actor.doll_counts[Alice::kPlaced] == 1);
        assert(test.actor.advance_doll[1] && !test.actor.advance_doll[0]);
        assert(path.position.x == 200 && path.collision_limit == 1);
        assert(Near(std::fabs(path.parameters[0]), 180));
        second.Update();
        assert(second.sequence == 9 && !test.actor.advance_doll[1]);
        path.position.x = 100;
        path.Update();
        assert(!test.actor.doll_counts[Alice::kPlaced] && test.actor.advance_doll[0]);
        assert(Near(path.parameters[0], -Atan2(test.actor.position.y + 100 - first.position.y, 300.0f)));
        first.Update();
        assert(first.sequence == 9 && !test.actor.advance_doll[0]);
        assert(Count(test, 827, 2) == 2);
        test.pool.ClearObjects();
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    test.actor.doll_counts[Alice::kPlaced] = 5;
    AliceObject& invalid = Hold(test, 827, 5, 0, 1);
    invalid.Update();
    assert(invalid.sequence_time == 1 && test.actor.doll_counts[Alice::kPlaced] == 5);
#endif
}

void TestCircleThrust(Fixture& test) {
    test.actor.action = 301;
    AliceObject& doll = Hold(test, 849, 1, 0, 0, 0, -1);
    doll.Update();
    assert(doll.speed.x == 27 && doll.speed.y == 4.5f);
    assert(doll.position.x == 343 && doll.position.y == 164.5f);
    doll.collision = AttackObject::kBlocked;
    doll.Update();
    assert(test.actor.collision == AttackObject::kBlocked);
    test.actor.action = 0;
    doll.Update();
    assert(doll.sequence == 3 && !doll.action_values[0] && doll.action_values[1] == 8.5f);
    test.actor.action = 308;
    AliceObject& up = Hold(test, 849, 18);
    up.Update();
    assert(up.parameters[0] == 45 && up.parameters[1] == 27);
    assert(up.position.x == 425 && up.position.y == 155);
    up.sequence_time = 26;
    up.Update();
    assert(up.sequence == 3 && !up.action_values[0] && !up.action_values[1]);
    test.actor.action = 309;
    AliceObject& down = Hold(test, 849, 25);
    down.Update();
    assert(down.parameters[0] == -45 && down.parameters[1] == 27);
    assert(down.position.x == 430 && down.position.y == 180 && Count(test, 849, 13) == 2);
    down.sequence_time = 18;
    down.Update();
    assert(down.sequence == 3 && !down.collision_limit);
}

void TestCircleOrbit(Fixture& test) {
    test.actor.action = 418;
    for (int i = 0; i < 2; ++i) {
        AliceObject& doll = Hold(test, 849, i ? 23 : 21);
        doll.Update();
        assert(Count(test, 849, 22) == i + 1);
        doll.sequence_time = 17;
        doll.Update();
        assert(doll.collision_limit == 1 && doll.collision == AttackObject::kNoContact);
        doll.collision = AttackObject::kHitContact;
        doll.Update();
        assert(doll.position.x == 700 && Near(doll.position.y, 110));
        assert(doll.layer == (i ? -1 : 1) && test.actor.collision == AttackObject::kHitContact);
        doll.Update();
        assert(!doll.collision_limit);
        doll.sequence_time = 35;
        doll.Update();
        assert(!doll.lifetime);
    }
}

void TestSpellImpact(Fixture& test) {
    for (int i = 0; i < 2; ++i) {
        short action = i ? 853 : 850;
        AliceObject& bomb = Hold(test, action, 0);
        test.actor.time_stop = 3;
        bomb.speed.y = 2;
        bomb.Update();
        assert(bomb.ignore_time_stop == (i ? 0 : 1));
        assert(bomb.speed.y == (i ? 0 : 1));
        test.actor.time_stop = 0;
        bomb.position.y = 6;
        bomb.speed.y = -6;
        bomb.speed.x = 10;
        bomb.Update();
        assert(!bomb.ignore_time_stop && bomb.render_mode == kGrayscale);
        assert(bomb.position.y == 0 && bomb.sequence == 1 && !bomb.sequence_time);
        assert(bomb.speed.x == 2 && bomb.speed.y == (i ? 17.5f : 3.0f));
        assert(Count(test, action, 2) == 1 && Count(test, action, 3) == 1 && Count(test, action, 4) == 1);
        assert(Count(test, action, 5) == (i ? 12 : 8));
        AliceObject& spark = Hold(test, action, 5, 0, 4);
        spark.channels.alpha = 10;
        spark.Update();
        assert(spark.channels.alpha == (i ? 10 : 5) && spark.parameters[1] == 2.5f);
        spark.parameters[1] = 1.5f;
        spark.Update();
        assert(spark.channels.alpha == (i ? 5 : 0) && spark.parameters[1] == 0.5f);
        test.pool.ClearObjects();
    }
}

void TestAnchor(Fixture& test) {
    AliceObject& moving = Hold(test, 851, 0);
    moving.action_values[2] = 2;
    float x = moving.position.x;
    moving.Update();
    assert(moving.action_values[0] == x + 2 && moving.action_values[2] == 1);
    assert(moving.sequence == 1 && moving.layer == 1 && moving.collision_limit == 1);
    moving.duration = 1000;
    moving.Update();
    assert(moving.action_values[3] == 3 && Count(test, 851, 5) == 1);
    moving.collision = AttackObject::kBlocked;
    moving.action_data[2] = 29;
    moving.Update();
    assert(moving.collision == AttackObject::kNoContact && !moving.action_data[2]);
    moving.sequence_time = 120;
    moving.Update();
    assert(moving.sequence == 2 && moving.layer == -1 && !moving.collision_limit);
    for (int i = 0; i < 3; ++i) {
        const float degrees[] = {359, 359.5f, 360};
        AliceObject& ring = Hold(test, 854, 0, 0, 0, degrees[i]);
        ring.action_values[2] = 3;
        ring.Update();
        assert(ring.action_data[3] == (i ? -4 : 4) && ring.action_data[4] == 3);
        assert(ring.sequence == 1 && ring.action_values[2] == 2);
        ring.Update();
        assert(test.pool.Active().back()->sequence == (i == 2 ? 6 : 5));
    }
}

void TestSpellBeams(Fixture& test) {
    for (int i = 0; i < 2; ++i) {
        const short action = i ? 855 : 852;
        test.actor.action = i ? 605 : 602;
        test.actor.sequence = 1;
        test.actor.orbit_angle = 0;
        AliceObject& doll = Hold(test, action, 1);
        doll.Update();
        assert(doll.position.x == (i ? 495 : 450) && doll.position.y == (i ? 160 : 175));
        assert(Count(test, action, 5) == 1 && Count(test, action, 6) == 1);
        AliceObject& beam = Hold(test, action, 6);
        beam.scale.y = i ? 0.45f : 0.9f;
        beam.Update();
        assert(beam.collision_limit == (i ? 10 : 20));
        assert(beam.scale.y == (i ? 0.5f : 1.0f) && beam.action_data[0] == 1);
        test.actor.sequence = 3;
        beam.Update();
        assert(beam.action_data[0] == (i ? 1 : 2));
        assert(beam.collision_limit == (i ? 10 : 0));
        test.actor.action = 0;
        beam.Update();
        assert(!beam.collision_limit && beam.action_data[0] == 2);
        test.pool.ClearObjects();
    }
}

void TestSpokeTiming(Fixture& test) {
    AliceObject& wheel = Hold(test, 857, 1, 0, 0, 15);
    for (int i = 0; i < 4; ++i) {
        wheel.sequence_time = 10 * (i + 1);
        wheel.Update();
        assert(Count(test, 857, 3) == 1 && Count(test, 857, 2) == i + 1);
        assert(test.pool.Active().back()->parameters[0] == 15 - i * 90);
    }
    AliceObject& spoke = *static_cast<AliceObject*>(test.pool.Active().back());
    spoke.duration = 1000;
    spoke.scale.y = 0.99f;
    spoke.Update();
    assert(spoke.action_data[0] == 1 && spoke.collision_limit == 1);
    wheel.action_data[0] = 90;
    spoke.action_data[1] = 4;
    spoke.collision = AttackObject::kBlocked;
    spoke.Update();
    assert(wheel.action_data[0] == 95 && !spoke.collision && !spoke.action_data[1]);
    wheel.Update();
    assert(wheel.sequence == 8 && !wheel.action_values[0]);
    spoke.Update();
    assert(spoke.action_data[0] == 2 && !spoke.collision_limit);
    wheel.sequence_time = 30;
    wheel.Update();
    assert(wheel.sequence == 6);
}

void TestAttachedThread(Fixture& test) {
    test.actor.action = 659;
    test.actor.sequence = 1;
    AliceObject& doll = Hold(test, 859, 1);
    doll.duration = 1;
    doll.Update();
    assert(doll.sequence == 2 && Count(test, 859, 5) == 1);
    AliceObject& halo = *static_cast<AliceObject*>(test.pool.Active().back());
    assert(halo.linked_parent == &doll && halo.layer == -1);
    doll.position.x = 220;
    halo.Update();
    assert(halo.position.x == 220 && !halo.action_data[0]);
    doll.duration = 1000;
    doll.collision = AttackObject::kBlocked;
    doll.action_data[0] = 4;
    doll.Update();
    assert(!doll.collision && doll.collision_limit == 1 && !doll.action_data[0]);
    assert(Count(test, 859, 6) == 1);
    AliceObject& spark = *static_cast<AliceObject*>(test.pool.Active().back());
    assert(spark.parameters[0] >= 0 && spark.parameters[0] < 360);
    float speed = spark.parameters[1];
    assert(speed >= 5 && speed < 20);
    spark.Update();
    assert(spark.channels.alpha == 249 && Near(spark.parameters[1], speed * 0.95f));
    test.actor.sequence = 2;
    doll.Update();
    assert(doll.sequence == 3);
    halo.Update();
    assert(halo.action_data[0] == 1 && halo.channels.alpha == 255);
    halo.Update();
    assert(halo.channels.alpha == 249 && halo.channels.blue == 249 && halo.channels.green == 249);
}

void TestThreadBox(Fixture& test) {
    test.actor.action = 609;
    test.actor.sequence = 1;
    AliceObject& doll = Hold(test, 859, 2);
    float args[] = {0, 0, 4};
    AliceObject& line = *static_cast<AliceObject*>(test.actor.objects->Create(
        &doll, &test.actor, 859, 100, 60, 1, 1, args, 3));
    line.scale.x = 0.75f;
    line.rotation.z = -30.5f;
    line.Update();
    assert(line.lifetime == 1 && line.extra_box && line.extra_box->angle == -30);
    assert(line.extra_box->box.x2 == 192 && line.extra_box->box.y1 == -40 && line.extra_box->box.y2 == 40);
    assert(line.position.x == 400 && line.position.y == 160);
    doll.SetSequence(6);
    line.Update();
    assert(!line.lifetime);
}

void TestSpellRetreat(Fixture& test) {
    test.actor.action = 545;
    test.actor.collision = AttackObject::kNoContact;
    AliceObject& doll = Hold(test, 860, 0);
    doll.duration = 1;
    doll.Update();
    assert(doll.sequence == 1 && doll.speed.x == 25 && doll.position.x == 98);
    assert(Count(test, 860, 4) == 1 && Count(test, 860, 5) == 1);
    doll.collision = AttackObject::kBlocked;
    doll.speed.x = 1;
    doll.Update();
    assert(doll.sequence == 2 && doll.speed.x == -0.5f && !doll.collision_limit);
    assert(test.actor.collision == AttackObject::kNoContact);
}

void TestRunnerOffset(Fixture& test) {
    g_EffectManager = &effects;
    AliceObject& doll = Hold(test, 861, 9);
    doll.hp = 1;
    doll.action_values[2] = 7;
    doll.position.y = 10;
    doll.speed.y = -3;
    doll.Update();
    assert(doll.sequence == 10 && doll.position.y == 7 && !doll.speed.y);
    test.actor.position.x = doll.position.x + 200;
    doll.action_data[1] = 2;
    doll.Update();
    assert(doll.sequence == 7 && doll.speed.y == 15 && doll.speed.x == 4);
    doll.speed.y = 0;
    doll.Update();
    assert(doll.sequence == 10 && doll.position.y == 7);
    test.actor.position.y = 7;
    doll.action_data[1] = 1;
    float speed = doll.action_values[0];
    doll.Update();
    assert(doll.sequence == 8 && doll.speed.y == 8 && Near(doll.speed.x, speed + 3));
    assert(effects.count == 1);
    g_EffectManager = 0;
    doll.speed.y = 0;
    doll.Update();
    assert(doll.sequence == 6 && !doll.shadow && doll.render_mode == kGrayscale);
    assert(Count(test, 861, 2) == 1 && Count(test, 861, 3) == 1 && Count(test, 861, 4) == 1);
    AliceObject& broken = Hold(test, 861, 1);
    broken.hp = -1;
    broken.Update();
    assert(broken.sequence == 6 && !broken.speed.x && broken.speed.y == 7.5f);
    assert(Count(test, 861, 2) == 1);
}

void PrepareControl(Fixture& test) {
    test.actor.action = 608;
    test.actor.sequence = 1;
    test.actor.input = CharacterInput();
}

void TestControlInput(Fixture& test) {
    PrepareControl(test);
    AliceObject& doll = Hold(test, 858, 0);
    doll.position.x = 21;
    doll.position.y = 1;
    doll.speed.x = 0;
    test.actor.input.horizontal = -1;
    test.actor.input.vertical = 1;
    test.actor.input.buttons[0] = 4;
    doll.Update();
    assert(!doll.sequence && doll.direction == -1 && doll.speed.x == 2 && doll.speed.y == -2);
    assert(doll.position.x == 20 && doll.position.y == 0);
    test.actor.input.buttons[0] = 3;
    test.actor.input.vertical = -1;
    doll.Update();
    assert(doll.sequence == 9 && !doll.speed.x && !doll.speed.y && doll.collision_limit == 4);
    assert(doll.action_values[4] == 1);
    doll.duration = 1;
    doll.Update();
    assert(doll.sequence == 10 && doll.speed.x == 15 && doll.speed.y == 15);
    test.actor.input.buttons[0] = 0;
    doll.Update();
    assert(Count(test, 858, 23) == 1);
    doll.sequence_time = 45;
    doll.Update();
    assert(!doll.sequence && doll.direction == -1);
    test.actor.input = CharacterInput();
    test.actor.input.buttons[0] = 1;
    doll.Update();
    assert(doll.sequence == 2 && doll.collision_limit == 1);
    doll.Update();
    assert(doll.speed.x == 27 && doll.speed.y == 1.5f);
}

void TestControlChain(Fixture& test) {
    PrepareControl(test);
    AliceObject& doll = Hold(test, 858, 4);
    doll.collision = AttackObject::kBlocked;
    doll.action_data[3] = 2;
    test.actor.input.vertical = 1;
    test.actor.input.buttons[0] = 1;
    doll.Update();
    assert(doll.sequence == 4 && doll.action_data[3] == 2);
    doll.action_data[3] = 1;
    doll.Update();
    assert(doll.sequence == 6 && doll.action_data[3] == 2);
    doll.sequence_time = 9;
    doll.Update();
    assert(doll.sequence == 7 && doll.parameters[0] == 45 && doll.parameters[1] == 35);
    assert(Count(test, 858, 22) == 1 && !doll.collision && doll.collision_limit == 1);
    doll.collision = AttackObject::kBlocked;
    test.actor.input.buttons[1] = 1;
    doll.Update();
    assert(doll.sequence == 11 && !doll.collision_limit);
    test.actor.action = 50;
    doll.Update();
    assert(doll.sequence == 15 && !doll.speed.x && !doll.speed.y && !Count(test, 858, 37));
    AliceObject& canceled = Hold(test, 858, 11);
    test.actor.action = 0;
    canceled.Update();
    assert(canceled.sequence == 15 && canceled.speed.x == -10 && canceled.speed.y == 12);
    assert(Count(test, 858, 37) == 1 && Count(test, 858, 36) == 1 && Count(test, 858, 35) == 1);
}

void TestControlVolley(Fixture& test) {
    PrepareControl(test);
    AliceObject& doll = Hold(test, 858, 12);
    test.actor.input.horizontal = 1;
    test.actor.input.vertical = -1;
    for (int i = 0; i < 21; ++i) {
        doll.Update();
    }
    assert(doll.action_data[0] == 10 && doll.speed.x == 4 && doll.speed.y == 4);
    assert(Count(test, 858, 26) == 10 && Count(test, 800, 7) == 10);
    test.actor.input.buttons[2] = 2;
    doll.Update();
    assert(doll.sequence == 13 && !doll.collision_limit);
    doll.SetSequence(14);
    doll.Update();
    assert(Count(test, 858, 33) == 1 && Count(test, 858, 34) == 1);
    AliceObject* beam = 0;
    AliceObject* origin = 0;
    std::list<CharacterObject*>& pool = test.pool.Active();
    for (std::list<CharacterObject*>::iterator i = pool.begin(); i != pool.end(); ++i) {
        if ((*i)->sequence == 33) {
            origin = static_cast<AliceObject*>(*i);
        }
        if ((*i)->sequence == 34) {
            beam = static_cast<AliceObject*>(*i);
        }
    }
    assert(origin && beam && origin->linked_parent == &doll && beam->linked_parent == origin);
    origin->sequence_time = 2;
    origin->Update();
    assert(Near(origin->scale.x, 1.4f) && origin->position.x == doll.position.x + 60);
    beam->scale.y = 0.7f;
    beam->Update();
    assert(beam->collision_limit == 10 && beam->scale.y == 0.75f);
    origin->sequence_time = 45;
    origin->Update();
    beam->Update();
    assert(origin->action_data[0] == 1 && beam->action_data[0] == 2 && !beam->collision_limit);
}
void TestStoryVolley(Fixture& test) {
    const int intervals[] = {150, 120, 100, 80};
    const int rounds[] = {0, 1, 2, 2};
    const int shots[] = {4, 4, 5, 6};
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        AliceObject& sentry = Hold(test, 900, 2);
        sentry.duration = 1;
        sentry.Update();
        assert(sentry.sequence == 3 && sentry.action_values[1] >= 0 && sentry.action_values[1] < 7);
        sentry.duration = 1000;
        for (int j = 0; j < 7; ++j) {
            sentry.sequence_time = j * 4;
            sentry.Update();
        }
        assert(sentry.action_data[3] == shots[i]);
        assert(Count(test, 901, static_cast<int>(sentry.action_values[1])) == shots[i]);
        assert(test.pool.Active().size() == 1 + shots[i] * 3);
        sentry.sequence_time = intervals[i] - 1;
        sentry.Update();
        assert(sentry.sequence == 3);
        sentry.Update();
        assert(sentry.sequence == (i ? 2 : 5));
        if (i) {
            assert(sentry.action_data[4] == 1 && !sentry.action_data[3]);
            sentry.SetSequence(3);
            sentry.action_data[4] = static_cast<short>(rounds[i]);
            sentry.action_data[3] = static_cast<short>(shots[i]);
            sentry.sequence_time = intervals[i];
            sentry.Update();
            assert(sentry.sequence == (i == 1 ? 5 : 4));
        }
        test.pool.ClearObjects();
    }
    AliceObject& equal = Hold(test, 900, 1);
    equal.position.x = test.actor.position.x;
    equal.Update();
    assert(equal.sequence == 2 && equal.direction == -1);
}

void TestStoryContact(Fixture& test) {
    AliceObject& shot = Hold(test, 901, 3, 0, 15);
    shot.sequence_time = 19;
    shot.Update();
    assert(shot.position.x == 115 && shot.sequence_time == 20);
    shot.Update();
    assert(shot.position.x == 115);
    AliceObject& rush = Hold(test, 900, 4);
    rush.position.x = test.actor.position.x + 75;
    rush.position.y = test.actor.position.y + 100;
    rush.Update();
    assert(rush.sequence == 5 && Count(test, 902, 2) == 1 && Count(test, 902, 6) == 1);
    AliceObject& falling = Hold(test, 902, 0);
    falling.speed.x = 10;
    falling.speed.y = -2;
    falling.hp = -1;
    falling.Update();
    assert(falling.sequence == 1 && falling.position.y == 0 && falling.speed.x == 2 && falling.speed.y == 2);
    assert(Count(test, 815, 2) == 1);
    AliceObject& contact = Hold(test, 902, 0);
    contact.collision = AttackObject::kArmoredHit;
    contact.Update();
    assert(contact.sequence == 6 && contact.action_values[0] == 300 && contact.action_values[1] == 0);
    contact.Update();
    assert(contact.channels.alpha == 247 && contact.channels.blue == 247);
}

void TestWaveClock(Fixture& test) {
    const int counts[] = {8, 12, 15, 18};
    const float speeds[] = {18.5f, 18.5f, 28.5f, 38.5f};
    const int pauses[] = {209, 179, 149, 119};
    const int windups[] = {60, 60, 45, 30};
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        test.actor.wave_doll_count = 0;
        AliceObject& leader = Hold(test, 910, 9);
        assert(Count(test, 910, 0) == counts[i] && test.actor.wave_doll_count == counts[i]);
        leader.action_data[1] = 89;
        leader.Update();
        assert(leader.action_data[0] == 1 && leader.action_data[1] == 29);
        leader.action_data[1] = 1;
        leader.Update();
        assert(leader.action_data[0] == 2 && leader.action_data[1] == 29 && leader.parameters[1] == speeds[i]);
        leader.action_data[1] = 1;
        leader.parameters[1] = 10;
        leader.Update();
        assert(leader.action_data[0] == 3 && leader.action_data[1] == pauses[i] && leader.parameters[1] == 8.5f);
        leader.action_data[1] = 1;
        leader.Update();
        assert(leader.action_data[0] == 1 && leader.action_data[1] == windups[i]);
        assert(!leader.speed.x && !leader.speed.y);
        test.pool.ClearObjects();
    }
}

void TestWaveDoll(Fixture& test) {
    test.actor.wave_doll_count = 0;
    AliceObject& leader = Hold(test, 910, 9);
    AliceObject& orbit = *static_cast<AliceObject*>(test.pool.Active().back());
    assert(orbit.linked_parent == &leader && !orbit.sequence);
    orbit.duration = 1000;
    orbit.sequence_time = 60;
    orbit.Update();
    assert(orbit.sequence == 4 && orbit.layer == 1 && !orbit.rotation.z);
    leader.action_data[0] = 1;
    orbit.Update();
    assert(orbit.sequence == 2);
    leader.parameters[0] = 25;
    leader.action_data[1] = 2;
    orbit.Update();
    assert(orbit.sequence == 3 && orbit.rotation.z == 25 && orbit.collision_limit == 1);
    assert(Count(test, 910, 7) == 1);
    orbit.hp = -1;
    orbit.Update();
    assert(orbit.sequence == 5 && test.actor.wave_doll_count == 7);
    orbit.Update();
    assert(test.actor.wave_doll_count == 7);
}

void TestStorySpiral(Fixture& test) {
    const int delays[] = {300, 240, 180, 180};
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        AliceObject& doll = Hold(test, 920, 1, 0, 60, 4);
        doll.sequence_time = delays[i] - 127;
        doll.Update();
        assert(doll.render_mode == kColor && !doll.mode_color.red && doll.parameters[1] == 64);
        doll.sequence_time = delays[i] - 1;
        doll.Update();
        assert(doll.mode_color.blue == 252 && doll.mode_color.green == 252);
        doll.Update();
        assert(doll.sequence == 3 && doll.render_mode == kGrayscale);
        assert(Count(test, 920, 4) == 1 && Count(test, 920, 5) == 1);
        doll.channels.alpha = 10;
        doll.Update();
        assert(doll.lifetime == 1 && doll.channels.alpha == 246);
        AliceObject& ring = Hold(test, 920, 4, 0, 0.1f);
        ring.sequence_time = 15 * (i + 1);
        ring.Update();
        assert(!ring.action_data[0] && ring.collision_limit == 1);
        ring.Update();
        assert(ring.action_data[0] == 1 && !ring.collision_limit);
        test.pool.ClearObjects();
    }
}

AliceObject& Child(Fixture& test, int action, int sequence) {
    std::list<CharacterObject*>& pool = test.pool.Active();
    for (std::list<CharacterObject*>::iterator i = pool.begin(); i != pool.end(); ++i) {
        if ((*i)->action == action && (*i)->sequence == sequence) {
            return *static_cast<AliceObject*>(*i);
        }
    }
    assert(false);
    return *static_cast<AliceObject*>(pool.front());
}

void TestStoryOrbit(Fixture& test) {
    AliceObject& doll = Hold(test, 930, 0);
    doll.rotation.z = 350;
    doll.Update();
    assert(doll.rotation.z == 10 && Near(doll.position.x, 114.1f));
    doll.sequence_time = 30;
    doll.Update();
    assert(doll.sequence == 1);
    doll.rotation.z = 350;
    doll.duration = 1000;
    doll.Update();
    assert(doll.rotation.z == 360);
    doll.SetSequence(3);
    doll.scale.x = 4;
    doll.Update();
    assert(doll.sequence == 4 && doll.scale.x == 1 && doll.scale.y == 1);
    doll.sequence_time = 90;
    doll.Update();
    assert(doll.sequence == 5 && doll.action_values[0] == doll.position.x && doll.action_values[1] == 60);
    doll.duration = 1000;
    doll.parameters[0] = 360;
    doll.Update();
    assert(doll.parameters[0] == 1 && Near(doll.action_values[1], 64.8f));
    test.actor.action_data[0] = 1;
    doll.Update();
    assert(doll.sequence == 6 && doll.direction == 1);
    doll.action_values[0] = 140;
    doll.action_values[1] = 100;
    doll.duration = 1000;
    doll.Update();
    assert(doll.action_values[0] == 150 && Near(doll.action_values[1], 109.8f));
    assert(test.pool.Active().size() == 2 && test.pool.Active().back()->action == 933);
    doll.SetSequence(5);
    test.actor.action_data[0] = 2;
    doll.Update();
    assert(doll.sequence == 9);
    test.actor.action = Character::kFirstHit;
    doll.Update();
    assert(!doll.lifetime && Count(test, 930, 16) == 12);
}

void TestStoryBeam(Fixture& test) {
    const int delays[] = {40, 80, 120, 180};
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        AliceObject& doll = Hold(test, 930, 6);
        doll.sequence_time = 60;
        doll.Update();
        assert(doll.sequence == 7 && !doll.action_data[0]);
        AliceObject& ray = Child(test, 931, i > 1 ? i : 1);
        AliceObject& glow = Child(test, 931, 5);
        assert(ray.linked_parent == &doll && glow.linked_parent == &ray);
        ray.duration = 1000;
        ray.scale.y = 1;
        ray.Update();
        assert(ray.scale.y == 1 && ray.action_data[0] == 1 && ray.collision_limit == 20);
        ray.sequence_time = 4;
        ray.collision = AttackObject::kHitContact;
        ray.action_data[1] = 2;
        ray.Update();
        assert(!ray.action_data[1] && ray.collision == AttackObject::kNoContact);
        assert(Count(test, 931, 7) == 1);
        doll.duration = 1000;
        doll.sequence_time = delays[i] - 1;
        doll.Update();
        assert(!doll.action_data[0]);
        doll.Update();
        assert(doll.action_data[0] == 1 && doll.sequence == (i == 3 ? 8 : 7));
        ray.Update();
        assert(ray.action_data[0] == 2 && !ray.collision_limit && Near(ray.scale.y, 0.85f));
        glow.duration = 1000;
        glow.Update();
        assert(glow.action_data[0] == 1 && Near(glow.scale.x, 0.85f));
        test.pool.ClearObjects();
    }
}

void TestStoryRush(Fixture& test) {
    const int delays[] = {30, 20, 15, 15};
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        AliceObject& doll = Hold(test, 930, 9);
        doll.sequence_time = 60;
        doll.Update();
        assert(doll.sequence == 10 && doll.action_data[1] == delays[i] && doll.action_data[2] == i + 3);
        doll.duration = 1000;
        for (int t = 0; t < 150; ++t) {
            doll.Update();
        }
        assert(doll.sequence == 10 && Count(test, 932, 0) == i + 3);
        doll.Update();
        assert(doll.sequence == 11);
        test.pool.ClearObjects();
    }
    AliceObject& shot = Hold(test, 932, 0);
    shot.Update();
    assert(Near(shot.position.x, 104) && Near(shot.parameters[1], 3.8f));
    shot.sequence_time = 120;
    shot.Update();
    assert(shot.sequence == 1 && shot.direction == 1 && shot.layer == -1);
    shot.duration = 1000;
    shot.parameters[1] = 14.95f;
    shot.Update();
    assert(shot.parameters[1] == 15);
    AliceObject& ring = Child(test, 932, 5);
    ring.duration = 1000;
    ring.channels.alpha = 235;
    ring.scale.x = 3;
    ring.Update();
    assert(ring.position.x == shot.position.x && ring.channels.alpha == 255 && ring.scale.x == 2.5f);
    shot.hp = -1;
    shot.Update();
    assert(shot.sequence == 3);
    ring.Update();
    assert(ring.channels.alpha == 235 && Near(ring.scale.x, 2.6f) && ring.scale.y == 2.5f);
}

void TestOrbitShard(Fixture& test) {
    AliceObject& shard = Hold(test, 933, 6, 0, 100);
    shard.channels.alpha = 240;
    shard.action_values[1] = 200;
    shard.action_values[2] = 80;
    shard.Update();
    assert(!shard.action_data[0] && shard.channels.alpha == 255);
    assert(shard.position.x == 295 && shard.position.y == 80);
    shard.Update();
    assert(shard.action_data[0] == 2 && shard.action_data[1] == 1 && shard.channels.alpha == 250);
    shard.channels.alpha = 5;
    shard.Update();
    assert(!shard.lifetime);
#ifndef TH123_MATCH_RETAIL_LAYOUT
    g_Difficulty = 4;
    AliceObject& sentry = Hold(test, 900, 3);
    sentry.Update();
    assert(sentry.sequence_time == 1 && !sentry.action_data[3]);
    AliceObject& spiral = Hold(test, 920, 1);
    spiral.Update();
    assert(!spiral.sequence_time);
    AliceObject& doll = Hold(test, 930, 7);
    doll.Update();
    assert(!doll.sequence_time && !doll.action_data[0]);
    doll.SetSequence(10);
    doll.action_data[1] = 0;
    doll.Update();
    assert(!doll.sequence_time);
#endif
}

void TestGiant(Fixture& test) {
    AliceObject& doll = Hold(test, 940, 5);
    doll.Update();
    assert(Near(doll.scale.x, 0.105f) && doll.mode_color.red == 252 && Count(test, 941, 0) == 12);
    doll.scale.x = 1;
    doll.mode_color.red = 1;
    doll.Update();
    assert(doll.render_mode == kNormal && doll.action_data[0] == 1);
    assert(doll.scale.x == 1 && doll.scale.y == 1 && doll.sequence_time == 1);
    doll.sequence_time = 30;
    doll.Update();
    assert(doll.sequence == 6 && test.actor.story_countdown == 60 && test.actor.story_countdown_start == 60);
    assert(doll.action_values[2] == test.actor.position.x);
    doll.duration = 1000;
    doll.Update();
    assert(doll.position.x == 115 && Near(doll.position.y, 59.99f));
    doll.speed.y = 1.5f;
    doll.position.y = 30;
    doll.Update();
    assert(doll.speed.y == 1.5f);
    test.actor.position.x = 250;
    doll.SetSequence(11);
    doll.Update();
    assert(doll.sequence == 6 && doll.action_values[2] == 250);
}

void TestCountdown(Fixture& test) {
    (*test.actor.patterns)[1203] = g_CommonCharacterPatterns[1002];
    AliceObject& doll = Hold(test, 940, 6);
    test.actor.story_countdown_start = 1;
    test.actor.story_countdown = 11;
    doll.Update();
    assert(test.actor.story_countdown == 10 && test.actor.story_countdown_start == 60);
    assert(!capture.sound_count && test.pool.Active().size() == 1);
    test.actor.story_countdown_start = 1;
    doll.Update();
    assert(test.actor.story_countdown == 9 && capture.sound == 74 && capture.sound_count == 1);
    AliceObject& display = Child(test, 1203, 6);
    assert(display.position.x == 320 && display.position.y == 130 && display.layer == 3);
    test.actor.hp = 0;
    doll.Update();
    assert(test.actor.story_countdown_start == 60);
    test.actor.hp = 1;
    test.actor.story_countdown_start = 1;
    test.actor.story_countdown = 1;
    doll.action_data[3] = 10;
    doll.action_data[4] = 11;
    doll.Update();
    assert(!test.actor.story_countdown && capture.sound_count == 2 && Count(test, 1203, 6) == 2);
    assert(doll.action_data[4] == 10 && !doll.action_data[3] && Count(test, 942, 0) == 1);
    assert(Count(test, 942, 1) == 1 && Count(test, 942, 2) == 6);
    test.actor.story_countdown = -7;
    test.actor.story_countdown_start = 1;
    doll.Update();
    assert(!doll.lifetime && test.actor.story_countdown == -8);
    test.actor.patterns->erase(1203);
}

void TestGiantDelays(Fixture& test) {
    const int cases[][4] = {
        {0, 60, 150, 35}, {1, 50, 96, 22}, {2, 40, 60, 12},
        {3, 30, 33, 6}, {0, 10, 60, 3}
    };
    AliceObject& doll = Hold(test, 940, 7);
    for (int i = 0; i < 5; ++i) {
        g_Difficulty = cases[i][0];
        test.actor.story_countdown = static_cast<short>(cases[i][1]);
        test.actor.story_countdown_start = 60;
        for (int j = 0; j < 2; ++j) {
            doll.SetSequence(7 + 2 * j);
            doll.duration = 1000;
            doll.sequence_time = cases[i][j + 2] - 1;
            doll.Update();
            assert(doll.sequence == 7 + 2 * j && doll.action_data[0] == cases[i][j + 2]);
            doll.Update();
            assert(doll.sequence == 8 + 2 * j && !doll.sequence_time);
        }
    }
}

void TestWarningLines(Fixture& test) {
    CharacterPatternData& fire = g_CommonCharacterPatterns[940][8];
    fire.frames.resize(3);
    fire.frames[1].duration = fire.frames[2].duration = 1;
    g_Difficulty = 3;
    test.actor.story_countdown = 20;
    test.actor.story_countdown_start = 60;
    AliceObject& doll = Hold(test, 940, 6);
    doll.duration = 1;
    doll.Update();
    assert(doll.sequence == 7 && doll.action_data[4] == 1 && Count(test, 941, 1) == 2);
    AliceObject& line = Child(test, 941, 1);
    assert(line.linked_parent == &doll && line.rotation.z >= 0 && line.rotation.z < 45);
    assert(line.position.x == test.actor.position.x && line.position.y == 160);
    doll.SetSequence(8);
    doll.duration = 1;
    doll.Update();
    assert(doll.frame == 1 && Count(test, 941, 0) == 20);
    doll.Update();
    assert(doll.frame == 2 && Count(test, 941, 5) == 40);
    line.Update();
    assert(!line.lifetime && Count(test, 941, 4) == 1);
    AliceObject& beam = Child(test, 941, 4);
    beam.sequence_time = 10;
    beam.Update();
    assert(!beam.collision_limit && beam.channels.alpha == 250);
    AliceObject& bullet = Child(test, 941, 5);
    bullet.sequence_time = 180;
    bullet.Update();
    assert(!bullet.collision_limit && bullet.channels.alpha == 250 && bullet.action_data[0] == 1);
    test.pool.ClearObjects();
    test.actor.story_countdown = 21;
    AliceObject& early = Hold(test, 940, 8);
    early.duration = 1;
    early.Update();
    early.Update();
    assert(Count(test, 941, 5) == 20);
}

void TestExplosion(Fixture& test) {
    AliceObject& burst = Hold(test, 942, 0);
    assert(test.pool.Active().size() == 8);
    burst.sequence_time = 9;
    burst.Update();
    assert(burst.channels.alpha == 255);
    burst.Update();
    assert(burst.channels.alpha == 249 && burst.channels.green == 249);
    AliceObject& circle = Child(test, 942, 1);
    float width = circle.scale.x;
    circle.Update();
    assert(Near(circle.scale.x, width + 0.15f) && circle.parameters[1] == 0.1455f);
    AliceObject& fragment = Child(test, 942, 2);
    fragment.parameters[1] = 1;
    fragment.action_values[0] = 10;
    fragment.Update();
    assert(fragment.parameters[1] == 1 && Near(fragment.action_values[0], 9.95f));
}

void TestParticles(Fixture& test) {
    AliceObject& spark = Hold(test, 970, 0);
    spark.channels.alpha = 241;
    spark.Update();
    assert(spark.action_data[0] == 2 && spark.channels.alpha == 250);
    assert(Near(spark.position.x, 423.8f) && spark.position.y == 48);
    AliceObject& emitter = Hold(test, 980, 0, 0, 2);
    emitter.Update();
    assert(emitter.sequence_time == 1 && Count(test, 980, 1) == 1);
    AliceObject& particle = Child(test, 980, 1);
    particle.Update();
    assert(particle.channels.alpha == 5 && particle.position.y > 61);
    emitter.Update();
    emitter.Update();
    assert(!emitter.lifetime && emitter.sequence_time == 3);
}

void TestGuard(Fixture& test) {
    AliceObject& guard = Hold(test, 998, 0, 0, 0, 0, -1);
    test.actor.guard_effect_active = 1;
    test.actor.action = 150;
    guard.Update();
    assert(guard.position.x == 340 && guard.position.y == 170);
    test.actor.action = 154;
    guard.Update();
    assert(guard.position.y == 120);
    test.actor.action = 158;
    guard.Update();
    assert(guard.position.y == 160);
    test.actor.action = 159;
    guard.Update();
    assert(guard.sequence == 1 && !test.actor.guard_effect_active && guard.channels.alpha == 245);
    guard.channels.alpha = 9;
    guard.Update();
    assert(!guard.lifetime);
}

void TestDeparture(Fixture& test) {
    AliceObject& doll = Hold(test, 999, 0, 10, -1);
    test.actor.unknown_86c[0] = test.actor.unknown_86c[1] = 0;
    doll.position.y = 1;
    doll.Update();
    assert(test.actor.unknown_86c[0] == 1 && doll.sequence == 1 && !doll.sequence_time);
    assert(!doll.speed.x && !doll.speed.y && !doll.position.y);
    doll.SetSequence(2);
    doll.direction = -1;
    test.actor.unknown_86c[1] = 1;
    doll.Update();
    assert(doll.sequence == 3 && doll.direction == 1);
    doll.duration = 1;
    doll.Update();
    assert(doll.sequence == 4 && doll.speed.x == 15 && doll.speed.y == 15 && doll.gravity.y == 0.2f);
    doll.Update();
    assert(doll.position.x == 115 && Near(doll.position.y, 14.8f));
}

void Run(void (*check)(Fixture&)) {
    Fixture test(kAlice, 40);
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
    std::fill(test.actor.doll_counts, test.actor.doll_counts + 4, 0);
    std::fill(test.actor.advance_doll, test.actor.advance_doll + 4, false);
    test.actor.release_doll = false;
    check(test);
    test.pool.ClearObjects();
    test.actor.attack_frame = 0;
}

} // namespace

int main() {
    Run(TestPlacement);
    Run(TestRecall);
    Run(TestAdvanceFlag);
    Run(TestPlacementBounds);
    Run(TestImpact);
    Run(TestBurstColor);
    Run(TestDollRelease);
    Run(TestBeamDuration);
    Run(TestBeamContact);
    Run(TestDollVisits);
    Run(TestCircleThrust);
    Run(TestCircleOrbit);
    Run(TestSpellImpact);
    Run(TestAnchor);
    Run(TestSpellBeams);
    Run(TestSpokeTiming);
    Run(TestAttachedThread);
    Run(TestThreadBox);
    Run(TestSpellRetreat);
    Run(TestRunnerOffset);
    Run(TestControlInput);
    Run(TestControlChain);
    Run(TestControlVolley);
    Run(TestStoryVolley);
    Run(TestStoryContact);
    Run(TestWaveClock);
    Run(TestWaveDoll);
    Run(TestStorySpiral);
    Run(TestStoryOrbit);
    Run(TestStoryBeam);
    Run(TestStoryRush);
    Run(TestOrbitShard);
    Run(TestGiant);
    Run(TestCountdown);
    Run(TestGiantDelays);
    Run(TestWarningLines);
    Run(TestExplosion);
    Run(TestParticles);
    Run(TestGuard);
    Run(TestDeparture);
    return 0;
}
