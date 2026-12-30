#include "object_setup_fixture.h"
#include "battle/battle_manager.h"
#include "fighters/meirin.h"

CBattleManagerBase* g_BattleManager;
void CBattleManagerBase::ApplyDamage(AttackObject*, Character*, int, int, short, bool) {
    assert(false);
}

template CHandleManagerEx<MeirinObject>::~CHandleManagerEx();
void Meirin::Update() { assert(false); }
void Meirin::InitializeAction() { assert(false); }
void Meirin::HandleInput() { assert(false); }
void Meirin::CpuInput() { assert(false); }
void Meirin::StoryInput() { assert(false); }
bool Meirin::HandleCustomEvent(int) { assert(false); return false; }

namespace {

typedef ObjectFixture<Meirin, MeirinObject> Fixture;
typedef MeirinObject Object;

Object& Hold(Fixture& test, short action, int sequence, float angle = 0,
             float speed = 4, float extra = 0) {
    float args[] = {angle, speed, static_cast<float>(sequence), extra};
    Object& o = CreateAtTestPoint<Object>(test.actor, action, args, 1);
    o.duration = 1000;
    return o;
}

Object& Last(Fixture& test) {
    return *static_cast<Object*>(test.pool.Active().back());
}

bool Near(float a, float b) {
    return std::fabs(a - b) < 0.0001f;
}

void TestPalmShot(Fixture& test) {
    Object& shot = Hold(test, 800, 0);
    shot.duration = 1;
    shot.speed.x = 4;
    shot.Update();
    assert(shot.position.x == 104 && shot.sequence == 1 && !shot.lifetime);
    Object& puff = Hold(test, 800, 2);
    puff.sequence_time = 5;
    puff.channels.alpha = 10;
    puff.Update();
    assert(Near(puff.scale.x, 6) && Near(puff.action_values[0], 1.6f));
    assert(puff.channels.alpha == 0 && puff.channels.red == 245 && puff.channels.green == 245);
    puff.Update();
    assert(!puff.lifetime && puff.sequence_time == 6);
    Object& canceled = Hold(test, 800, 1);
    canceled.collision = Object::kClashCanceled;
    canceled.Update();
    assert(!canceled.lifetime && canceled.sequence_time == 0);
}

void TestArcs(Fixture& test) {
    Object& arc = Hold(test, 801, 1);
    arc.Update();
    assert(arc.position.x == 103.25f && arc.parameters[1] == 3.25f);
    assert(Last(test).action == 801 && Last(test).sequence == 8);
    arc.sequence_time = 40;
    arc.Update();
    assert(arc.lifetime && arc.parameters[1] == 3 && arc.position.x == 106.25f);
    arc.Update();
    assert(!arc.lifetime && arc.position.x == 106.25f && test.pool.Active().size() == 9);
    Object& skill = Hold(test, 811, 6);
    skill.sequence_time = 8;
    skill.Update();
    assert(!skill.lifetime && Last(test).action == 811 && Last(test).sequence == 13);
    Object& spark = Last(test);
    spark.duration = 1000;
    spark.sequence_time = 6;
    spark.channels.alpha = 20;
    spark.Update();
    assert(!spark.channels.alpha && spark.sequence_time == 7);
    Object& outside = Hold(test, 811, 0);
    outside.position.y = -101;
    outside.sequence_time = 1;
    outside.Update();
    assert(!outside.lifetime && outside.sequence_time == 1);
}

void TestGreenShot(Fixture& test) {
    Object& shot = Hold(test, 802, 0);
    shot.duration = 1;
    shot.Update();
    assert(shot.sequence == 1 && shot.lifetime && test.pool.Active().size() == 3);
    assert(Last(test).sequence == 4);
    test.actor.action = 402;
    shot.sequence_time = 6;
    shot.Update();
    assert(shot.sequence == 2 && !shot.sequence_time);
    shot.Update();
    assert(shot.channels.blue == 245 && shot.channels.red == 245 && shot.channels.green == 255);
    assert(Near(shot.scale.x, 0.8f) && Near(shot.scale.y, 1.05f));
}

void TestSwirl(Fixture& test) {
    Object& shot = Hold(test, 805, 0);
    shot.Update();
    assert(shot.position.x == 103.5f && shot.action_data[0] == 1);
    assert(Last(test).action == 801 && Last(test).sequence == 7);
    shot.collision_limit = 0;
    shot.Update();
    assert(shot.sequence == 2 && !shot.sequence_time && shot.position.x == 103.5f);
    shot.Update();
    assert(shot.speed.x == 2.5f && shot.position.x == 106);
    Object& wide = Hold(test, 805, 7);
    wide.Update();
    assert(wide.position.x == 103.5f && Last(test).action == 805 && Last(test).sequence == 12);
    wide.collision = Object::kClashLost;
    wide.Update();
    assert(wide.sequence == 8 && !wide.sequence_time);
    const short recovery[] = {2, 5, 8, 11};
    for (int i = 0; i < 4; ++i) {
        Object& slow = Hold(test, 805, recovery[i]);
        slow.speed.x = 1.25f;
        slow.Update();
        assert(slow.speed.x == 1 && slow.position.x == 101 && slow.sequence_time == 1);
    }
}

void TestTrail(Fixture& test) {
    Object& trail = Hold(test, 806, 0);
    Object& light = Last(test);
    assert(light.linked_parent == &trail && trail.trail);
    light.duration = 1000;
    light.Update();
    assert(light.channels.alpha == 128 && Near(light.scale.x, 1.2f));
    trail.sequence_time = 60;
    trail.Update();
    assert(trail.sequence == 1 && !trail.trail && trail.speed.x == 0 && trail.speed.y == 0);
    assert(Last(test).sequence == 3 && Last(test).action == 806);
    light.Update();
    assert(light.channels.alpha == 103 && light.channels.red == 230 && light.position.x == 100);
}

void TestSkillSwirl(Fixture& test) {
    test.actor.action = 500;
    test.actor.sequence = 1;
    Object& swirl = Hold(test, 810, 0);
    swirl.Update();
    assert(swirl.position.x == 420 && swirl.position.y == 48 && Near(swirl.scale.x, 0.2f));
    assert(swirl.action_data[1] == 1 && test.pool.Active().size() == 3);
    assert(Last(test).sequence == 1 && Last(test).action == 810);
    test.actor.sequence = 2;
    swirl.Update();
    assert(swirl.action_data[0] == 1 && Near(swirl.scale.x, 0.21f) && swirl.channels.alpha == 235);
    test.actor.action = 0;
    swirl.Update();
    assert(!swirl.lifetime && swirl.sequence_time == 2);
}

void TestTint(Fixture& test) {
    test.actor.action = 510;
    test.actor.sequence = 1;
    test.actor.direction = -1;
    Object& tint = Hold(test, 812, 1);
    tint.Update();
    assert(tint.direction == -1 && tint.position.x == 380 && tint.position.y == 48);
    assert(Near(tint.scale.x, 0.35f) && Last(test).action == 801 && test.pool.Active().size() == 3);
    test.actor.hit_stop = 1;
    tint.Update();
    assert(tint.sequence_time == 1 && Last(test).action == 812 && Last(test).parameters[3] == 8);
    test.actor.sequence = 2;
    tint.Update();
    assert(!tint.lifetime && test.pool.Active().size() == 21 && Last(test).sequence == 13);
    Object& particle = Hold(test, 812, 2);
    particle.channels.alpha = 10;
    particle.Update();
    assert(!particle.lifetime && particle.position.x == 100 && particle.sequence_time == 0);
}

void TestRising(Fixture& test) {
    test.actor.action = 520;
    test.actor.frame = 7;
    test.actor.skill_levels[1] = 4;
    test.actor.collision = Object::kNoContact;
    Object& rise = Hold(test, 815, 0);
    rise.sequence_time = 11;
    rise.Update();
    assert(rise.action_data[1] == 1 && rise.collision_limit == 1 && rise.channels.alpha == 255);
    assert(rise.position.x == 420 && rise.position.y == 48 && rise.action_values[0] == 35);
    rise.Update();
    assert(rise.position.x == 455 && rise.position.y == 83 && rise.channels.alpha == 230);
    rise.sequence_time = 18;
    test.actor.frame = 11;
    rise.Update();
    assert(!rise.collision_limit && rise.action_data[0] == 1);
    rise.Update();
    assert(!rise.lifetime && rise.sequence_time == 19);
}

void TestFalling(Fixture& test) {
    test.actor.action = 526;
    test.actor.frame = 11;
    Object& ring = Hold(test, 816, 1);
    ring.sequence_time = 1;
    ring.Update();
    assert(ring.action_data[0] == 1 && ring.sequence_time == 1 && Near(ring.scale.x, 1.8f));
    assert(ring.channels.alpha == 240 && ring.channels.green == 240 && ring.channels.red == 255);
    ring.Update();
    assert(ring.channels.alpha == 230 && Near(ring.scale.x, 2.5f) && ring.sequence_time == 2);
    test.actor.action = 0;
    ring.Update();
    assert(!ring.lifetime);
}

void TestOverlay(Fixture& test) {
    test.actor.action = 530;
    Object& light = Hold(test, 817, 0);
    light.Update();
    assert(light.position.x == 420 && light.position.y == 60 && light.channels.green == 20);
    test.actor.sequence = 2;
    light.Update();
    assert(light.action_data[0] == 1 && light.channels.blue == 40);
    test.actor.position.x = 0;
    light.Update();
    assert(light.position.x == 420 && Near(light.scale.x, 0.99f) && light.channels.alpha == 30);
}

void TestRing(Fixture& test) {
    Object& center = Hold(test, 820, 4);
    center.Update();
    assert(Near(center.scale.x, 1.3f) && Near(center.action_values[0], 0.24f));
    Object& piece = Hold(test, 820, 6, 0, 0.75f);
    piece.Update();
    assert(piece.position.x == 100.75f && piece.parameters[1] == 1 && piece.channels.alpha == 235);
    piece.channels.alpha = 19;
    piece.Update();
    assert(!piece.lifetime && piece.position.x == 100.75f && piece.sequence_time == 1);
    Object& wave = Hold(test, 902, 0);
    wave.duration = 1;
    wave.Update();
    assert(!wave.lifetime && wave.sequence == 1);
}

void TestFloor(Fixture& test) {
    Object& wave = Hold(test, 821, 0);
    wave.position.y = 0;
    wave.Update();
    assert(wave.position.x == 104 && wave.collision_limit == 1 && wave.scale.x == 0.5f);
    assert(Last(test).sequence == 1 && Last(test).mask);
    wave.position.y = 1;
    wave.Update();
    assert(wave.action_data[0] == 1 && !wave.collision_limit && wave.channels.alpha == 225);
    assert(Near(wave.parameters[1], 3.6f) && Near(wave.position.x, 107.6f));
    wave.position.x = 1480;
    wave.Update();
    assert(!wave.lifetime && wave.sequence_time == 2);
}

void TestSparks(Fixture& test) {
    test.actor.action = 550;
    test.actor.sequence = 2;
    Object& ring = Hold(test, 822, 0);
    ring.action_values[0] = 6;
    SeedRandom(2);
    ring.Update();
    assert(ring.position.x == 400 && ring.position.y == 60 && !ring.action_values[0]);
    assert(Last(test).action == 801 && Last(test).sequence == 13);
    // The third draw yields 1. Unsigned subtraction precedes conversion to float.
    assert(Last(test).position.x == 537 && Last(test).position.y == 4294967296.0f);
    Object& tint = Hold(test, 822, 1);
    tint.Update();
    assert(tint.action_data[0] == 20);
    test.actor.sequence = 3;
    tint.Update();
    assert(!tint.lifetime && tint.sequence_time == 1);
}

void TestDash(Fixture& test) {
    test.actor.action = 560;
    Object& dash = Hold(test, 825, 2);
    dash.Update();
    assert(dash.position.x == 420 && dash.position.y == 48);
    test.actor.action = 0;
    dash.Update();
    assert(dash.action_data[0] == 1);
    test.actor.action = 561;
    test.actor.position.x = 0;
    dash.Update();
    assert(dash.position.x == 420 && dash.sequence_time == 3);
}

void TestHands(Fixture& test) {
    test.actor.action = 565;
    Object& primary = Hold(test, 826, 0);
    primary.Update();
    assert(primary.speed.x == 80 && primary.speed.y == -3 && primary.position.x == 180);
    assert(Last(test).sequence == 2 && Near(Last(test).scale.x, 0.06f));
    Object& secondary = Hold(test, 826, 1);
    secondary.Update();
    assert(secondary.speed.x == 83 && secondary.speed.y == 5 && secondary.position.y == 65);
    test.actor.sequence = 2;
    test.actor.frame = 2;
    secondary.Update();
    assert(!secondary.lifetime && secondary.sequence_time == 1);
}

void TestCharge(Fixture& test) {
    test.actor.action = 566;
    test.actor.action_data[0] = 8;
    Object& charge = Hold(test, 826, 6);
    charge.collision = Object::kBlocked;
    charge.Update();
    assert(!charge.collision && charge.collision_limit == 1 && test.actor.action_data[0] == 8);
    assert(charge.position.x == 510 && charge.position.y == 160);
    Object& child = Last(test);
    assert(child.sequence == 7 && child.linked_parent == &charge);
    child.channels.alpha = 246;
    child.Update();
    assert(child.channels.alpha == 255 && child.action_data[0] == 1 && !child.sequence_time);
    child.Update();
    assert(child.channels.alpha == 240 && child.sequence_time == 1);
    test.actor.skill_levels[7] = 1;
    Object& shot = Hold(test, 826, 3, 0, 4, 2);
    shot.sequence_time = 26;
    shot.Update();
    assert(shot.lifetime && shot.action_data[1] == 6 && Last(test).sequence == 5);
    shot.Update();
    assert(!shot.lifetime && shot.sequence_time == 27);
}

void TestFragments(Fixture& test) {
    Object& frag = Hold(test, 827, 2);
    frag.sequence_time = 90;
    frag.Update();
    assert(!frag.lifetime && Near(frag.speed.x, 3.92f) && frag.speed.y == -0.25f);
    assert(Last(test).action == 827 && Last(test).sequence == 9);
    Object& aura = Hold(test, 827, 14);
    test.actor.action = 573;
    test.actor.sequence = 1;
    aura.Update();
    assert(aura.position.x == 400 && !aura.action_data[0]);
    test.actor.sequence = 2;
    aura.Update();
    assert(aura.action_data[0] == 1 && aura.channels.alpha == 255);
    aura.Update();
    assert(aura.channels.alpha == 243);
}

void TestImpact(Fixture& test) {
    test.actor.action = 322;
    test.actor.hit_stop = 1;
    Object& flash = Hold(test, 848, 0);
    flash.Update();
    assert(flash.position.x == 400 && flash.position.y == 60 && flash.sequence_time == 0);
    test.actor.hit_stop = 0;
    Object& glow = Hold(test, 848, 2);
    glow.Update();
    assert(glow.position.x == 108 && Near(glow.parameters[1], 3.76f));
    test.actor.action = 525;
    test.actor.sequence = 1;
    Object& kick = Hold(test, 849, 3);
    kick.collision = Object::kGrazed;
    kick.Update();
    assert(kick.position.x == 438 && kick.position.y == 114);
    assert(!kick.collision && kick.collision_limit == 6 && kick.skill_index == 5);
    test.actor.sequence = 2;
    kick.Update();
    assert(!kick.lifetime && kick.sequence_time == 1);
}

void TestAura(Fixture& test) {
    Object& light = Hold(test, 850, 0);
    light.duration = 1;
    light.Update();
    assert(light.position.x == 400 && light.sequence == 1 && !light.lifetime);
    Object& puff = Hold(test, 850, 1, 0, 0.75f);
    puff.Update();
    assert(puff.position.x == 100.75f && puff.parameters[1] == 0.5f && puff.channels.alpha == 250);
    Object& spark = Hold(test, 851, 3);
    spark.sequence_time = 15;
    spark.Update();
    assert(spark.position.x == 104 && Near(spark.speed.y, -0.15f) && spark.channels.alpha == 245);
}

void TestBurst(Fixture& test) {
    test.actor.action = 602;
    test.actor.sequence = 2;
    test.actor.frame = 1;
    Object& light = Hold(test, 852, 0);
    light.Update();
    assert(light.position.x == 420 && light.position.y == 48 && light.sequence == 1);
    assert(!light.ignore_time_stop && light.scale.x == 1);
    light.duration = 1000;
    light.Update();
    assert(light.position.x == 440 && Last(test).action == 852 && Last(test).sequence == 4);
    Object& blue = Hold(test, 852, 3);
    blue.Update();
    assert(blue.channels.alpha == 20 && blue.channels.green == 20 && blue.channels.blue == 255);
    blue.channels.alpha = 236;
    blue.Update();
    assert(blue.action_data[0] == 1 && blue.channels.red == 255 && blue.sequence_time == 1);
    blue.Update();
    assert(blue.channels.green == 245 && blue.channels.alpha == 245);
}

void TestLargeBurst(Fixture& test) {
    test.actor.action = 603;
    test.actor.sequence = 2;
    Object& burst = Hold(test, 853, 0);
    burst.collision = Object::kBlocked;
    burst.action_data[1] = 7;
    burst.Update();
    assert(!burst.collision && !burst.action_data[1] && burst.collision_limit == 10);
    assert(Last(test).sequence == 5 && Last(test).linked_parent == &burst);
    test.actor.sequence = 3;
    test.actor.frame = 2;
    burst.Update();
    assert(burst.sequence == 1 && burst.scale.x == 1 && burst.scale.y == 1);
    burst.duration = 1000;
    burst.Update();
    assert(burst.position.x == 447.5f && Last(test).sequence == 4);
    burst.collision_limit = 0;
    burst.Update();
    assert(burst.action_data[0] == 1 && burst.scale.x == 1.5f);
    burst.Update();
    assert(burst.channels.alpha == 240 && Near(burst.scale.x, 1.35f));
}

void TestTilt(Fixture& test) {
    Object& tilt = Hold(test, 854, 1);
    tilt.Update();
    assert(Near(tilt.scale.x, 1.3f) && Near(tilt.action_values[0], 0.24f));
    assert(tilt.channels.alpha == 249);
    Object& narrow = Hold(test, 854, 4, 0, 8);
    Object& broad = Hold(test, 855, 4, 0, 8);
    narrow.Update();
    broad.Update();
    assert(narrow.channels.alpha == 255 && Near(narrow.parameters[1], 7.36f));
    assert(broad.channels.alpha == 245 && Near(broad.parameters[1], 7.6f));
    assert(narrow.action_data[0] == 5 && Near(broad.scale.x, 1.94f));
}

void TestSpellArcs(Fixture& test) {
    Object& arc = Hold(test, 856, 2, 0, 6);
    arc.Update();
    assert(arc.position.x == 104.25f && arc.parameters[1] == 4.25f && Last(test).sequence == 9);
    arc.sequence_time = 8;
    arc.Update();
    assert(!arc.lifetime && Last(test).action == 856 && Last(test).sequence == 9);
    Object& light = Hold(test, 856, 14, 0, 4, 1);
    light.sequence_time = 6;
    light.Update();
    assert(light.position.x == 103 && Near(light.scale.x - light.scale.y, 0.0375f));
    assert(light.channels.alpha == 245);
}

void TestFan(Fixture& test) {
    test.actor.action = 657;
    test.actor.sequence = 2;
    Object& fan = Hold(test, 857, 1);
    fan.Update();
    assert(fan.position.x == 400 && fan.action_data[0] == 20);
    test.actor.sequence = 3;
    fan.Update();
    assert(!fan.lifetime && fan.sequence_time == 1);
    Object& ray = Hold(test, 857, 2, 0, 0.01f);
    ray.sequence_time = 25;
    ray.Update();
    assert(ray.parameters[1] == 0.02f && ray.channels.alpha == 240);
    Object& orbit = Hold(test, 858, 0, -1);
    orbit.Update();
    assert(orbit.layer == -1 && orbit.position.x == 105.5f && orbit.position.y == 60);
    assert(orbit.collision_limit == 1 && Near(orbit.scale.x, 0.1f));
    orbit.parameters[0] = 89;
    orbit.parameters[1] = 598.5f;
    orbit.Update();
    assert(orbit.action_data[0] == 1 && !orbit.collision_limit && orbit.layer == 1);
    orbit.Update();
    assert(orbit.channels.alpha == 250);
}

void TestTarget(Fixture& test) {
    test.actor.action = 609;
    test.actor.sequence = 3;
    test.actor.action_values[1] = 12;
    Object& mark = Hold(test, 859, 0, 0, 4, 8);
    mark.Update();
    assert(mark.position.x == 400 && mark.position.y == 160 && mark.rotation.z == 20);
    test.actor.sequence = 4;
    mark.Update();
    assert(mark.sequence == 2 && mark.action_data[0] == 1);
    Object& flare = Hold(test, 859, 6);
    flare.Update();
    assert(!flare.lifetime && flare.channels.alpha == 5);
    test.actor.action = 611;
    test.actor.sequence = 0;
    Object& fan = Hold(test, 861, 0);
    fan.Update();
    assert(fan.position.x == 420 && fan.position.y == 60 && fan.channels.alpha == 20);
    test.actor.sequence = 4;
    fan.Update();
    assert(fan.action_data[0] == 1 && fan.channels.alpha == 40);
    fan.Update();
    assert(fan.channels.alpha == 30 && Near(fan.scale.x, 0.99f));
}

void TestStoryTint(Fixture& test) {
    test.actor.action = 711;
    test.actor.sequence = 5;
    Object& tint = Hold(test, 900, 1);
    tint.Update();
    assert(tint.position.x == 420 && tint.position.y == 48 && tint.sequence_time == 1);
    test.actor.sequence = 6;
    tint.Update();
    assert(!tint.lifetime && test.pool.Active().size() == 20 && Last(test).sequence == 13);
    test.actor.action = 710;
    test.actor.sequence = 3;
    Object& swirl = Hold(test, 900, 4);
    swirl.Update();
    assert(swirl.position.x == 400 && swirl.position.y == 60 && swirl.action_data[0] == 20);
}

void TestStoryArcs(Fixture& test) {
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        Object& arc = Hold(test, 900, 5);
        arc.sequence_time = 60 * (level + 1) - 1;
        arc.Update();
        assert(arc.lifetime && arc.position.x == 104);
        arc.Update();
        assert(!arc.lifetime && Last(test).action == 811 && Last(test).sequence == 7);
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    g_Difficulty = -1;
    Object& invalid = Hold(test, 900, 5);
    invalid.sequence_time = 59;
    invalid.Update();
    assert(invalid.lifetime && invalid.position.x == 104);
    invalid.Update();
    assert(!invalid.lifetime);
#endif
    Object& shot = Hold(test, 910, 6);
    shot.sequence_time = 179;
    shot.Update();
    assert(shot.lifetime && Near(shot.speed.x, 3.98f) && shot.speed.y == -0.05f);
    shot.Update();
    assert(!shot.lifetime && Last(test).action == 910 && Last(test).sequence == 13);
}

void TestStoryBox(Fixture& test) {
    test.actor.action = 712;
    test.actor.sequence = 3;
    Object& box = Hold(test, 901, 0, 0, 4, 2);
    box.Update();
    assert(box.parent == &test.actor && box.extra_box && Near(box.scale.x, 0.3f));
    assert(box.extra_box->box.x1 == -19 && box.extra_box->box.x2 == 19);
    assert(box.extra_box->box.y1 == -19 && box.extra_box->box.y2 == 19);
    assert(test.pool.Active().size() == 3 && Last(test).action == 901 && Last(test).sequence == 1);
    test.actor.sequence = 4;
    box.Update();
    assert(box.action_data[0] == 1 && Near(box.scale.x, 0.35f) && box.channels.alpha == 235);
    test.actor.action = 0;
    box.Update();
    assert(!box.lifetime && box.sequence_time == 2);
}

void TestParticles(Fixture& test) {
    Object& particle = Hold(test, 970, 0);
    particle.channels.alpha = 241;
    particle.Update();
    assert(particle.action_data[0] == 2 && particle.action_data[1] == 1);
    assert(Near(particle.position.x, 423.8f) && particle.position.y == 48);
    assert(particle.channels.alpha == 250);
    particle.channels.alpha = 5;
    particle.Update();
    assert(!particle.lifetime && particle.sequence_time == 1);
    Object& emitter = Hold(test, 980, 0, 0, 2);
    emitter.Update();
    assert(Last(test).action == 980 && Last(test).sequence == 1);
    emitter.Update();
    emitter.Update();
    assert(!emitter.lifetime && emitter.sequence_time == 3);
}

void TestGlow(Fixture& test) {
    test.actor.action = 301;
    Object& glow = Hold(test, 989, 0, 20, 50);
    Object& halo = Last(test);
    assert(halo.linked_parent == &glow && halo.sequence == 1);
    halo.duration = 1000;
    glow.Update();
    halo.Update();
    assert(glow.channels.blue == 5 && halo.channels.alpha == 5);
    assert(halo.position.x == 420 && halo.position.y == 110 && Near(halo.scale.x, 0.998f));
    test.actor.hit_stop = 1;
    glow.sequence_time = 120;
    glow.Update();
    assert(glow.sequence == 0 && glow.sequence_time == 120);
    test.actor.hit_stop = 0;
    glow.Update();
    assert(glow.sequence == 2 && Last(test).sequence == 3 && Last(test).linked_parent == &glow);
    halo.Update();
    assert(!halo.lifetime);
    Last(test).Update();
    assert(Last(test).channels.alpha == 250 && Near(Last(test).scale.y, 1.1f));
    glow.Update();
    assert(glow.channels.alpha == 245 && glow.channels.red == 245);
}

void TestGuard(Fixture& test) {
    test.actor.action = 731;
    test.actor.sequence = 2;
    Object& aura = Hold(test, 990, 0);
    aura.Update();
    assert(aura.lifetime && aura.position.x == 318 && aura.position.y == 192);
    test.actor.sequence = 3;
    aura.Update();
    assert(!aura.lifetime && aura.sequence_time == 1);
    test.actor.action = 158;
    test.actor.guard_effect_active = 1;
    Object& guard = Hold(test, 998, 0);
    guard.Update();
    assert(guard.position.x == 457 && guard.position.y == 160 && guard.rotation.z == -10);
    test.actor.action = 0;
    guard.Update();
    assert(guard.action_data[0] == 1 && !test.actor.guard_effect_active);
    guard.Update();
    assert(guard.channels.alpha == 245 && guard.rotation.z == -30);
}

void TestCarry(Fixture& test) {
    Object& carry = Hold(test, 999, 0);
    carry.duration = 1;
    carry.Update();
    assert(test.actor.position.x == 100 && carry.sequence == 1 && carry.gravity.y == 0.2f);
    carry.duration = 1000;
    carry.Update();
    assert(carry.position.x == 115 && Near(carry.position.y, 74.8f));
    carry.position.x = 1481;
    carry.Update();
    assert(!carry.lifetime && test.actor.position.x == 1481 && carry.sequence_time == 1);
    Object& fragment = Hold(test, 999, 4, 2, -4);
    fragment.Update();
    assert(fragment.position.x == 102 && fragment.position.y == 56 && test.actor.position.x == 1481);
}

void Run(void (*check)(Fixture&)) {
    Fixture test(kMeirin, 20);
    test.actor.action = 0;
    test.actor.sequence = test.actor.frame = test.actor.frame_time = 0;
    test.actor.sequence_time = test.actor.hit_stop = test.actor.time_stop = 0;
    CharacterFrameData point;
    point.effect_x = 20;
    point.effect_y = 12;
    point.secondary_effect_x = 32;
    point.secondary_effect_y = -20;
    test.actor.attack_frame = &point;
    test.actor.direction = 1;
    test.actor.position.x = 400;
    test.actor.position.y = 60;
    test.actor.hp = 1000;
    g_Camera.left = 0;
    g_Camera.right = 1280;
    g_Camera.top = 960;
    check(test);
    test.pool.ClearObjects();
    test.actor.attack_frame = 0;
}

} // namespace

int main() {
    Run(TestPalmShot);
    Run(TestArcs);
    Run(TestGreenShot);
    Run(TestSwirl);
    Run(TestTrail);
    Run(TestSkillSwirl);
    Run(TestTint);
    Run(TestRising);
    Run(TestFalling);
    Run(TestOverlay);
    Run(TestRing);
    Run(TestFloor);
    Run(TestSparks);
    Run(TestDash);
    Run(TestHands);
    Run(TestCharge);
    Run(TestFragments);
    Run(TestImpact);
    Run(TestAura);
    Run(TestBurst);
    Run(TestLargeBurst);
    Run(TestTilt);
    Run(TestSpellArcs);
    Run(TestFan);
    Run(TestTarget);
    Run(TestStoryTint);
    Run(TestStoryArcs);
    Run(TestStoryBox);
    Run(TestParticles);
    Run(TestGlow);
    Run(TestGuard);
    Run(TestCarry);
    return 0;
}
