#include "object_setup_fixture.h"
#include "battle/battle_manager.h"
#include "fighters/tenshi.h"

CBattleManagerBase* g_BattleManager;
void CBattleManagerBase::ApplyDamage(AttackObject*, Character*, int, int, short, bool) {
    assert(false);
}

template CHandleManagerEx<TenshiObject>::~CHandleManagerEx();
void Tenshi::Update() { assert(false); }
void Tenshi::InitializeAction() { assert(false); }
void Tenshi::HandleInput() { assert(false); }
void Tenshi::CpuInput() { assert(false); }
void Tenshi::StoryInput() { assert(false); }
bool Tenshi::HandleCustomEvent(int) { assert(false); return false; }

namespace {

typedef ObjectFixture<Tenshi, TenshiObject> Fixture;
typedef TenshiObject Object;

Object& Hold(Fixture& test, short action, int sequence, float angle = 0,
             float speed = 4, float extra = 0, float last = 0) {
    float args[] = {angle, speed, static_cast<float>(sequence), extra, last};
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

void TestNormalShot(Fixture& test) {
    Object& shot = Hold(test, 800, 0);
    shot.Update();
    assert(test.pool.Active().size() == 3 && shot.position.x == 104);
    shot.collision = Object::kHitContact;
    shot.Update();
    assert(shot.sequence == 1 && shot.speed.x <= -2 && shot.speed.x >= -6.9f);
    assert(shot.speed.y >= 4 && shot.speed.y <= 8.9f && shot.position.x == 104);
    Object& spin = Hold(test, 800, 1);
    spin.channels.alpha = 10;
    spin.Update();
    assert(!spin.lifetime && spin.rotation.z == 12 && !spin.sequence_time);
    Object& charged = Hold(test, 800, 4);
    charged.Update();
    assert(charged.position.x == 104 && charged.parameters[1] == 6);
    charged.collision = Object::kClashLost;
    charged.Update();
    assert(!charged.lifetime && charged.sequence == 7);
    assert(test.pool.Active().size() == 13);
}

void TestRing(Fixture& test) {
    test.actor.action = 410;
    Object& ring = Hold(test, 801, 4, 0, 2);
    ring.Update();
    assert(ring.action_data[0] == 1 && !ring.parameters[1]);
    assert(test.pool.Active().size() == 21 && !ring.sequence_time);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    for (int i = 0; i < 10; ++i) {
        CharacterObject& streak = **++it;
        CharacterObject& flash = **++it;
        assert(streak.sequence == 0 && flash.sequence == 2);
        assert(streak.position.x == flash.position.x && streak.position.y == flash.position.y);
        assert(streak.layer == (i > 2 && i < 7 ? 1 : -1));
    }
    test.actor.action = 0;
    ring.Update();
    assert(ring.action_data[0] == 2 && !ring.sequence_time);
    Object& hit = Hold(test, 801, 0);
    hit.collision_limit = 0;
    hit.Update();
    assert(!hit.lifetime && test.pool.Active().size() == 30);
    assert(Last(test).sequence == 3);
}

void TestGroundWave(Fixture& test) {
    const int times[] = {20, 20, 25, 25, 35};
    for (int i = 0; i < 5; ++i) {
        test.actor.skill_levels[0] = static_cast<char>(i);
        Object& wave = Hold(test, 810, 0);
        wave.Update();
        assert(test.pool.Active().size() == 13 && wave.position.x == 104);
        wave.sequence_time = times[i] - 1;
        wave.Update();
        assert(wave.lifetime && wave.position.x == 108);
        wave.Update();
        assert(!wave.lifetime && wave.position.x == 108);
        test.pool.ClearObjects();
    }
    Object& trail = Hold(test, 810, 1);
    trail.sequence_time = 20;
    trail.channels.alpha = 4;
    trail.Update();
    assert(!trail.lifetime && trail.sequence_time == 21);
    assert(trail.position.x == 103.5f && trail.position.y == 59.75f);
    Object& spell = Hold(test, 850, 0);
    spell.position.x = 1240;
    spell.Update();
    assert(spell.position.x == 1240 && test.pool.Active().size() == 14);
}

void TestQuake(Fixture& test) {
    Object& piece = Hold(test, 811, 2);
    piece.position.y = 0;
    piece.speed.y = -1.75f;
    piece.Update();
    assert(piece.position.y == 1.5f && piece.channels.alpha == 240);
    Object& quake = Hold(test, 811, 7);
    quake.sequence_time = 59;
    quake.Update();
    assert(quake.lifetime && quake.sequence_time == 60);
    quake.Update();
    assert(!quake.lifetime && test.pool.Active().size() == 56);
    assert(Last(test).sequence == 4 && g_Camera.shake_amplitude == 10);
}

void TestKeystone(Fixture& test) {
    test.actor.skill_levels[8] = 4;
    Object& stone = Hold(test, 812, 0, 0, 0.4f);
    stone.Update();
    assert(stone.action_data[0] == 1 && stone.collision_limit == 5);
    assert(stone.parameters[1] == 0 && Last(test).sequence == 2);
    stone.Update();
    assert(stone.parameters[1] == 0.75f && stone.position.x > 100);
    test.actor.attack_frame->unknown_a0[0] = 1;
    stone.Update();
    assert(!stone.lifetime && stone.sequence_time == 2);
}

void TestSink(Fixture& test) {
    test.actor.skill_levels[1] = 2;
    Object& stone = Hold(test, 815, 0);
    stone.position.y = 0;
    stone.Update();
    assert(stone.sequence == 5 && stone.position.y == 0 && !stone.speed.y);
    assert(test.pool.Active().size() == 9 && Last(test).sequence == 4);
    stone.duration = 1000;
    stone.sequence_time = 119;
    stone.Update();
    assert(stone.sequence == 5 && stone.sequence_time == 120);
    stone.Update();
    assert(stone.sequence == 7 && !stone.sequence_time);
    stone.Update();
    assert(stone.position.y == -1 && stone.channels.alpha == 245);
}

void TestOrbit(Fixture& test) {
    test.actor.unknown_91a = 1;
    test.actor.unknown_91c = 1;
    test.actor.unknown_920[0] = 2;
    Object& stone = Hold(test, 816, 0, 3);
    stone.Update();
    assert(stone.sequence == 1 && stone.parameters[1] == 15 && stone.collision_limit == 1);
    assert(stone.channels.alpha == 255 && test.actor.unknown_920[0] == 1);
    test.actor.unknown_91a = 0;
    Object& fragment = Hold(test, 816, 0);
    fragment.Update();
    assert(!fragment.lifetime && test.actor.unknown_920[0] == 0);
    assert(test.pool.Active().size() == 9 && Last(test).sequence == 4);
}

void TestPillar(Fixture& test) {
    test.actor.action = 530;
    Object& stone = Hold(test, 817, 1);
    stone.Update();
    assert(stone.position.x == 196 && Near(stone.position.y, 56.4f));
    assert(stone.mask->position.x == 100);
    test.actor.frame = 10;
    stone.Update();
    assert(stone.sequence == 4 && stone.parameters[0] == 70 && stone.parameters[1] == 40);
    stone.position.y = 0;
    stone.Update();
    assert(stone.sequence == 5 && stone.position.y == 0 && !stone.speed.x);
    assert(stone.linked_children.size() == 1 && test.pool.Active().size() == 12);
}

void TestBeamPair(Fixture& test) {
    test.actor.action = 540;
    test.actor.skill_levels[2] = 4;
    Object& source = Hold(test, 820, 3, 0, 2, 8);
    source.Update();
    assert(source.action_data[0] == 1 && !source.sequence_time && !source.linked_children.size());
    source.Update();
    assert(source.action_values[2] == 17 && source.linked_children.size() == 2);
    assert(source.linked_children.front()->layer == -1 && source.linked_children.back()->layer == 1);
    assert(source.linked_children.front()->sequence == 5 && test.pool.Active().size() == 5);
    test.actor.sequence = 4;
    source.Update();
    assert(source.action_data[0] == 2 && source.sequence_time == 1);
    source.Update();
    assert(source.channels.alpha == 245 && source.sequence_time == 2);
}

void TestSpreadRing(Fixture& test) {
    test.actor.action = 545;
    Object& ring = Hold(test, 821, 9, 0, 1, 10);
    ring.Update();
    assert(ring.position.x == 400 && ring.position.y == 285);
    assert(ring.action_values[0] == 25 && ring.action_values[1] == 12.75f);
    test.actor.sequence = 2;
    ring.Update();
    assert(ring.sequence == 10 && ring.action_values[2] == -90 && !ring.sequence_time);
    ring.duration = 1000;
    ring.Update();
    assert(ring.action_values[2] == -67.5f);
    test.actor.action = 0;
    Object& loose = Hold(test, 821, 1);
    loose.Update();
    assert(!loose.lifetime && test.pool.Active().size() == 17 && Last(test).sequence == 6);
}

void TestWind(Fixture& test) {
    Object& wind = Hold(test, 822, 2, 0, 1, 10);
    wind.sequence_time = 9;
    wind.Update();
    assert(wind.position.x == 101 && wind.parameters[1] == 1 && wind.sequence == 2);
    wind.Update();
    assert(wind.position.x == 101 && wind.sequence == 3 && !wind.sequence_time);
    const int active[] = {9, 10, 11, 12, 13};
    for (int i = 0; i < 5; ++i) {
        Object& strike = Hold(test, 822, active[i], 0, 5, 2);
        strike.sequence_time = 2;
        strike.Update();
        assert(strike.action_data[0] && !strike.collision_limit && strike.position.x == 105);
        strike.Update();
        assert(Near(strike.position.x, 109.6f) && strike.channels.alpha == 240);
        assert(Near(strike.scale.x, 0.97f));
    }
}

void TestSkillTrails(Fixture& test) {
    Object& dust = Hold(test, 825, 0);
    dust.Update();
    assert(Near(dust.position.x, 103.92f) && !dust.sequence_time && dust.channels.alpha == 247);
    dust.collision = Object::kClashCanceled;
    dust.Update();
    assert(!dust.lifetime && !dust.sequence_time);
    Object& smoke = Hold(test, 827, 0, -90, 10);
    smoke.Update();
    assert(smoke.position.y == 62 && smoke.channels.alpha == 250 && smoke.sequence_time == 1);
}

void TestFlash(Fixture& test) {
    test.actor.action = 528;
    test.actor.frame = 12;
    Object& flash = Hold(test, 848, 2);
    flash.Update();
    assert(flash.position.x == 400 && flash.position.y == 60);
    assert(flash.action_data[0] == 0 && Near(flash.scale.x, 0.15f));
    test.actor.frame = 13;
    test.actor.hit_stop = 1;
    flash.Update();
    assert(flash.action_data[0] == 1 && flash.sequence_time == 1);
    flash.Update();
    assert(flash.channels.alpha == 245 && flash.sequence_time == 1);
    test.actor.hit_stop = 0;
    test.actor.action = 307;
    test.actor.frame = 1;
    Object& dash = Hold(test, 848, 0, 345, 8);
    dash.Update();
    assert(dash.position.x == 408 && dash.position.y == 162 && dash.layer == -1);
    test.actor.hit_stop = 1;
    dash.Update();
    assert(!dash.action_values[0] && dash.sequence_time == 1);
}

void TestFlare(Fixture& test) {
    Object& moving = Hold(test, 851, 0, 0, 4);
    moving.sequence_time = 5;
    moving.Update();
    assert(test.pool.Active().size() == 2 && Last(test).sequence == 0);
    assert(Near(Last(test).parameters[1], 3.4f));
    Object& fading = Hold(test, 851, 0, 0, 0.1f);
    fading.sequence_time = 5;
    fading.Update();
    assert(test.pool.Active().size() == 19 && Last(test).sequence == 5);
    Object& trail = Hold(test, 852, 1, 0, 0.5f);
    trail.Update();
    assert(trail.position.x == 100.5f && trail.parameters[1] == 0.5f);
    assert(trail.channels.alpha == 250 && trail.sequence_time == 1);
    test.actor.action = 602;
    Object& mark = Hold(test, 852, 4);
    mark.Update();
    assert(mark.lifetime && mark.position.x == 400);
    test.actor.sequence = 2;
    mark.Update();
    assert(!mark.lifetime && mark.sequence_time == 1);
}

void TestQuakeSpell(Fixture& test) {
    test.actor.position.y = 0;
    Object& quake = Hold(test, 853, 0);
    quake.sequence_time = 120;
    quake.Update();
    assert(g_Camera.shake_amplitude == 3);
    quake.sequence_time = 420;
    quake.Update();
    assert(g_Camera.shake_amplitude == 10 && test.pool.Active().size() == 56);
    quake.sequence_time = 430;
    quake.Update();
    assert(Last(test).sequence == 6 && test.pool.Active().size() == 57);
    quake.sequence_time = 520;
    quake.Update();
    assert(!quake.lifetime && test.pool.Active().size() == 112 && g_Camera.shake_amplitude == 20);
}

void TestBeamSpark(Fixture& test) {
    Object& streak = Hold(test, 854, 2);
    streak.action_values[0] = 0.25f;
    streak.sequence_time = 10;
    streak.Update();
    assert(streak.scale.x == 1.25f && streak.scale.y == 1.25f && streak.channels.alpha == 245);
    assert(Near(streak.action_values[0], 0.225f));
    Object& beam = Hold(test, 854, 6);
    beam.Update();
    assert(test.pool.Active().size() == 5 && Last(test).sequence == 8);
    assert(beam.position.y == 60 && beam.sequence_time == 1);
}

void TestRockShower(Fixture& test) {
    test.actor.action = 605;
    Object& falling = Hold(test, 855, 0);
    falling.Update();
    assert(falling.position.x == 400 && falling.position.y == 60 && falling.sequence_time == 1);
    test.actor.sequence = 4;
    falling.Update();
    assert(falling.sequence == 1 && !falling.sequence_time);
    test.actor.frame = 3;
    falling.Update();
    assert(!falling.lifetime && test.pool.Active().size() == 25 && Last(test).sequence == 4);
    test.actor.unknown_920[1] = 1;
    Object& halo = Hold(test, 856, 0);
    halo.Update();
    assert(halo.lifetime && halo.position.x == 400 && halo.position.y == 60);
    test.actor.unknown_920[1] = 0;
    halo.Update();
    assert(!halo.lifetime);
}

void TestBeamContact(Fixture& test) {
    test.actor.action = 607;
    test.actor.sequence = 1;
    Object& beam = Hold(test, 857, 3);
    beam.Update();
    assert(beam.position.x == 490 && beam.position.y == 190 && Last(test).sequence == 1);
    test.actor.sequence = 2;
    beam.Update();
    assert(beam.action_data[0] == 1 && beam.sequence_time == 1);
    beam.Update();
    assert(!beam.collision_limit && Near(beam.scale.y, 1.94f) && beam.channels.alpha == 245);
    test.actor.action = 608;
    Object& glow = Hold(test, 858, 2);
    glow.Update();
    assert(glow.position.x == 400 && glow.position.y == 60 && glow.lifetime);
    test.actor.sequence = 1;
    Object& blink = Hold(test, 858, 0);
    blink.duration = 1;
    blink.Update();
    assert(!blink.lifetime && blink.sequence == 1);
}

void TestHalo(Fixture& test) {
    Object& halo = Hold(test, 859, 0);
    halo.Update();
    assert(halo.position.x == 104 && Near(halo.position.y, 60.1f));
    assert(test.pool.Active().size() == 2 && Last(test).sequence == 1);
    halo.collision = Object::kClashLost;
    halo.Update();
    assert(halo.action_data[0] && halo.sequence_time == 1 && test.pool.Active().size() == 4);
    halo.Update();
    assert(halo.channels.alpha == 235 && halo.sequence_time == 2);
}

void TestOrb(Fixture& test) {
    Object& orb = Hold(test, 900, 0);
    orb.sequence_time = 20;
    orb.Update();
    assert(orb.action_data[0] == 1 && orb.sequence_time == 1);
    assert(orb.speed.x > 14 && orb.speed.x < 39 && Near(orb.position.x, 100 + orb.speed.x));
    assert(orb.collision_limit == 1 && test.pool.Active().size() == 2);
    orb.position.x = 1221;
    orb.Update();
    assert(orb.speed.x == 0 && orb.speed.y > 14 && orb.position.y > 74);
    test.actor.hp = 0;
    orb.Update();
    assert(orb.action_data[0] == 3 && orb.channels.alpha == 30);
}

void TestOrbDifficulty(Fixture& test) {
    const int counts[] = {0, 10, 12, 16};
    const int limits[] = {0, 2, 4, 5};
    const int durations[] = {60, 180, 240, 300};
    for (int i = 1; i <= 3; ++i) {
        g_Difficulty = i;
        Object& orb = Hold(test, 900, 0);
        orb.action_data[0] = 2;
        orb.sequence_time = 59;
        orb.Update();
        assert(test.pool.Active().size() == 1 && !orb.action_data[2]);
        orb.Update();
        assert(test.pool.Active().size() == counts[i] + 2 && orb.action_data[2] == 1);
        assert(Last(test).sequence == 2 && Last(test).action == 900);
        orb.action_data[2] = static_cast<short>(limits[i]);
        orb.sequence_time = durations[i];
        orb.Update();
        assert(test.pool.Active().size() == counts[i] + 2 && orb.action_data[0] == 3);
        test.pool.ClearObjects();
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    for (int easy = -1; easy <= 0; ++easy) {
        g_Difficulty = easy;
        Object& orb = Hold(test, 900, 0);
        orb.action_data[0] = 2;
        orb.sequence_time = 59;
        orb.Update();
        assert(orb.action_data[0] == 2);
        orb.Update();
        assert(orb.action_data[0] == 3 && test.pool.Active().size() == 1);
        test.pool.ClearObjects();
    }
#endif
}

void TestSword(Fixture& test) {
    Object& sword = Hold(test, 920, 1, 11, 10);
    sword.Update();
    assert(sword.position.y == 69 && test.actor.unknown_8b0[11] == 100);
    assert(test.actor.unknown_8e0[11] == 60);
    sword.speed.y = 0.05f;
    sword.Update();
    assert(sword.sequence == 2 && !sword.collision_limit && !sword.speed.y);
    sword.duration = 1000;
    sword.Update();
    assert(test.actor.unknown_8e0[11] == 69);
    Object& shot = Hold(test, 920, 4);
    shot.position.x = 201;
    shot.position.y = 69;
    shot.speed.x = -1;
    shot.Update();
    assert(shot.lifetime && shot.position.x == 200);
    shot.Update();
    assert(!shot.lifetime && test.pool.Active().size() == 6 && Last(test).sequence == 6);
    sword.sequence_time = 150;
    sword.Update();
    assert(sword.sequence == 3 && test.actor.unknown_8b0[11] == -1 && test.actor.unknown_8e0[11] == -1);
}

void TestSwordCircle(Fixture& test) {
    test.actor.action = 731;
    test.actor.sequence = 1;
    const int intervals[] = {10, 4, 2, 1};
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        Object& source = Hold(test, 920, 8);
        source.frame = 1;
        source.sequence_time = intervals[i];
        source.Update();
        assert(Last(test).sequence == 4 && test.pool.Active().size() == 2);
        source.Update();
        assert(test.pool.Active().size() == (i == 3 ? 3 : 2));
        test.pool.ClearObjects();
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    g_Difficulty = 4;
    Object& source = Hold(test, 920, 8);
    source.frame = 1;
    source.sequence_time = 9;
    source.Update();
    assert(test.pool.Active().size() == 1);
    source.Update();
    assert(Last(test).sequence == 4);
#endif
}

void TestSwordLanding(Fixture& test) {
    test.actor.unknown_910 = 11;
    Object& sword = Hold(test, 920, 9, 90, 10);
    Object& shadow = *sword.linked_children.front();
    shadow.duration = 1000;
    shadow.Update();
    assert(shadow.position.y == 0 && shadow.channels.alpha == 195);
    sword.position.y = 10;
    sword.Update();
    assert(!sword.position.y && sword.action_data[0] == 2 && !sword.speed.y && !sword.sequence_time);
    assert(Last(test).sequence == 1 && Last(test).action_data[0] == 11 && !test.actor.unknown_910);
    shadow.Update();
    assert(shadow.action_data[0] == 1 && shadow.channels.alpha == 255);
    shadow.Update();
    assert(shadow.channels.alpha == 245);
}

void TestStormBurst(Fixture& test) {
    Object& drop = Hold(test, 930, 0);
    drop.position.y = 0;
    drop.Update();
    assert(!drop.lifetime && test.pool.Active().size() == 12);
    assert(Last(test).action == 930 && Last(test).sequence == 2);
    Object& flash = Hold(test, 930, 1);
    flash.channels.alpha = 5;
    flash.Update();
    assert(flash.lifetime && !flash.channels.alpha && flash.channels.green == 250);
    flash.Update();
    assert(!flash.lifetime && flash.sequence_time == 1);
}

void TestStormSource(Fixture& test) {
    test.actor.action = 750;
    const int bursts[] = {1, 3, 4, 5};
    const int durations[] = {180, 300, 360, 360};
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        Object& source = Hold(test, 940, 0);
        test.actor.action_data[4] = 2;
        test.actor.action_data[1] = 0;
        source.Update();
        Object& circle = Last(test);
        assert(source.position.x == 458 && source.position.y == 167 && source.sequence_time == 1);
        assert(circle.sequence == 14 && circle.linked_parent == &source && circle.parameters[3] == bursts[i]);
        source.Update();
        assert(source.linked_children.size() == 1 && source.rotation.z == -46);
        test.actor.action_data[4] = 3;
        test.actor.action_data[1] = 0;
        source.Update();
        Object& spiral = Last(test);
        assert(spiral.sequence == 15 && spiral.parameters[3] == 100 && spiral.parameters[4] == durations[i]);
        assert(test.actor.action_data[1] == 1 && spiral.linked_parent == &source);
        test.pool.ClearObjects();
    }
}

void TestStormSpiral(Fixture& test) {
    test.actor.action = 750;
    const int intervals[] = {20, 10, 6, 4};
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        test.actor.action_data[4] = 3;
        test.actor.action_data[1] = 0;
        Object& source = Hold(test, 940, 0);
        source.Update();
        Object& spiral = Last(test);
        spiral.duration = 1000;
        spiral.sequence_time = intervals[i] - 1;
        spiral.Update();
        assert(test.pool.Active().size() == 2 && spiral.parameters[3] == 100);
        spiral.Update();
        assert(test.pool.Active().size() == 10 && spiral.parameters[3] == 106);
        assert(spiral.linked_children.size() == 4 && Last(test).sequence == 6);
        spiral.sequence_time = static_cast<int>(spiral.parameters[4]);
        spiral.Update();
        assert(!spiral.lifetime && test.pool.Active().size() == 10);
        test.pool.ClearObjects();
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    g_Difficulty = -1;
    test.actor.action_data[4] = 3;
    test.actor.action_data[1] = 0;
    Object& source = Hold(test, 940, 0);
    source.Update();
    Object& spiral = Last(test);
    assert(spiral.parameters[4] == 180);
    spiral.duration = 1000;
    spiral.sequence_time = 19;
    spiral.Update();
    assert(spiral.linked_children.empty());
    spiral.Update();
    assert(spiral.linked_children.size() == 4);
    test.actor.action_data[4] = 2;
    test.actor.action_data[1] = 0;
    source.Update();
    assert(Last(test).sequence == 14 && Last(test).parameters[3] == 1);
#endif
}

void TestStormCircle(Fixture& test) {
    test.actor.action = 750;
    test.actor.action_data[4] = 2;
    test.actor.action_data[1] = 0;
    Object& source = Hold(test, 940, 0);
    source.Update();
    Object& circle = Last(test);
    circle.duration = 1000;
    circle.Update();
    assert(circle.action_values[0] == 1 && circle.action_values[1] == 337.5f);
    assert(test.pool.Active().size() == 34 && Last(test).sequence == 5);
    circle.sequence_time = 10;
    circle.Update();
    assert(circle.action_values[0] == 2 && test.pool.Active().size() == 66);
    circle.sequence_time = 20;
    circle.Update();
    assert(!circle.lifetime && test.pool.Active().size() == 66);
}

void TestRisingColumns(Fixture& test) {
    test.actor.unknown_918 = true;
    test.actor.unknown_914 = 32;
    test.actor.unknown_890[2] = 200;
    Object& column = Hold(test, 960, 2);
    column.Update();
    assert(column.position.x == 400 && column.speed.y == 60 && column.position.y == 120);
    assert(column.mask->position.y == -32 && column.collision_limit == 1);
    assert(g_GroundHeight[319] == 0 && g_GroundHeight[320] == 60);
    assert(g_GroundHeight[479] == 60 && g_GroundHeight[480] == 0);
    assert(test.pool.Active().size() == 9 && Last(test).sequence == 4);
    column.position.y = 199;
    column.Update();
    assert(!column.collision_limit && !column.speed.y && !column.action_data[0]);
    assert(column.position.y == 200 && g_GroundHeight[320] == 200);
    test.actor.unknown_890[2] = 0;
    column.Update();
    assert(!column.collision_limit && column.speed.y == -60 && column.position.y == 140);
    assert(test.pool.Active().size() == 17);
    Object& drop = Hold(test, 961, 2);
    drop.Update();
    assert(drop.collision_limit == 1 && drop.position.y == 30);
    drop.position.y = 1;
    drop.Update();
    assert(!drop.collision_limit && !drop.channels.alpha && !drop.position.y);
}

void TestFallingColumns(Fixture& test) {
    Object& column = Hold(test, 961, 7);
    column.speed.y = 3;
    column.Update();
    assert(test.actor.unknown_890[7] == 60 && column.position.y == 59.75f);
    assert(g_GroundHeight[1119] == 0 && g_GroundHeight[1120] == 60 && g_GroundHeight[1279] == 60);
    column.position.y = 0;
    column.Update();
    assert(!column.lifetime && g_GroundHeight[1279] == 0);
    test.actor.cards = 1;
    test.actor.hand.resize(1);
    test.actor.hand[0].id = 16;
    g_StageId = 5;
    Object& retained = Hold(test, 960, 0);
    retained.position.y = 0;
    retained.Update();
    assert(retained.lifetime && retained.action_data[4] == 1 && !retained.sequence_time);
    test.actor.action = 99;
    test.actor.sequence = 5;
    retained.Update();
    assert(!retained.lifetime);
    test.actor.hand[0].id = 20;
    Object& expired = Hold(test, 960, 0);
    expired.position.y = 0;
    expired.Update();
    assert(!expired.lifetime && !expired.action_data[4]);
    test.actor.hand.clear();
    test.actor.cards = 0;
}

void TestColumnTint(Fixture& test) {
    test.actor.action = 99;
    test.actor.action_data[0] = 0;
    test.actor.unknown_890[3] = 36;
    g_VisibleWeather = 19;
    g_StageId = 6;
    Object& column = Hold(test, 962, 3);
    column.Update();
    assert(column.position.x == 560 && column.position.y == 36);
    assert(column.channels.red == 133 && column.channels.green == 133 && column.mask);
    assert(test.pool.Active().size() == 10 && g_GroundHeight[639] == 36);
    g_StageId = 5;
    column.Update();
    assert(column.channels.red == 128 && column.channels.green == 128);
    test.actor.action = 0;
    column.Update();
    assert(!column.mask && column.action_data[1] == 1);
    Object& beyond = Hold(test, 961, 8);
    beyond.speed.y = 2;
    beyond.Update();
    assert(beyond.position.y == 62 && !beyond.mask);
}

void TestParticles(Fixture& test) {
    Object& emitter = Hold(test, 980, 0, 0, 1);
    emitter.Update();
    assert(test.pool.Active().size() == 2 && Last(test).sequence == 1);
    emitter.Update();
    assert(!emitter.lifetime && emitter.sequence_time == 2);
}

void TestDroppedStone(Fixture& test) {
    Object& stone = Hold(test, 997, 0);
    stone.position.x = 1281;
    stone.Update();
    assert(stone.speed.x == -5 && stone.position.x == 1276 && stone.position.y == 79.75f);
    assert(stone.center.x == 3 && stone.center.y == 45 && stone.rotation.z == -48);
    stone.position.y = 0;
    stone.Update();
    assert(stone.sequence == 1 && !stone.speed.x && !stone.speed.y && !stone.rotation.z);
    assert(test.actor.unknown_92e == 2);
    test.actor.action_data[1] = 3;
    Object& emitter = Hold(test, 997, 2);
    emitter.Update();
    assert(emitter.position.y == 0 && Last(test).sequence == 4 && Last(test).linked_parent == &emitter);
    test.actor.action = 750;
    Last(test).Update();
    emitter.Update();
    assert(!Last(test).lifetime && !emitter.lifetime);
}

void TestGuard(Fixture& test) {
    test.actor.action = 154;
    test.actor.guard_effect_active = 1;
    Object& guard = Hold(test, 998, 0);
    guard.Update();
    assert(guard.position.x == 457 && guard.position.y == 120);
    test.actor.action = 153;
    guard.Update();
    assert(guard.position.y == 154);
    test.actor.action = 158;
    guard.Update();
    assert(guard.position.y == 160);
    test.actor.action = 0;
    guard.Update();
    assert(guard.sequence == 1 && !test.actor.guard_effect_active && guard.channels.alpha == 245);
}

void Run(void (*check)(Fixture&)) {
    Fixture test(kTenshi, 20);
    test.actor.action = 0;
    test.actor.unknown_910 = test.actor.unknown_914 = 0;
    test.actor.unknown_918 = false;
    test.actor.unknown_91a = test.actor.unknown_91c = test.actor.unknown_92e = 0;
    std::fill(test.actor.unknown_890, test.actor.unknown_890 + 8, 0.0f);
    std::fill(test.actor.unknown_8b0, test.actor.unknown_8b0 + 12, 0.0f);
    std::fill(test.actor.unknown_8e0, test.actor.unknown_8e0 + 12, 0.0f);
    std::fill(test.actor.unknown_920, test.actor.unknown_920 + 3, 0);
    g_StageId = 0;
    test.actor.sequence = test.actor.frame = test.actor.frame_time = 0;
    test.actor.sequence_time = test.actor.hit_stop = test.actor.time_stop = 0;
    CharacterFrameData point;
    point.unknown_a0[0] = point.unknown_a0[1] = 0;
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
    g_StageId = 0;
    test.pool.ClearObjects();
    test.actor.attack_frame = 0;
}

} // namespace

int main() {
    Run(TestNormalShot);
    Run(TestRing);
    Run(TestGroundWave);
    Run(TestQuake);
    Run(TestKeystone);
    Run(TestSink);
    Run(TestOrbit);
    Run(TestPillar);
    Run(TestBeamPair);
    Run(TestSpreadRing);
    Run(TestWind);
    Run(TestSkillTrails);
    Run(TestFlash);
    Run(TestFlare);
    Run(TestQuakeSpell);
    Run(TestBeamSpark);
    Run(TestRockShower);
    Run(TestBeamContact);
    Run(TestHalo);
    Run(TestOrb);
    Run(TestOrbDifficulty);
    Run(TestSword);
    Run(TestSwordCircle);
    Run(TestSwordLanding);
    Run(TestStormBurst);
    Run(TestStormSource);
    Run(TestStormSpiral);
    Run(TestStormCircle);
    Run(TestRisingColumns);
    Run(TestFallingColumns);
    Run(TestColumnTint);
    Run(TestParticles);
    Run(TestDroppedStone);
    Run(TestGuard);
    return 0;
}
