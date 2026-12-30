#include "object_setup_fixture.h"
#include "battle/battle_manager.h"
#include "fighters/yukari.h"

#include <list>

CBattleManagerBase* g_BattleManager;
void CBattleManagerBase::ApplyDamage(AttackObject*, Character*, int, int, short, bool) {
    assert(false);
}

template CHandleManagerEx<YukariObject>::~CHandleManagerEx();
void Yukari::Update() { assert(false); }
void Yukari::InitializeAction() { assert(false); }
void Yukari::HandleInput() { assert(false); }
void Yukari::CpuInput() { assert(false); }
void Yukari::StoryInput() { assert(false); }
bool Yukari::HandleCustomEvent(int) { assert(false); return false; }

namespace {

typedef ObjectFixture<Yukari, YukariObject> Fixture;

// Start through the real action initializer, then hold the synthetic frame
// for the duration of a test unless it needs an animation transition.
YukariObject& Hold(Yukari& actor, short action, int sequence, float angle = 0,
                   float speed = 4, float extra = 0) {
    float args[] = {angle, speed, static_cast<float>(sequence), extra};
    YukariObject& object = CreateAtTestPoint<YukariObject>(actor, action, args, 1);
    object.duration = 1000;
    return object;
}

void TestNeedle(Fixture& test) {
    g_CommonCharacterPatterns[800][1].frames.resize(2);
    YukariObject& shot = Hold(test.actor, 800, 1);
    assert(shot.mask);
    shot.sequence_time = 5;
    shot.Update();
    assert(!shot.mask && shot.position.x == 104 && shot.speed.x == 4);
    shot.collision = AttackObject::kHitContact;
    shot.Update();
    assert(shot.frame == 1 && !shot.speed.x && !shot.speed.y && shot.position.x == 104);
    shot.duration = 1000;
    shot.channels.alpha = 20;
    shot.Update();
    assert(shot.scale.x == 0.85f && shot.scale.y == 0.85f && !shot.channels.alpha && shot.lifetime);
    shot.Update();
    assert(!shot.lifetime);
    YukariObject& canceled = Hold(test.actor, 800, 0);
    canceled.collision = AttackObject::kClashCanceled;
    canceled.Update();
    assert(!canceled.lifetime && !canceled.sequence_time);
}

void TestNeedleVolley(Fixture& test) {
    test.actor.action = 401;
    test.actor.sounds[2] = 67;
    YukariObject& shot = Hold(test.actor, 800, 5);
    assert(test.pool.Active().size() == 2 && test.pool.Active().back()->sequence == 4);
    shot.frame = 2;
    shot.Update();
    assert(shot.action_data[1] == 1 && shot.action_data[2] == 1 && played_sound == 67);
    assert(test.pool.Active().size() == 5);
    std::list<CharacterObject*>::reverse_iterator it = test.pool.Active().rbegin();
    for (int i = 0; i < 3; ++i, ++it) {
        assert((*it)->sequence == 0 && (*it)->parameters[0] == -5 - i * 15);
        assert((*it)->parameters[1] == 10);
    }
    shot.Update();
    assert(shot.action_data[1] == 2 && test.pool.Active().size() == 5);
    test.actor.sequence = 2;
    shot.Update();
    assert(!shot.lifetime);
}

void TestBlueShot(Fixture& test) {
    YukariObject& shot = Hold(test.actor, 801, 1);
    shot.collision = AttackObject::kGrazed;
    shot.Update();
    assert(shot.trail && !shot.collision && shot.graze_count == 1);
    assert(shot.speed.x == 5 && shot.position.x == 105);
    shot.graze_count = 4;
    shot.collision = AttackObject::kGrazed;
    shot.Update();
    assert(shot.sequence == 2 && shot.graze_count == 5 && !shot.speed.x && !shot.speed.y);
    assert(test.pool.Active().size() == 10);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    assert((*++it)->sequence == 3);
    for (int i = 0; i < 8; ++i) {
        CharacterObject& spark = **++it;
        assert(spark.sequence == 4 && spark.parameters[0] >= 0 && spark.parameters[0] < 360);
        assert(spark.parameters[1] >= 10 && spark.parameters[1] < 30);
    }
    shot.duration = 1000;
    shot.sequence_time = 9;
    shot.Update();
    assert(shot.action_values[0] == 230 && shot.trail);
    shot.Update();
    assert(!shot.trail && shot.channels.alpha == 240 && shot.channels.red == 240 && shot.channels.blue == 255);
}

void TestBlueTurns(Fixture& test) {
    for (int i = 0; i < 2; ++i) {
        YukariObject& shot = Hold(test.actor, 801, 5 + i, 0, 4, 3);
        shot.sequence_time = 3;
        shot.Update();
        assert(shot.sequence == 7 + i && !shot.sequence_time && shot.parameters[1] == 10);
        assert(shot.parameters[0] == (i ? -90 : 90));
        shot.duration = 1000;
        shot.sequence_time = 3;
        shot.Update();
        assert(shot.action_data[0] == 1 && shot.parameters[0] == (i ? -135 : 135));
        shot.Update();
        assert(shot.parameters[0] == (i ? -135 : 135) && shot.parameters[1] == 12);
    }
}

void TestDrop(Fixture& test) {
    g_CommonCharacterPatterns[810][1].frames.resize(2);
    g_CommonCharacterPatterns[810][1].frames[1].duration = 30;
    test.actor.skill_levels[0] = 3;
    test.actor.sounds[11] = 42;
    YukariObject& drop = Hold(test.actor, 810, 1);
    assert(drop.mask && drop.speed.y == -25);
    drop.position.y = 25;
    drop.Update();
    assert(!drop.mask && drop.frame == 1 && !drop.position.y && !drop.speed.y);
    assert(played_sound == 42 && test.pool.Active().size() == 9);
    std::list<CharacterObject*>::reverse_iterator it = test.pool.Active().rbegin();
    assert((*it)->sequence == 6 && (*it)->layer == 1);
    ++it;
    assert((*it)->sequence == 5 && (*it)->layer == -1 && (*it)->collision_limit == 1);
    for (int i = 5; i >= 0; --i) {
        CharacterObject& piece = **++it;
        assert(piece.sequence == 4 && piece.parameters[1] >= 20 && piece.parameters[1] < 28);
        assert(piece.parameters[0] >= i * 60 - 20 && piece.parameters[0] < i * 60 + 20);
    }
}

void TestFan(Fixture& test) {
    test.actor.action = 505;
    test.actor.skill_levels[4] = 2;
    YukariObject& fan = Hold(test.actor, 811, 0);
    fan.sequence_time = 2;
    fan.Update();
    assert(test.pool.Active().size() == 8);
    assert(test.pool.Active().back()->parameters[0] == 30 && test.pool.Active().back()->parameters[1] == 35);
    YukariObject& shot = Hold(test.actor, 811, 1, 0, 0.04f);
    shot.sequence_time = 4;
    shot.Update();
    assert(shot.action_data[0] == 1 && shot.action_data[4] == 2 && !shot.collision_limit);
    assert(shot.sequence_time == 1 && !shot.parameters[1]);
    shot.sequence_time = 10;
    shot.Update();
    assert(shot.action_data[0] == 3 && shot.speed.x == 30 && shot.collision_limit == 1);
    YukariObject& spent = Hold(test.actor, 811, 1, 0, 0.04f);
    spent.collision_limit = 0;
    spent.sequence_time = 4;
    spent.Update();
    assert(spent.action_data[4] == 1);
    spent.sequence_time = 10;
    spent.Update();
    assert(spent.action_data[0] == 2 && spent.parameters[1] == -40 && !spent.collision_limit);
}

void TestBeam(Fixture& test) {
    YukariObject& gap = Hold(test.actor, 812, 0);
    test.actor.skill_levels[8] = 2;
    test.actor.sounds[22] = 72;
    gap.sequence_time = 55;
    gap.Update();
    assert(played_sound == 72 && test.pool.Active().size() == 3);
    YukariObject& beam = *static_cast<YukariObject*>(test.pool.Active().back());
    assert(beam.sequence == 1 && beam.parameters[1] == 25);
    beam.duration = 1000;
    beam.sequence_time = 25;
    beam.Update();
    assert(beam.channels.red == 252 && beam.channels.green == 252);
    assert(test.pool.Active().size() == 4 && test.pool.Active().back()->sequence == 2);
    gap.sequence_time = 80;
    gap.Update();
    assert(gap.channels.alpha == 230 && gap.channels.green == 230 && gap.channels.blue == 255);
}

void TestSpin(Fixture& test) {
    test.actor.action = 520;
    YukariObject& spin = Hold(test.actor, 815, 0);
    spin.Update();
    assert(spin.position.x == 400 && spin.position.y == 195 && spin.rotation.z == 20);
    test.actor.sequence = 2;
    spin.Update();
    assert(spin.action_data[0] == 1 && spin.sequence_time == 1);
    spin.Update();
    assert(spin.channels.alpha == 235 && spin.sequence_time == 2);
    test.actor.action = 525;
    test.actor.frame = 7;
    test.actor.skill_levels[5] = 4;
    YukariObject& released = Hold(test.actor, 816, 0);
    released.Update();
    assert(released.sequence == 1 && released.collision_limit == 5);
    released.duration = 1000;
    released.collision = AttackObject::kHitContact;
    for (int i = 1; i < 10; ++i) {
        released.Update();
        assert(released.action_data[1] == i && released.collision);
    }
    released.Update();
    assert(!released.action_data[1] && !released.collision);
}

void TestEdge(Fixture& test) {
    test.actor.skill_levels[9] = 4;
    YukariObject& edge = Hold(test.actor, 817, 0, 0, 0);
    assert(test.pool.Active().size() == 5);
    edge.collision = AttackObject::kGrazed;
    edge.Update();
    assert(!edge.collision && edge.collision_limit == 2 && edge.graze_count == 1);
    edge.duration = 2;
    edge.Update();
    assert(!edge.lifetime && edge.sequence == 1);
}

class Effects : public IEffectManager {
public:
    Effects() : count(0) {}
    virtual void Load(const char*, unsigned int) { assert(false); }
    virtual void Clear() { assert(false); }
    virtual EffectObjectBase* Create(short id, float x, float y, char direction, char layer,
                                     AnimationObject* owner) {
        assert(id == (count < 2 ? 200 : 201));
        assert(x == 100 && y == 60 && direction == 1 && layer == 1 && owner);
        ++count;
        return 0;
    }
    virtual void ClearObjects() { assert(false); }
    virtual void Update() { assert(false); }
    virtual void Draw(char) { assert(false); }
    virtual void Reserved() { assert(false); }
    virtual void Detach(AnimationObject*) {}
    int count;
};

void TestStoredShots(Fixture& test) {
    test.actor.stored_shots = 0;
    YukariObject& gap = Hold(test.actor, 820, 1);
    test.actor.skill_levels[2] = 3;
    gap.collision = AttackObject::kClashWon;
    gap.Update();
    assert(test.actor.stored_shots == 1 && !gap.collision && gap.collision_limit == 1);
    test.actor.skill_levels[2] = 4;
    gap.collision = AttackObject::kClashWon;
    gap.Update();
    assert(test.actor.stored_shots == 3);
    test.actor.stored_shots = 12;
    gap.collision = AttackObject::kClashWon;
    gap.Update();
    assert(test.actor.stored_shots == 13);
    gap.collision = AttackObject::kClashWon;
    gap.Update();
    assert(test.actor.stored_shots == 13);
    gap.sequence_time = 120;
    gap.Update();
    assert(gap.sequence == 2 && !gap.sequence_time);

    YukariObject& emitter = Hold(test.actor, 820, 3);
    emitter.scale.x = 0.95f;
    emitter.Update();
    assert(emitter.scale.x == 1 && !emitter.sequence_time && emitter.action_data[0] == 1);
    emitter.Update();
    assert(test.actor.stored_shots == 12 && test.pool.Active().size() == 3);
    assert(test.pool.Active().back()->sequence == 7 && test.pool.Active().back()->parameters[1] == 12);
    emitter.Update();
    assert(test.actor.stored_shots == 12);
    emitter.sequence_time = 5;
    emitter.Update();
    assert(test.actor.stored_shots == 11 && test.pool.Active().size() == 4);
    Effects effects;
    g_EffectManager = &effects;
    test.actor.action = 71;
    emitter.Update();
    g_EffectManager = 0;
    assert(effects.count == 10);
    assert(!emitter.lifetime && !test.actor.stored_shots);
}

void TestGapAnimation(Fixture& test) {
    for (int sequence = 4; sequence <= 5; ++sequence) {
        YukariObject& gap = Hold(test.actor, 820, sequence);
        gap.Update();
        assert(gap.scale.x == 1 && gap.sequence_time == 1);
    }
}

void TestTrapPair(Fixture& test) {
    test.actor.skill_106_count = 2;
    test.actor.trap_x[0] = 100;
    test.actor.trap_y[0] = 60;
    test.actor.trap_x[1] = 140;
    test.actor.trap_y[1] = 60;
    test.actor.sounds[20] = 89;
    YukariObject& first = Hold(test.actor, 821, 0, 0, 1);
    first.sequence_time = 15;
    first.action_data[4] = 4;
    first.Update();
    assert(first.position.x == 102 && first.position.y == 60 && first.action_data[4] == 5);
    assert(test.actor.trap_x[0] == 100 && test.actor.trap_y[0] == 60);
    first.Update();
    assert(test.actor.trap_x[0] == 102 && !first.sequence);
    YukariObject& second = Hold(test.actor, 821, 0, 0, 2);
    second.position.x = 127;
    second.sequence_time = 15;
    second.action_data[4] = 4;
    second.Update();
    assert(test.actor.trap_x[1] == 127 && test.actor.trap_y[1] == 60);
    assert(second.sequence == 1 && !second.sequence_time && played_sound == 89);
    assert(test.pool.Active().size() == 3);
    CharacterObject& center = *test.pool.Active().back();
    assert(center.sequence == 2 && center.position.x == 127 && center.position.y == 60);
}

void TestTrapDuration(Fixture& test) {
    test.actor.skill_106_count = 2;
    test.actor.skill_levels[6] = 1;
    YukariObject& center = Hold(test.actor, 821, 2);
    center.sequence_time = 6;
    center.Update();
    assert(center.collision_limit == 10 && center.sequence_time == 1 && center.action_values[0] == 1);
    center.sequence_time = 39;
    center.action_data[0] = 4;
    center.collision = AttackObject::kHitContact;
    center.Update();
    assert(!center.collision && !center.action_data[0] && center.sequence_time == 40);
    center.Update();
    assert(center.sequence == 3 && !test.actor.skill_106_count);
}

void TestWatcher(Fixture& test) {
    test.actor.skill_levels[10] = 2;
    YukariObject& gap = Hold(test.actor, 822, 0, 0, 0, 1);
    gap.scale.x = 0.95f;
    gap.Update();
    assert(gap.sequence == 1 && gap.scale.x == 1 && test.pool.Active().size() == 3);
    YukariObject& watcher = *static_cast<YukariObject*>(*++test.pool.Active().begin());
    YukariObject& pupil = *static_cast<YukariObject*>(test.pool.Active().back());
    assert(watcher.sequence == 2 && watcher.linked_parent == &gap);
    assert(pupil.sequence == 3 && pupil.linked_parent == &watcher);
    assert(!pupil.channels.alpha && !pupil.channels.green && !pupil.channels.blue);
    pupil.duration = 1000;
    pupil.Update();
    assert(pupil.channels.alpha == 25 && pupil.position.x == 115 && pupil.position.y == 60);
    watcher.duration = 1000;
    watcher.sequence_time = 360;
    watcher.Update();
    assert(watcher.action_data[0] == 1 && gap.action_data[0] == 1 && watcher.channels.alpha == 15);
    pupil.Update();
    assert(!pupil.lifetime);
}

void TestWatcherShot(Fixture& test) {
    YukariObject& shot = Hold(test.actor, 822, 5);
    shot.Update();
    assert(shot.position.x == 104 && shot.position.y == 60);
    assert(test.pool.Active().size() == 2 && test.pool.Active().back()->sequence == 6);
    shot.collision_limit = 0;
    shot.Update();
    assert(shot.sequence == 8 && !shot.speed.x && !shot.speed.y && test.pool.Active().size() == 10);
    assert(test.pool.Active().back()->sequence == 7);
}

void TestGate(Fixture& test) {
    test.actor.action = 560;
    YukariObject& gate = Hold(test.actor, 825, 0);
    gate.Update();
    assert(gate.position.x == 400 && gate.position.y == 160 && gate.scale.x == 0.2f);
    test.actor.frame = 5;
    gate.Update();
    assert(gate.scale.x > 0.159f && gate.scale.x < 0.161f);
    test.actor.frame = 6;
    gate.Update();
    assert(!gate.lifetime && gate.sequence_time == 2);

    YukariObject& mask = Hold(test.actor, 825, 1);
    assert(test.actor.mask);
    mask.Update();
    assert(test.actor.mask && mask.channels.alpha == 255);
    test.actor.action = 564;
    mask.Update();
    assert(!test.actor.mask && mask.channels.alpha == 250);
}

void TestPortal(Fixture& test) {
    test.actor.action = 565;
    test.actor.sequence = 1;
    test.actor.speed.x = 5;
    test.actor.speed.y = -3;
    g_GroundHeight[405] = 17;
    YukariObject& portal = Hold(test.actor, 826, 0);
    portal.Update();
    assert(portal.position.x == 405 && portal.position.y == 187 && portal.mask->position.y == 17);
    assert(portal.rotation.z == 20 && portal.channels.alpha == 255);
    test.actor.hit_stop = 2;
    test.actor.sequence = 2;
    portal.Update();
    assert(portal.rotation.z == 20 && portal.channels.alpha == 235);
    test.actor.action = 566;
    test.actor.sequence = 1;
    YukariObject& lower = Hold(test.actor, 826, 7);
    lower.Update();
    assert(lower.sequence == 8 && !lower.sequence_time);
    YukariObject& lifted = Hold(test.actor, 826, 9);
    lifted.Update();
    assert(lifted.speed.y == 29.5f && lifted.action_values[0] == -200.5f);
    assert(lifted.position.y == -140.5f && test.actor.rotation.z == -40);
}

void TestSavedLocations(Fixture& test) {
    test.actor.skill_111_count = 3;
    for (int i = 0; i < 3; ++i) {
        test.actor.saved_x[i] = 100.0f + 30 * i;
        test.actor.saved_y[i] = 50.0f + i;
        YukariObject& marker = Hold(test.actor, 827, i % 2, 0, 0, static_cast<float>(i + 1));
        marker.Update();
        assert(marker.position.x == 100 + 30 * i && marker.position.y == 278 + i);
    }
    test.actor.skill_111_count = 2;
    test.pool.Active().back()->Update();
    assert(test.pool.Active().back()->sequence == 2);
}

#ifndef TH123_MATCH_RETAIL_LAYOUT
void TestInvalidSlots(Fixture& test) {
    test.actor.skill_111_count = 3;
    for (int i = 0; i <= 4; i += 4) {
        YukariObject& invalid = Hold(test.actor, 827, 0, 0, 0, static_cast<float>(i));
        invalid.Update();
        assert(invalid.sequence == 2 && !invalid.sequence_time);
    }
}
#endif

void TestFollow(Fixture& test) {
    test.actor.action = 408;
    test.actor.hit_stop = 1;
    YukariObject& motion = Hold(test.actor, 848, 1);
    motion.frame_time = 1;
    motion.Update();
    assert(motion.lifetime && !motion.sequence_time && motion.position.x == 400 && motion.position.y == 60);
    test.actor.hit_stop = 0;
    motion.Update();
    assert(motion.sequence_time == 1);
    test.actor.action = 409;
    motion.Update();
    assert(!motion.lifetime && motion.sequence_time == 1);
}

void TestVortex(Fixture& test) {
    test.actor.action = 600;
    YukariObject& vortex = Hold(test.actor, 850, 0);
    vortex.sequence_time = 5;
    vortex.Update();
    assert(vortex.position.x == 550 && vortex.position.y == 205 && vortex.rotation.z == -10);
    assert(vortex.action_data[0] == 1 && vortex.collision_limit == 1 && vortex.scale.y == 1);
    assert(test.pool.Active().size() == 2 && test.pool.Active().back()->sequence == 2);
    test.actor.frame = 6;
    vortex.collision = AttackObject::kHitContact;
    vortex.Update();
    assert(vortex.sequence == 1 && !vortex.collision && vortex.collision_limit == 1);
    test.actor.action = 603;
    test.actor.frame = 0;
    YukariObject& pull = Hold(test.actor, 853, 0);
    pull.scale.x = 1;
    pull.action_values[0] = 7.9f;
    pull.sequence_time = 15;
    pull.Update();
    assert(pull.action_values[0] == 8 && test.actor.recoil_x == -8);
    assert(test.pool.Active().size() == 6 && test.pool.Active().back()->sequence == 4);
}

void TestWheel(Fixture& test) {
    test.actor.action = 601;
    test.actor.frame = 6;
    test.actor.sounds[52] = 78;
    YukariObject& wheel = Hold(test.actor, 851, 0);
    wheel.Update();
    assert(wheel.sequence == 1 && wheel.scale.x == 1 && wheel.scale.y == 1);
    test.actor.action = 0;
    wheel.position.x = 325;
    wheel.Update();
    assert(wheel.sequence == 2 && wheel.position.x == 350 && played_sound == 78);
    YukariObject& layer = *static_cast<YukariObject*>(test.pool.Active().back());
    assert(wheel.collision_limit == 15 && layer.linked_parent == &wheel);
    layer.duration = 1000;
    wheel.collision = AttackObject::kHitContact;
    wheel.action_data[0] = 3;
    wheel.Update();
    assert(wheel.rotation.z == -30 && !wheel.collision && !wheel.action_data[0]);
    layer.Update();
    assert(layer.lifetime == 1 && layer.position.x == wheel.position.x && layer.position.y == wheel.position.y);
    test.actor.action = 600;
    test.actor.frame = 0;
    wheel.Update();
    assert(wheel.sequence == 3 && !wheel.rotation.z);
    layer.Update();
    assert(!layer.lifetime);
    test.actor.unknown_894 = true;
    wheel.scale.x = 0.01f;
    wheel.Update();
    assert(!wheel.lifetime && !test.actor.unknown_894);
}

void TestBoundary(Fixture& test) {
    g_Camera.left = 0;
    g_Camera.right = 500;
    g_Camera.top = 300;
    YukariObject& trace = Hold(test.actor, 852, 0);
    trace.position.x = 500;
    trace.Update();
    assert(trace.position.y == 0 && trace.parameters[0] == -90 && trace.action_data[0] == 1);
    trace.position.y = 299;
    trace.Update();
    assert(trace.position.y == 300 && trace.parameters[0] == 180 && trace.action_data[0] == 2);
    trace.position.x = 0;
    trace.Update();
    assert(trace.position.x == 0 && trace.parameters[0] == 90 && trace.action_data[0] == 3);
    trace.position.y = 0;
    trace.Update();
    assert(trace.position.y == 0 && trace.parameters[0] == 0 && trace.action_data[0] == 4);
    trace.position.x = 500;
    trace.Update();
    assert(trace.action_data[0] == 5 && trace.sequence == 2 && !trace.sequence_time);
    trace.Update();
    assert(!trace.collision_limit && trace.channels.alpha == 249 && trace.channels.red == 249);
}

void TestWheelBounce(Fixture& test) {
    test.actor.action = 604;
    test.actor.frame = 6;
    test.actor.sounds[57] = 47;
    g_Camera.left = 0;
    g_Camera.right = 1000;
    YukariObject& wheel = Hold(test.actor, 854, 0);
    wheel.Update();
    assert(wheel.sequence == 1 && wheel.speed.x == 8 && wheel.speed.y == 20 && wheel.gravity.y == 0.75f);
    wheel.duration = 1000;
    test.actor.action = 0;
    wheel.position.y = 0;
    wheel.speed.y = -12;
    wheel.speed.x = 31;
    wheel.Update();
    // The upper clamp deliberately reads horizontal speed.
    assert(wheel.speed.y == 29.25f && wheel.position.y == 29.25f && played_sound == 47);
    wheel.position.x = 1000;
    wheel.Update();
    assert(wheel.speed.x == -31 && wheel.position.x == 969);
    wheel.sequence_time = 180;
    wheel.Update();
    assert(wheel.sequence == 2 && !wheel.rotation.z);
    YukariObject& detached = Hold(test.actor, 854, 4);
    assert(!detached.linked_parent);
    detached.Update();
    assert(!detached.lifetime);
}

void TestEdgeSplit(Fixture& test) {
    g_Camera.left = 0;
    g_Camera.right = 500;
    g_Camera.top = 300;
    YukariObject& shot = Hold(test.actor, 855, 0, 0, 10);
    shot.sequence_time = 1;
    shot.position.x = 500;
    shot.Update();
    assert(!shot.lifetime && test.pool.Active().size() == 3);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    for (int i = 0; i < 2; ++i) {
        CharacterObject& split = **++it;
        assert(split.sequence == 3 && split.position.x == 500 && split.parameters[0] == (i ? -90 : 90));
        assert(split.parameters[1] == 6 && split.parameters[3] == 1);
    }
}

void TestEdgeMarks(Fixture& test) {
    g_Camera.left = 0;
    g_Camera.right = 500;
    g_Camera.top = 300;
    const int side[] = {-2, 2, -1, 1};
    const int angle[] = {0, 180, 90, -90};
    for (int i = 0; i < 4; ++i) {
        YukariObject& edge = Hold(test.actor, 855, 3, 0, 6, static_cast<float>(side[i]));
        edge.Update();
        CharacterObject& mark = *test.pool.Active().back();
        assert(mark.sequence == 4 && mark.parameters[0] == angle[i]);
        mark.Update();
        assert(mark.channels.alpha == 240);
        if (i < 2) {
            assert(mark.position.y == (i ? 300 : 0));
        } else {
            assert(mark.position.x == (i == 3 ? 500 : 0));
        }
        edge.sequence_time = 240;
        edge.Update();
        assert(!edge.lifetime);
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    YukariObject& invalid = Hold(test.actor, 855, 3, 0, 6, 0);
    invalid.Update();
    assert(test.pool.Active().back()->sequence == 4 && !test.pool.Active().back()->parameters[0]);
#endif
}

void TestDelayedGate(Fixture& test) {
    test.actor.action = 606;
    test.actor.sequence = 2;
    test.actor.sounds[2] = 63;
    YukariObject& gate = Hold(test.actor, 856, 0, 0, 2);
    for (int i = 0; i < 3; ++i) {
        gate.Update();
        assert(test.pool.Active().size() == 1);
    }
    gate.Update();
    assert(gate.action_data[0] == 1 && gate.channels.alpha == 249 && played_sound == 63);
    assert(test.pool.Active().size() == 3 && test.pool.Active().back()->sequence == 2);
    CharacterObject& shot = **++test.pool.Active().begin();
    assert(shot.sequence == 1 && shot.mask && shot.parameters[1] >= 60 && shot.parameters[1] < 75);
    shot.sequence_time = 20;
    shot.Update();
    assert(!shot.mask);
}

void TestSpellBeam(Fixture& test) {
    YukariObject& gate = Hold(test.actor, 857, 0);
    gate.sequence_time = 40;
    gate.Update();
    assert(test.pool.Active().size() == 3 && test.pool.Active().back()->sequence == 1);
    assert(test.pool.Active().back()->parameters[1] == 40);
    test.actor.hp = 0;
    gate.Update();
    assert(!gate.lifetime);
    test.pool.Active().back()->Update();
    assert(!test.pool.Active().back()->lifetime);
}

void TestSpellWatcher(Fixture& test) {
    test.actor.action = 608;
    test.actor.frame = 2;
    YukariObject& gate = Hold(test.actor, 858, 0);
    assert(gate.ignore_time_stop && gate.scale.y >= 0.5f && gate.scale.y <= 0.9f);
    gate.scale.x = gate.scale.y;
    gate.Update();
    assert(gate.sequence == 1 && test.pool.Active().size() == 3);
    YukariObject& watcher = *static_cast<YukariObject*>(*++test.pool.Active().begin());
    YukariObject& pupil = *static_cast<YukariObject*>(test.pool.Active().back());
    assert(watcher.scale.x == gate.scale.y && pupil.scale.x == gate.scale.y && pupil.ignore_time_stop);
    test.actor.hp = 0;
    watcher.Update();
    assert(gate.action_data[0] && !watcher.lifetime);
    pupil.linked_parent->action_data[0] = 1;
    pupil.Update();
    assert(!pupil.lifetime);
}

void TestTrain(Fixture& test) {
    test.actor.action = 615;
    test.actor.sounds[54] = 57;
    YukariObject& gate = Hold(test.actor, 865, 0);
    for (int i = 0; i < 4; ++i) {
        gate.sequence_time = 4 + 36 * i;
        gate.Update();
        assert(test.pool.Active().size() == static_cast<size_t>(2 + i));
    }
    assert(played_sound == 57);
    CharacterObject& car = *test.pool.Active().back();
    assert(car.sequence == 1 && car.layer == -1 && car.mask);
    g_Camera.shake_amplitude = 0;
    car.Update();
    assert(car.position.x == 130 && car.position.y == 0 && g_Camera.shake_amplitude == 4);
    car.position.x = kStageWidth + 1000;
    car.Update();
    assert(!car.lifetime);
}

void TestStoryPortal(Fixture& test) {
    YukariObject& gate = Hold(test.actor, 899, 0);
    gate.sequence_time = 59;
    gate.Update();
    assert(test.actor.mask && gate.scale.x == 0.1f && gate.channels.alpha == 255);
    gate.Update();
    assert(!test.actor.mask && gate.channels.alpha == 250);
    test.actor.action = 794;
    YukariObject& lower = Hold(test.actor, 899, 2);
    lower.Update();
    assert(lower.sequence == 2 && lower.position.x == 400);
    test.actor.sequence = 1;
    lower.Update();
    assert(lower.sequence == 3 && !lower.sequence_time);
}

void TestOrbit(Fixture& test) {
    YukariObject& ring = Hold(test.actor, 900, 0, 0, 8);
    ring.collision = AttackObject::kHitContact;
    ring.action_data[1] = 14;
    ring.Update();
    assert(ring.position.x == 108 && ring.position.y == 60);
    assert(ring.parameters[1] == 18 && ring.parameters[0] == 2);
    assert(!ring.action_data[1] && !ring.collision && ring.collision_limit == 1);
    ring.parameters[1] = kStageWidth - 10;
    ring.Update();
    assert(ring.parameters[1] == kStageWidth && ring.action_data[0] == 1 && ring.scale.x == 4);
    ring.Update();
    assert(!ring.collision_limit && ring.channels.alpha == 245 && ring.scale.x == 3.6f);

    YukariObject& pulse = Hold(test.actor, 900, 1);
    pulse.action_values[2] = 0.1f;
    pulse.action_data[3] = 39;
    pulse.Update();
    assert(pulse.action_values[2] == 10 && !pulse.action_data[3]);
    pulse.Update();
    assert(pulse.action_values[2] == 9.8f && pulse.parameters[0] == 4);
}

void TestStoryLift(Fixture& test) {
    test.actor.action = 721;
    test.actor.sequence = 1;
    test.actor.frame = 1;
    g_Difficulty = 3;
    YukariObject& lift = Hold(test.actor, 910, 10);
    assert(test.pool.Active().size() == 2 && lift.mask);
    lift.Update();
    assert(lift.action_values[0] == -230 && lift.position.y == -190);
    assert(test.pool.Active().size() == 6);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    ++it;
    ++it;
    YukariObject& spark = *static_cast<YukariObject*>(*it);
    assert(spark.sequence == 12 && spark.parameters[1] >= 10 && spark.parameters[1] < 20);
    spark.collision = AttackObject::kHitContact;
    spark.Update();
    assert(spark.action_data[0] == 1 && spark.scale.x == 3);
    spark.Update();
    assert(spark.channels.alpha == 245 && spark.channels.green == 245 && spark.channels.blue == 255);
    test.actor.frame = 2;
    lift.Update();
    assert(lift.sequence == 11 && lift.speed.y == 17.5f);
}

void TestStoryGate(Fixture& test) {
    YukariObject& gate = Hold(test.actor, 920, 0);
    gate.sequence_time = 59;
    gate.Update();
    assert(test.pool.Active().size() == 1);
    gate.Update();
    assert(gate.channels.alpha == 249 && test.pool.Active().size() == 3);
    CharacterObject& shot = **++test.pool.Active().begin();
    assert(shot.sequence == 1 && shot.parameters[1] >= 30 && shot.parameters[1] < 40);
    gate.Update();
    assert(test.pool.Active().size() == 3);
}

void TestStoryBeam(Fixture& test) {
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        YukariObject& gate = Hold(test.actor, 930, 0);
        size_t size = test.pool.Active().size();
        for (int tick = 40; tick <= 50; tick += 5) {
            gate.sequence_time = tick;
            gate.Update();
            if ((tick == 40 && i >= 2) || (tick == 45 && i >= 1) || tick == 50) {
                ++size;
                assert(test.pool.Active().back()->sequence == 1);
                assert(test.pool.Active().back()->parameters[1] == 80 - tick);
            }
            assert(test.pool.Active().size() == size);
        }
    }
    YukariObject& extra = Hold(test.actor, 930, 4);
    extra.sequence_time = 55;
    extra.Update();
    // The extra line uses the regular skill's object ID.
    assert(test.pool.Active().back()->action == 812 && test.pool.Active().back()->sequence == 1);
}

void TestLineIntervals(Fixture& test) {
    const int interval[] = {20, 10, 8, 6};
    test.actor.sounds[2] = 83;
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        YukariObject& line = Hold(test.actor, 940, 2, 0, 10);
        int tick = (30 + interval[i] - 1) / interval[i] * interval[i];
        size_t size = test.pool.Active().size();
        line.sequence_time = tick - 1;
        line.Update();
        assert(test.pool.Active().size() == size);
        line.Update();
        assert(played_sound == 83 && test.pool.Active().size() == size + 3);
        std::list<CharacterObject*>::reverse_iterator it = test.pool.Active().rbegin();
        assert((*it)->sequence == 4 && (*it)->position.x == 100 + (tick - 20) * 10);
        ++it;
        assert((*it)->sequence == 3 && (*it)->parameters[0] == -95);
        ++it;
        assert((*it)->sequence == 3 && (*it)->parameters[0] == 95);
        line.sequence_time = 90;
        line.Update();
        assert(line.action_data[0] == 1);
    }
    for (int i = 4; i <= 5; ++i) {
        YukariObject& flash = Hold(test.actor, 940, i);
        flash.Update();
        assert(flash.scale.x == (i == 4 ? 0.9f : 1.2f));
        assert(flash.channels.alpha == 245 && flash.channels.blue == 255 && flash.channels.red == 245);
    }
}

void TestHitEffects(Fixture& test) {
    test.actor.action = 198;
    test.actor.frame = 8;
    YukariObject& wake = Hold(test.actor, 981, 1);
    wake.Update();
    assert(wake.position.x == 400 && wake.position.y == 60 && wake.sequence == 1);
    test.actor.frame = 9;
    wake.Update();
    assert(wake.sequence == 2);
    test.actor.action = 150;
    test.actor.guard_effect_active = 1;
    YukariObject& guard = Hold(test.actor, 998, 0, 6);
    guard.Update();
    assert(guard.position.x == 480 && guard.position.y == 190 && guard.rotation.z == 6);
    test.actor.action = 158;
    guard.Update();
    assert(guard.position.x == 475 && guard.position.y == 200);
    test.actor.action = 0;
    guard.Update();
    assert(guard.sequence == 1 && !test.actor.guard_effect_active && guard.channels.alpha == 245);
    test.actor.action = 95;
    test.actor.channels.alpha = 168;
    YukariObject& hit = Hold(test.actor, 999, 0);
    hit.Update();
    assert(test.actor.hit_effect_active && hit.rotation.z == -35 && hit.channels.alpha == 168);
    test.actor.action = 200;
    hit.Update();
    assert(!test.actor.hit_effect_active && !hit.lifetime);
}

void Run(void (*check)(Fixture&)) {
    Fixture test(kYukari, 18);
    test.actor.action = 0;
    test.actor.sequence = 0;
    test.actor.frame = 0;
    test.actor.frame_time = 0;
    test.actor.sequence_time = 0;
    test.actor.speed.x = test.actor.speed.y = 0;
    test.actor.hit_stop = test.actor.time_stop = 0;
    for (int i = 0; i < Character::kSoundCount; ++i) {
        test.actor.sounds[i] = 0;
    }
    test.actor.direction = 1;
    test.actor.position.x = 400;
    test.actor.position.y = 60;
    test.actor.hp = 1000;
    check(test);
    test.pool.ClearObjects();
}

} // namespace

int main() {
    Run(TestNeedle);
    Run(TestNeedleVolley);
    Run(TestBlueShot);
    Run(TestBlueTurns);
    Run(TestDrop);
    Run(TestFan);
    Run(TestBeam);
    Run(TestSpin);
    Run(TestEdge);
    Run(TestStoredShots);
    Run(TestGapAnimation);
    Run(TestTrapPair);
    Run(TestTrapDuration);
    Run(TestWatcher);
    Run(TestWatcherShot);
    Run(TestGate);
    Run(TestPortal);
    Run(TestSavedLocations);
#ifndef TH123_MATCH_RETAIL_LAYOUT
    Run(TestInvalidSlots);
#endif
    Run(TestFollow);
    Run(TestVortex);
    Run(TestWheel);
    Run(TestBoundary);
    Run(TestWheelBounce);
    Run(TestEdgeSplit);
    Run(TestEdgeMarks);
    Run(TestDelayedGate);
    Run(TestSpellBeam);
    Run(TestSpellWatcher);
    Run(TestTrain);
    Run(TestStoryPortal);
    Run(TestOrbit);
    Run(TestStoryLift);
    Run(TestStoryGate);
    Run(TestStoryBeam);
    Run(TestLineIntervals);
    Run(TestHitEffects);
    return 0;
}
