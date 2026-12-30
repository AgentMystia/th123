#include "object_setup_fixture.h"
#include "battle/battle_manager.h"
#include "fighters/namazu.h"

#include <list>

CBattleManagerBase* g_BattleManager;
void CBattleManagerBase::ApplyDamage(AttackObject*, Character*, int, int, short, bool) {
    assert(false);
}

template CHandleManagerEx<NamazuObject>::~CHandleManagerEx();
void Namazu::Update() { assert(false); }
void Namazu::InitializeAction() { assert(false); }
void Namazu::HandleInput() { assert(false); }
void Namazu::CpuInput() { assert(false); }
void Namazu::StoryInput() { assert(false); }
bool Namazu::HandleCustomEvent(int) { assert(false); return false; }

namespace {

typedef ObjectFixture<Namazu, NamazuObject> Fixture;
typedef NamazuObject Object;

Object& Hold(Fixture& test, short action, int sequence, float angle = 0,
             float speed = 4, float time = 120) {
    float args[] = {angle, speed, static_cast<float>(sequence), time};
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

void TestRock(Fixture& test) {
    Object& rock = Hold(test, 800, 2);
    Object& light = Last(test);
    assert(light.sequence == 10 && light.linked_parent == &rock);
    light.duration = 1000;
    rock.Update();
    assert(Near(rock.position.x, 104.2f) && Near(rock.scale.x, 0.12f));
    light.Update();
    assert(Near(light.position.x, 108.4f) && light.position.y == 60);
    assert(light.scale.x == 1 && light.scale.y == 1);
    rock.sequence_time = 119;
    rock.Update();
    assert(rock.sequence_time == 120 && rock.lifetime == 1);
    rock.Update();
    assert(!rock.lifetime && test.pool.Active().size() == 6);
    assert(Last(test).sequence == 6 && Last(test).layer == 1);
    Object& slow = Hold(test, 800, 13);
    slow.sequence_time = 60;
    slow.Update();
    assert(!slow.lifetime && test.pool.Active().size() == 11 && Last(test).sequence == 5);
    Object& canceled = Hold(test, 800, 1);
    canceled.collision = Object::kClashCanceled;
    canceled.Update();
    assert(!canceled.lifetime && !canceled.sequence_time && canceled.position.x == 100);
}

void TestSeeker(Fixture& test) {
    Object& shot = Hold(test, 801, 1);
    shot.Update();
    assert(shot.trail && Near(shot.speed.x, 4.3f) && shot.speed.y == 0.3f);
    shot.graze_count = 4;
    shot.collision = Object::kGrazed;
    shot.Update();
    assert(!shot.lifetime && shot.graze_count == 5 && shot.sequence_time == 1);
    Object& puff = Hold(test, 801, 2);
    puff.action_values[0] = 0.5f;
    puff.Update();
    assert(puff.speed.y == 0.5f && Near(puff.action_values[0], 0.7f));
    puff.Update();
    assert(Near(puff.speed.y, 0.7f) && Near(puff.position.y, 61.2f));
    Object& seeker = Hold(test, 801, 3, 0, 0.5f);
    seeker.Update();
    assert(seeker.action_data[0] == 1 && seeker.parameters[1] == 0.05f);
    assert(Last(test).sequence == 4 && Last(test).layer == -1);
    test.actor.action = 411;
    test.actor.sequence = test.actor.frame = 0;
    seeker.Update();
    assert(seeker.action_data[0] == 2 && !seeker.collision_limit && seeker.channels.alpha == 240);
}

void TestSplit(Fixture& test) {
    test.actor.sounds[11] = 91;
    Object& rock = Hold(test, 810, 12);
    rock.sequence_time = 1;
    rock.Update();
    assert(rock.position.x == 104 && test.pool.Active().size() == 1);
    g_Camera.right = 104;
    rock.Update();
    assert(!rock.lifetime && played_sound == 91 && test.pool.Active().size() == 7);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    float last = 0;
    short type = 0;
    for (int i = 0; i < 3; ++i) {
        Object& child = *static_cast<Object*>(*++it);
        if (i == 0) {
            type = child.sequence;
        } else {
            assert(child.sequence == type && Near(child.parameters[0], last + 15));
        }
        last = child.parameters[0];
        assert(child.parameters[1] == 0 && child.position.x == 104);
        assert(static_cast<Object*>(*++it)->linked_parent == &child);
    }
}

void TestLink(Fixture& test) {
    test.actor.skill_levels[4] = 0;
    Object& fan = Hold(test, 811, 14);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    Object& rock = *static_cast<Object*>(*++it);
    Object& link = *static_cast<Object*>(*++it);
    rock.duration = link.duration = 1000;
    rock.sequence_time = 1;
    rock.Update();
    link.Update();
    assert(link.position.x == 140 && link.scale.x == 1.25f);
    assert(link.extra_box && link.extra_box->box.x1 == 0);
    link.collision_limit = 0;
    link.Update();
    assert(link.extra_box->box.x1 == -40 && rock.action_data[0] == 1);
    assert(link.channels.alpha == 245 && !fan.action_data[1]);
    rock.Update();
    rock.Update();
    assert(fan.action_data[1] == 1 && test.pool.Active().size() == 15);
    assert(!rock.speed.x && !rock.speed.y);
#ifndef TH123_MATCH_RETAIL_LAYOUT
    Object& detached = Hold(test, 811, 0);
    detached.action_data[0] = 1;
    detached.Update();
    assert(!detached.lifetime && !detached.linked_parent);
#endif
}

void TestMine(Fixture& test) {
    for (int level = 2; level <= 4; ++level) {
        test.actor.skill_levels[8] = static_cast<char>(level);
        Object& mine = Hold(test, 812, 0);
        mine.sequence_time = 89;
        mine.Update();
        assert(mine.lifetime == 1 && test.pool.Active().size() == 1);
        mine.Update();
        assert(!mine.lifetime && test.pool.Active().size() == 6);
        std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
        Object& core = *static_cast<Object*>(*++it);
        assert(core.sequence == (level == 2 ? 1 : level + 1));
        for (int i = 0; i < 4; ++i) {
            assert((*++it)->sequence == (i < 2 ? 2 : 3));
        }
        core.duration = 1000;
        core.sequence_time = level == 2 ? 2 : level == 3 ? 4 : 10;
        core.Update();
        assert(!core.collision_limit && core.scale.x == 0.8f);
        test.pool.ClearObjects();
    }
}

void TestBeam(Fixture& test) {
    test.actor.action = 520;
    test.actor.frame = 1;
    Object& glow = Hold(test, 815, 0);
    glow.Update();
    assert(glow.position.x == 495 && glow.position.y == 205 && !glow.action_data[0]);
    test.actor.frame = 17;
    glow.Update();
    assert(glow.action_data[0] == 1 && glow.action_data[1] == 1 && glow.scale.x == 0.9f);
    glow.action_data[1] = 10;
    glow.channels.alpha = 30;
    glow.Update();
    assert(glow.channels.alpha == 15 && glow.channels.blue == 240 && glow.channels.green == 240);
    glow.Update();
    assert(!glow.lifetime && glow.channels.alpha == 15);

    test.actor.frame = 10;
    Object& beam = Hold(test, 815, 1, 45);
    beam.frame = 1;
    beam.collision = Object::kGrazed;
    beam.action_values[0] = 89;
    beam.action_values[1] = 85;
    beam.Update();
    assert(beam.rotation.z == 45 && beam.scale.y == 2 && beam.collision_limit == 6);
    assert(beam.collision == Object::kNoContact);
}

void TestBurst(Fixture& test) {
    for (int level = 2; level <= 4; ++level) {
        test.actor.skill_levels[5] = static_cast<char>(level);
        Object& beam = Hold(test, 816, 12);
        assert(test.pool.Active().size() == 3);
        beam.sequence_time = 1;
        beam.Update();
        assert(beam.extra_box && beam.extra_box->box.x2 == 125);
        assert(test.pool.Active().size() == (level == 4 ? 7 : 3));
        beam.sequence_time = 6;
        beam.Update();
        Object& overlay = Last(test);
        assert(overlay.sequence == 8 && overlay.linked_parent);
        Object& wave = *overlay.linked_parent;
        assert(wave.sequence == 16 && wave.parameters[1] == level * 3 - 2);
        wave.duration = 1000;
        wave.channels.alpha = 235;
        wave.Update();
        assert(wave.channels.alpha == 255 && !wave.collision_limit);
        wave.Update();
        assert(wave.action_data[0] == 2 && wave.collision_limit == 1);
        test.pool.ClearObjects();
    }
}

void TestBurstExpansion(Fixture& test) {
    const short actions[] = {816, 857};
    for (int i = 0; i < 2; ++i) {
        Object& ring = Hold(test, actions[i], 14 + i, 0, 0.25f);
        ring.sequence_time = 9;
        ring.Update();
        assert(ring.scale.x == 1.25f && ring.scale.y == ring.scale.x);
        assert(Near(ring.parameters[1], 0.2125f) && ring.channels.alpha == 255);
        ring.parameters[1] = 0.04f;
        ring.channels.alpha = 10;
        ring.Update();
        assert(Near(ring.scale.x, 1.29f) && ring.parameters[1] == 0.05f);
        assert(!ring.channels.alpha && ring.lifetime == 1);
        ring.Update();
        assert(Near(ring.scale.y, 1.34f) && !ring.lifetime && ring.sequence_time == 11);
    }
}

void TestOrbit(Fixture& test) {
    Object& field = Hold(test, 820, 0, 0, 90);
    field.sequence_time = 10;
    field.Update();
    assert(field.parameters[1] == 150 && field.sequence == 1 && !field.sequence_time);
    field.duration = 1000;
    test.actor.skill_levels[2] = 4;
    field.sequence_time = 89;
    field.Update();
    assert(field.sequence == 1 && field.sequence_time == 90);
    field.Update();
    assert(field.sequence == 2 && !field.sequence_time && Last(test).sequence == 3);
    Object& free = Hold(test, 820, 5, 0, 150);
    free.sequence_time = 1;
    free.Update();
    assert(free.sequence == 2 && free.action_data[4] == 1);
}

void TestSteering(Fixture& test) {
    test.actor.action = 545;
    test.actor.sequence = 1;
    test.actor.input.horizontal = 1;
    test.actor.input.vertical = -1;
    Object& orb = Hold(test, 821, 0, 0, 0);
    orb.Update();
    assert(test.pool.Active().size() == 3);
    assert(orb.speed.x == 0.25f && orb.speed.y == 0.25f);
    Object& line = Last(test);
    assert(line.sequence == 1 && line.linked_parent == &orb);
    assert(line.parameters[0] == 144 && line.parameters[1] == 6);
    line.duration = 1000;
    line.Update();
    assert(line.trail && line.sequence_time == 1);
    test.actor.input.horizontal = test.actor.input.vertical = 0;
    orb.Update();
    assert(orb.speed.x == 0 && orb.speed.y == 0);
    test.actor.sequence = 3;
    orb.Update();
    assert(orb.action_data[0] == 1 && orb.channels.alpha == 230);
    line.collision_limit = 0;
    line.Update();
    assert(line.action_values[0] == 230);
}

void TestDust(Fixture& test) {
    Object& disc = Hold(test, 825, 0);
    disc.duration = 1;
    disc.Update();
    assert(disc.skill_index == 3 && disc.sequence == 1 && !disc.lifetime);
    Object& core = Hold(test, 826, 0);
    assert(test.pool.Active().size() == 10);
    core.sequence_time = 10;
    core.Update();
    assert(!core.lifetime && core.sequence_time == 11 && core.scale.x == 0.6f);
    Object& dust = Last(test);
    dust.duration = 1000;
    dust.sequence_time = 15;
    dust.channels.alpha = 10;
    dust.Update();
    assert(dust.lifetime == 1 && !dust.channels.alpha);
    dust.Update();
    assert(!dust.lifetime && dust.sequence_time == 16);
}

void TestStrike(Fixture& test) {
    test.actor.action = 301;
    test.actor.frame = 1;
    test.actor.hit_stop = 1;
    Object& strike = Hold(test, 848, 3);
    strike.Update();
    assert(strike.position.x == 430 && strike.position.y == 180 && !strike.sequence_time);
    test.actor.hit_stop = 0;
    strike.Update();
    assert(strike.sequence_time == 1);
    test.actor.frame = 0;
    strike.Update();
    assert(!strike.lifetime && strike.sequence_time == 1);
    test.actor.action = 305;
    Object& dash = Hold(test, 848, 10);
    dash.Update();
    assert(dash.speed.x == 23 && Near(dash.position.x, 123));
    assert(Last(test).action == 848 && Last(test).sequence == 11);
}

void TestRolling(Fixture& test) {
    Object& first = Hold(test, 850, 2);
    first.sequence_time = 89;
    first.Update();
    assert(first.rotation.z == 32 && Near(first.parameters[1], 3.96f));
    first.Update();
    assert(!first.lifetime && Last(test).sequence == 6);
    Object& second = Hold(test, 853, 1);
    second.sequence_time = 90;
    second.Update();
    assert(second.lifetime && second.rotation.z == 30 && Near(second.parameters[1], 4.3f));
    second.collision_limit = 0;
    second.Update();
    assert(!second.lifetime && Last(test).sequence == 5);
}

void TestEmitters(Fixture& test) {
    test.actor.action = 601;
    test.actor.sequence = 1;
    Object& aura = Hold(test, 851, 4);
    aura.Update();
    assert(aura.position.x == 505 && aura.position.y == 206);
    assert(aura.action_values[0] == 0.85f && aura.scale.x == 0);
    Object& pulse = Last(test);
    assert(pulse.sequence == 1 && pulse.trail);
    pulse.collision_limit = 0;
    pulse.Update();
    assert(!pulse.lifetime && Last(test).sequence == 2);

    Object& column = Hold(test, 854, 4);
    column.sequence_time = 20;
    column.Update();
    assert(column.action_data[1] == 1 && test.pool.Active().size() == 6);
    assert(Last(test).sequence == 3 && Last(test).layer == 1);
    assert(column.speed.x == 0.1f);
    column.action_data[1] = 209;
    column.Update();
    assert(column.action_data[0] == 2 && column.sequence_time == 21);
}

void TestCloudDrain(Fixture& test) {
    test.actor.sounds[53] = 71;
    test.actor.hp = 13;
    Object& cloud = Hold(test, 852, 0);
    cloud.collision = Object::kArmoredHit;
    cloud.Update();
    assert(cloud.sequence == 4 && !cloud.sequence_time && cloud.layer == -1);
    assert(!cloud.channels.alpha && played_sound == 71);
    cloud.duration = 1000;
    cloud.Update();
    assert(test.actor.hp == 7 && cloud.channels.alpha == 20 && !cloud.action_data[0]);
    Object& mote = Last(test);
    assert(mote.sequence == 3 && mote.linked_parent == &cloud);
    mote.duration = 1000;
    mote.action_values[0] = -181;
    mote.action_values[1] = 0;
    mote.Update();
    assert(mote.layer == 1 && mote.channels.alpha == 10);
    cloud.Update();
    assert(test.actor.hp == 1 && cloud.action_data[0] == 1 && cloud.channels.alpha == 35);
    mote.Update();
    assert(mote.channels.alpha == 5);
    cloud.Update();
    assert(test.actor.hp == 1 && cloud.channels.alpha == 30);
}

void TestCloudRing(Fixture& test) {
    test.actor.sounds[54] = 89;
    Object& cloud = Hold(test, 855, 0);
    cloud.collision = Object::kHitContact;
    cloud.sequence_time = 1;
    cloud.Update();
    assert(cloud.sequence == 4 && test.pool.Active().size() == 9);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    Object& first = *static_cast<Object*>(*++it);
    assert(first.parameters[0] == 0 && first.parameters[1] == 40);
    assert(Last(test).parameters[0] == 315 && Last(test).parameters[1] == 320);
    first.duration = 1000;
    first.sequence_time = 40;
    first.Update();
    assert(!first.lifetime && test.pool.Active().size() == 23 && Last(test).sequence == 6);
    cloud.duration = 1000;
    cloud.sequence_time = 360;
    cloud.Update();
    assert(!cloud.lifetime && played_sound == 89);
    assert(test.pool.Active().size() == 41 && Last(test).sequence == 9);
}

void TestSpellRocks(Fixture& test) {
    Object& rock = Hold(test, 856, 3);
    test.actor.hp = 0;
    rock.Update();
    assert(!rock.lifetime && test.pool.Active().size() == 5 && Last(test).sequence == 7);
    test.actor.hp = 100;
    Object& beam = Hold(test, 857, 12);
    beam.Update();
    assert(beam.scale.x == 1.5f && beam.extra_box && beam.extra_box->box.x2 == 150);
    test.actor.hp = 0;
    beam.Update();
    assert(!beam.collision_limit && beam.channels.alpha == 245);
    assert(beam.extra_box->box.x2 == 200 && Near(beam.scale.x, 1.96f));

    test.actor.hp = 100;
    Object& orbit = Hold(test, 858, 1, 0, 104);
    orbit.channels.alpha = 250;
    orbit.Update();
    assert(orbit.parameters[1] == 102 && orbit.sequence == 1 && !orbit.action_data[0]);
    orbit.Update();
    assert(orbit.action_data[0] == 1 && orbit.sequence == 2 && !orbit.sequence_time);
}

void TestShards(Fixture& test) {
    Object& rock = Hold(test, 900, 2);
    rock.position.y = 0;
    rock.speed.y = -1.75f;
    rock.Update();
    assert(rock.speed.y == 1.5f && rock.position.y == 1.5f && rock.channels.alpha == 249);
    Object& fading = Hold(test, 900, 4);
    test.actor.action = 70;
    fading.Update();
    assert(fading.action_data[0] == 1 && !fading.collision_limit && fading.channels.alpha == 255);
    fading.Update();
    assert(fading.channels.alpha == 242);
    Object& first = Hold(test, 900, 1, 0, 0.5f);
    Object& last = Hold(test, 981, 1, 0, 0.5f);
    first.duration = last.duration = 1;
    first.Update();
    last.Update();
    assert(first.sequence == 2 && last.sequence == 2 && first.lifetime && !last.lifetime);
}

void TestQuake(Fixture& test) {
    Object& debris = Hold(test, 910, 4);
    debris.position.y = 0;
    debris.speed.y = -1;
    debris.Update();
    assert(!debris.lifetime && test.pool.Active().size() == 5);
    assert(Last(test).action == 910 && Last(test).sequence == 3);
    Object& ripple = Hold(test, 910, 5);
    test.actor.action = 720;
    test.actor.sequence = 5;
    test.actor.direction = -1;
    g_GroundHeight[400] = 27;
    ripple.Update();
    assert(ripple.direction == -1 && ripple.position.x == 400 && ripple.position.y == 27);
    test.actor.sequence = 7;
    ripple.Update();
    assert(ripple.action_data[0] == 1 && ripple.channels.alpha == 255);
    ripple.Update();
    assert(ripple.channels.alpha == 240 && ripple.channels.green == 240 && ripple.channels.red == 240);
}

void TestFallingRock(Fixture& test) {
    Object& rock = Hold(test, 920, 0);
    rock.position.x = 1380;
    rock.Update();
    assert(rock.sequence == 1 && !rock.sequence_time && !rock.speed.x && !rock.speed.y);
    rock.duration = 1;
    rock.Update();
    assert(rock.sequence == 2 && !rock.lifetime);
    Object& hit = Hold(test, 920, 0);
    test.actor.action = 50;
    hit.Update();
    assert(hit.sequence == 1 && hit.position.x == 100 && !hit.speed.x);
}

void TestRicochet(Fixture& test) {
    g_Difficulty = 2;
    Object& rock = Hold(test, 930, 0, 0, 4, 100);
    rock.position.x = 1281;
    rock.position.y = 861;
    rock.speed.y = 3;
    rock.Update();
    assert(rock.speed.x == -4 && rock.speed.y == -3);
    assert(rock.position.x == 1277 && rock.position.y == 858);
    assert(test.pool.Active().size() == 3 && Last(test).sequence == 2);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    Object& child = *static_cast<Object*>(*++it);
    assert(child.sequence == 3 && child.linked_parent == &rock && child.parameters[3] == 20);
    child.duration = 1000;
    child.sequence_time = 20;
    child.Update();
    assert(child.action_data[0] == 1 && !child.collision_limit && child.channels.alpha == 255);
    child.Update();
    assert(child.channels.alpha == 245 && child.channels.red == 245 && child.channels.green == 245);
    rock.position.x = rock.position.y = -1;
    rock.Update();
    assert(rock.speed.x == 4 && rock.speed.y == 3);
    rock.sequence_time = 100;
    rock.Update();
    assert(rock.sequence == 1 && !rock.collision_limit && !rock.speed.x && !rock.speed.y);

    Object& seeker = Hold(test, 930, 4, 0, 1, 40);
    seeker.sequence_time = 40;
    seeker.Update();
    assert(seeker.sequence == 1 && !seeker.collision_limit && !seeker.speed.x);
    assert(Last(test).linked_parent == &seeker && Last(test).sequence == 5);
    Object& source = Hold(test, 930, 6, 0, 0, 90);
    source.sequence_time = 60;
    test.actor.sounds[4] = 73;
    source.Update();
    assert(!source.lifetime && played_sound == 73);
    Object& launch = Last(test);
    assert(launch.position.x == 700 && launch.position.y == 160 && launch.sequence == 0);
    assert(launch.parameters[1] == 5 && launch.parameters[3] == 90);
}

void TestRain(Fixture& test) {
    const float gravity[] = {0.1f, 0.075f, 0.05f};
    const float fall[] = {0.2f, 0.1f, 0.075f};
    const int spread[] = {50, 30, 20};
    for (int i = 0; i < 3; ++i) {
        Object& shard = Hold(test, static_cast<short>(940 + i), 4);
        SeedRandom(5489);
        RandomRange(50);
        float x = static_cast<float>(RandomRange(1280));
        float y_speed = RandomRange(spread[i]) * 0.1f + (i == 0 ? 3 : 2);
        float x_speed = RandomRange(7) - 3.0f;
        unsigned int next = RandomU32();
        SeedRandom(5489);
        shard.speed.x = 0;
        shard.position.y = 1281;
        shard.Update();
        assert(shard.mask && shard.mask->position.x == x && shard.position.x == x);
        assert(shard.action_data[0] == 1 && Near(shard.speed.y, -gravity[i]));
        shard.position.y = 0;
        shard.Update();
        assert(shard.action_data[0] == 2 && shard.channels.alpha == 242);
        assert(!shard.collision_limit && Near(shard.speed.y, y_speed - fall[i]));
        assert(shard.speed.x == x_speed && shard.mask->position.x == x);
        assert(RandomU32() == next);
    }
    Object& lift = Hold(test, 943, 5);
    lift.Update();
    assert(lift.speed.y == 0.25f && lift.position.y == 60.25f);
    Object& flash = Hold(test, 944, 0);
    flash.speed.x = 7;
    flash.Update();
    assert(flash.position.x == 100 && flash.channels.alpha == 240 && flash.scale.x == 1.2f);
}

void TestCountdown(Fixture& test) {
    // The countdown display is a common action outside the fixture's normal range.
    (*test.actor.patterns)[1203] = g_CommonCharacterPatterns[1002];
    Object& timer = Hold(test, 949, 0);
    test.actor.story_countdown = 11;
    test.actor.story_countdown_start = 1;
    timer.Update();
    assert(test.actor.story_countdown == 10 && test.actor.story_countdown_start == 60);
    assert(!capture.sound_count && test.pool.Active().size() == 1);
    test.actor.story_countdown_start = 1;
    timer.Update();
    assert(test.actor.story_countdown == 9 && capture.sound == 74 && capture.sound_count == 1);
    assert(!timer.sequence_time && test.pool.Active().size() == 2);
    Object& display = Last(test);
    assert(display.action == 1203 && display.sequence == 6 && display.layer == 3);
    assert(display.position.x == 320 && display.position.y == 130);
    test.actor.hp = 0;
    timer.Update();
    assert(test.actor.story_countdown_start == 60);
    test.actor.patterns->erase(1203);
}

void TestParticles(Fixture& test) {
    CharacterFrameData& frame = g_CommonCharacterPatterns[970]->frames[0];
    test.actor.attack_frame = &frame;
    frame.effect_x = 20;
    frame.effect_y = 5;
    Object& shard = Hold(test, 970, 1, 0, 100);
    shard.channels.alpha = 240;
    shard.Update();
    assert(shard.action_data[0] == 0 && shard.channels.alpha == 255);
    assert(shard.position.x == 515 && shard.position.y == 55);
    shard.Update();
    assert(shard.action_data[0] == 2 && shard.action_data[1] == 1 && shard.channels.alpha == 250);
    Object& spark = Hold(test, 971, 0);
    spark.action_values[0] = 2;
    float angle = spark.rotation.z;
    spark.Update();
    assert(spark.rotation.z == angle + 2 && spark.action_values[0] == 1.96f);
    assert(spark.position.x == 104 && spark.channels.alpha == 250);
    Object& emitter = Hold(test, 980, 0, 0, 2);
    emitter.Update();
    assert(Last(test).action == 980 && Last(test).sequence == 1 && !Last(test).channels.alpha);
    emitter.Update();
    emitter.Update();
    assert(!emitter.lifetime && emitter.sequence_time == 3);
}

void TestGuard(Fixture& test) {
    Object& guard = Hold(test, 998, 0);
    test.actor.guard_effect_active = 1;
    test.actor.action = 154;
    guard.Update();
    assert(guard.position.x == 457 && guard.position.y == 120);
    test.actor.action = 150;
    guard.Update();
    assert(guard.position.y == 154);
    test.actor.action = 158;
    guard.Update();
    assert(guard.position.y == 160 && guard.rotation.z == 15);
    test.actor.action = 0;
    guard.Update();
    assert(guard.sequence == 1 && guard.channels.alpha == 245 && !test.actor.guard_effect_active);
}

void Run(void (*check)(Fixture&)) {
    Fixture test(kNamazu, 20);
    test.actor.action = 0;
    test.actor.direction = 1;
    test.actor.position.x = 400;
    test.actor.position.y = 60;
    test.actor.hp = 1000;
    g_Camera.left = 0;
    g_Camera.right = 1280;
    g_Camera.top = 960;
    check(test);
    test.pool.ClearObjects();
}

} // namespace

int main() {
    Run(TestRock);
    Run(TestSeeker);
    Run(TestSplit);
    Run(TestLink);
    Run(TestMine);
    Run(TestBeam);
    Run(TestBurst);
    Run(TestBurstExpansion);
    Run(TestOrbit);
    Run(TestSteering);
    Run(TestDust);
    Run(TestStrike);
    Run(TestRolling);
    Run(TestEmitters);
    Run(TestCloudDrain);
    Run(TestCloudRing);
    Run(TestSpellRocks);
    Run(TestShards);
    Run(TestQuake);
    Run(TestFallingRock);
    Run(TestRicochet);
    Run(TestRain);
    Run(TestCountdown);
    Run(TestParticles);
    Run(TestGuard);
    return 0;
}
