#include "object_setup_fixture.h"
#include "battle/battle_manager.h"
#include "core/math.h"
#include "fighters/utsuho.h"

#include <list>

CBattleManagerBase* g_BattleManager;
void CBattleManagerBase::ApplyDamage(AttackObject*, Character*, int, int, short, bool) {
    assert(false);
}

template CHandleManagerEx<UtsuhoObject>::~CHandleManagerEx();
void Utsuho::Draw() { assert(false); }
void Utsuho::Update() { assert(false); }
void Utsuho::InitializeAction() { assert(false); }
void Utsuho::HandleInput() { assert(false); }
void Utsuho::CpuInput() { assert(false); }
void Utsuho::StoryInput() { assert(false); }
bool Utsuho::HandleCustomEvent(int) { assert(false); return false; }

namespace {

typedef ObjectFixture<Utsuho, UtsuhoObject> Fixture;

// Keep the active frame across ticks unless the test selects a transition.
UtsuhoObject& Hold(Utsuho& actor, short action, int sequence, float angle = 0, float speed = 4) {
    float args[] = {angle, speed, static_cast<float>(sequence), 0};
    UtsuhoObject& object = CreateAtTestPoint<UtsuhoObject>(actor, action, args);
    object.duration = 1000;
    return object;
}

void TestShot(Fixture& test) {
    UtsuhoObject& shot = Hold(test.actor, 800, 0);
    shot.Update();
    assert(shot.position.x == 96 && shot.position.y == 60 && shot.sequence_time == 1);
    assert(shot.parameters[1] == 4 * 1.03f && shot.linked_children.size() == 2);
    test.actor.sounds[1] = 77;
    shot.sequence_time = 181;
    shot.Update();
    assert(shot.sequence == 1 && !shot.sequence_time && !shot.frame_time);
    assert(!shot.speed.x && !shot.speed.y && shot.position.x == 96 && played_sound == 77);
    UtsuhoObject& lost = Hold(test.actor, 800, 0);
    lost.collision = AttackObject::kClashCanceled;
    lost.Update();
    assert(!lost.lifetime && !lost.sequence_time && lost.position.x == 100);
}

void TestShotFlare(Fixture& test) {
    UtsuhoObject& shot = Hold(test.actor, 800, 0);
    UtsuhoObject& first = *shot.linked_children.front();
    UtsuhoObject& second = *shot.linked_children.back();
    first.duration = second.duration = 1000;
    shot.position.x = 321;
    shot.position.y = 65;
    first.rotation.x = second.rotation.x = 0;
    first.rotation.y = second.rotation.y = 0;
    first.channels.alpha = 7;
    second.channels.alpha = 8;
    first.Update();
    second.Update();
    assert(first.position.x == 321 && second.position.y == 65);
    assert(first.rotation.x == 3 && first.rotation.y == -7);
    assert(second.rotation.x == -3 && second.rotation.y == 7);
    assert(first.channels.alpha == 255 && first.scale.x == 1 && first.action_values[0] == 0.1f);
    assert(!second.channels.alpha && second.scale.x > 1);
    shot.SetSequence(1);
    first.Update();
    second.Update();
    assert(!first.lifetime && !second.lifetime);
    assert(first.sequence_time == 1 && second.sequence_time == 1);
}

void TestFadeAndBounds(Fixture& test) {
    UtsuhoObject& particle = Hold(test.actor, 800, 1);
    particle.position.x = kStageWidth + 100;
    particle.sequence_time = 3;
    particle.channels.alpha = 12;
    particle.Update();
    assert(particle.sequence_time == 4 && particle.channels.alpha == 12);
    particle.Update();
    assert(particle.sequence_time == 5 && !particle.channels.alpha && particle.lifetime);
    particle.Update();
    assert(!particle.lifetime && particle.sequence_time == 5);
    UtsuhoObject& other = Hold(test.actor, 800, 1);
    other.position.y = 1001;
    other.Update();
    assert(!other.lifetime && !other.sequence_time && other.scale.x == 1);
}

void TestOrbitPosition(Fixture& test) {
    UtsuhoObject& object = Hold(test.actor, 801, 2);
    object.SetOrbitPosition(100, 0, 0, 300, 200, 0.5f, 2);
    assert(object.position.x == 250 && object.position.y == 200);
    object.SetOrbitPosition(100, 0, 90, 300, 200, 0.5f, 2);
    assert(fabsf(object.position.x - 300) < 0.001f && fabsf(object.position.y - 250) < 0.001f);
    object.direction = 1;
    object.SetOrbitPosition(100, 90, 90, 300, 200, 0.5f, 2);
    assert(fabsf(object.position.x - 100) < 0.001f && fabsf(object.position.y - 200) < 0.001f);
}

void TestRush(Fixture& test) {
    const short ids[] = {811, 860, 910};
    const short actions[] = {505, 610, 720};
    for (int i = 0; i < 3; ++i) {
        test.actor.action = actions[i];
        test.actor.sequence = i == 2 ? 3 : 1;
        UtsuhoObject& ring = Hold(test.actor, ids[i], i == 0 ? 1 : 0);
        ring.Update();
        assert(ring.position.x == (i == 0 ? 345 : 365) && ring.position.y == 175);
        assert(ring.direction == (i == 0 ? -1 : 1) && ring.layer == -1);
        assert(ring.action_values[0] == 0.15f && ring.sequence_time == 1);
        ring.sequence_time = i == 0 ? 8 : 4;
#ifndef TH123_MATCH_RETAIL_LAYOUT
        test.actor.hit_stop = 2;
        ring.Update();
        assert(ring.sequence_time == (i == 0 ? 8 : 4) && ring.action_values[0] == 0.15f);
        assert(fabsf(ring.position.y - 100) < 0.001f && ring.rotation.z == -30);
        test.actor.hit_stop = 0;
#endif
        ring.Update();
        assert(fabsf(ring.position.y - 100) < 0.001f && ring.rotation.z == -30);
        assert(ring.action_values[0] == 0.3f);
        test.actor.sequence = 0;
        ring.Update();
        assert(!ring.lifetime && ring.sequence_time == (i == 0 ? 9 : 5));
    }
}

void TestRingRelease(Fixture& test) {
    test.actor.action = 540;
    test.actor.sequence = 2;
    test.actor.sounds[62] = 123;
    const int counts[] = {12, 18, 18, 24, 24};
    for (int level = 0; level <= 4; ++level) {
        test.actor.skill_levels[2] = static_cast<char>(level);
        const int count = counts[level];
        for (int sequence = 0; sequence < 3; ++sequence) {
            UtsuhoObject& source = Hold(test.actor, 820, sequence);
            source.Update();
            assert(!source.lifetime && !source.sequence_time && played_sound == 123);
            const int flashes = sequence == 0 ? 2 : sequence == 1 ? 3 : 5;
            assert(test.pool.Active().size() == 1 + flashes + (sequence + 1) * count);
            std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
            assert(*it == &source);
            for (int j = 0; j < flashes; ++j) {
                CharacterObject* flash = *++it;
                assert(flash->action == 820 && flash->sequence == (j < 2 ? 3 + j : 9));
            }
            for (int j = 0; j <= sequence; ++j) {
                for (int k = 0; k < count; ++k) {
                    CharacterObject* wave = *++it;
                    assert(wave->action == 820 && wave->sequence == 7 && wave->collision_limit == 1);
                    assert(wave->parameters[0] == k * (360 / count));
                    assert(wave->parameters[1] == (1 << sequence) + j);
                    assert(wave->position.x == 362 && wave->position.y == 354);
                }
            }
            assert(++it == test.pool.Active().end());
            test.pool.ClearObjects();
        }
    }
}

void TestRingDelay(Fixture& test) {
    test.actor.action = 540;
    test.actor.sequence = 1;
    const int delays[] = {60, 60, 40, 40, 30};
    for (int level = 0; level <= 4; ++level) {
        test.actor.skill_levels[2] = static_cast<char>(level);
        UtsuhoObject& ring = Hold(test.actor, 820, 1);
        ring.sequence_time = delays[level] - 1;
        ring.Update();
        assert(ring.sequence == 1 && ring.sequence_time == delays[level]);
        ring.Update();
        assert(ring.sequence == 2 && !ring.sequence_time);
        assert(test.pool.Active().back()->sequence == 4);
        test.pool.ClearObjects();
    }
}

// SetRect in the battle renderer fixture checks these texture offsets.
void SetFrameOrigin(short action, int sequence) {
    CharacterFrameData& frame = g_CommonCharacterPatterns[action][sequence].frames[0];
    frame.x = 7;
    frame.y = 9;
}

void TestPillar(Fixture& test) {
    SetFrameOrigin(815, 1);
    test.actor.action = 520;
    test.actor.sequence = 1;
    UtsuhoObject& beam = Hold(test.actor, 815, 1, 25);
    beam.Update();
    assert(beam.position.x == 263 && beam.position.y == 196 && beam.action_values[0] == -20);
    assert(beam.extra_box && beam.extra_box->box.x1 == -100 && beam.extra_box->box.x2 == 45);
    assert(beam.extra_box->angle == 25 && beam.sequence_time == 1);
    test.actor.action = 522;
    test.actor.sequence = 6;
    beam.Update();
    assert(beam.position.y == 209 && beam.extra_box->box.x2 == 90);
    test.actor.sequence = 5;
    beam.Update();
    assert(beam.action_data[0] && beam.sequence_time == 2);
    beam.scale.y = 0.01f;
    beam.Update();
    assert(!beam.lifetime && !beam.collision_limit && beam.sequence_time == 2);
}

void TestPillarFlames(Fixture& test) {
    SetFrameOrigin(815, 5);
    test.actor.action = 523;
    test.actor.sequence = 7;
    for (int level = 2; level <= 3; ++level) {
        test.actor.skill_levels[1] = static_cast<char>(level);
        UtsuhoObject& beam = Hold(test.actor, 815, 5, 50);
        beam.Update();
        assert(beam.position.x == 263 && beam.position.y == 206 && beam.rotation.z == 45);
        assert(fabsf(beam.action_values[1] - sqrtf(7200.0f)) < 0.001f);
        assert(beam.linked_children.size() == 2 && test.pool.Active().size() == 5);
        CharacterObject* flame = test.pool.Active().back();
        assert(flame->sequence == (level == 3 ? 9 : 7) && flame->parameters[1] == 0.2f);
        assert(fabsf(flame->position.x - 203) < 0.001f && !flame->position.y);
        beam.Update();
        assert(test.pool.Active().size() == 6 && test.pool.Active().back()->sequence == 8);
        test.pool.ClearObjects();
    }
    // At 45 degrees the run equals the starting height. The secondary flame
    // uses this distance, even if the landing point itself is offscreen.
    for (int extra = 0; extra <= 1; ++extra) {
        UtsuhoObject& beam = Hold(test.actor, 815, 5, 50);
        beam.position.y = kStageWidth + extra;
        beam.Update();
        assert(test.pool.Active().size() == (extra ? 4u : 5u));
        CharacterObject* flame = test.pool.Active().back();
        assert(flame->position.x == 263 - kStageWidth - extra);
        assert(flame->sequence == (extra ? 8 : 9));
        test.pool.ClearObjects();
    }
}

void TestCoreRelease(Fixture& test) {
    CharacterFrameData point;
    point.effect_x = 20;
    point.effect_y = 10;
    test.actor.attack_frame = &point;
    test.actor.sounds[52] = 318;
    test.actor.sequence = 2;
    test.actor.frame = 2;
    for (int action = 545; action <= 546; ++action) {
        test.actor.action = static_cast<short>(action);
        UtsuhoObject& core = Hold(test.actor, 821, 0);
        core.Update();
        assert(!core.lifetime && !core.sequence_time && core.action_values[0] == 1.5f);
        assert(played_sound == 318 && test.pool.Active().size() == 2);
        CharacterObject* released = test.pool.Active().back();
        assert(released->position.x == 260 && released->position.y == 55);
        assert(released->sequence == 3 && released->parameters[1] == 60);
        assert(released->rotation.z == (action == 545 ? 45 : 30));
        test.pool.ClearObjects();
    }
    test.actor.attack_frame = 0;
}

void TestOrbitTracking(Fixture& test) {
    const int duration[] = {120, 180, 180, 240, 300};
    for (int level = 0; level <= 4; ++level) {
        test.actor.skill_levels[7] = static_cast<char>(level);
        UtsuhoObject& core = Hold(test.actor, 826, 0, 0, -3);
        core.action_values[0] = 280;
        core.action_values[1] = 185;
        core.Update();
        assert(core.action_values[0] == 310 && fabsf(core.action_values[1] - 185) < 0.001f);
        assert(core.position.x == 305 && fabsf(core.position.y - 185) < 0.001f);
        assert(core.action_values[2] == 3 && core.action_values[3] == 5);
        assert(core.linked_children.size() == 1 && test.pool.Active().size() == 3);
        assert(core.linked_children.front()->sequence == 1 && test.pool.Active().back()->sequence == 4);
        core.sequence_time = duration[level] - 1;
        core.action_values[3] = 174;
        core.Update();
        assert(core.action_values[3] == 175 && core.lifetime && core.sequence_time == duration[level]);
        core.Update();
        assert(!core.lifetime && core.sequence_time == duration[level]);
        std::list<CharacterObject*>::reverse_iterator it = test.pool.Active().rbegin();
        for (int i = 0; i < 7; ++i, ++it) {
            assert((*it)->action == 826 && (*it)->sequence == 2);
            assert((*it)->parameters[1] >= 4 && (*it)->parameters[1] <= 11);
        }
        assert((*it)->sequence == 4);
        test.pool.ClearObjects();
    }
}

void TestExplosion(Fixture& test) {
    test.actor.sounds[100] = 248;
    UtsuhoObject& comet = Hold(test.actor, 850, 1);
    comet.Update();
    assert(comet.parameters[1] == 4.5f && comet.position.x == 95.5f && comet.position.y == 60);
    assert(test.pool.Active().size() == 3 && test.pool.Active().back()->sequence == 5);
    comet.position.y = -601;
    comet.Update();
    assert(!comet.lifetime && comet.sequence_time == 1);
    UtsuhoObject& blast = Hold(test.actor, 850, 2);
    blast.duration = 1;
    blast.Update();
    assert(blast.sequence == 3 && !blast.sequence_time && played_sound == 248);
    assert(blast.extra_box && blast.scale.x >= 1 && blast.scale.x < 1.75f);
    assert(test.pool.Active().back()->action == 850 && test.pool.Active().back()->sequence == 4);
    blast.sequence_time = 12;
    blast.channels.alpha = 9;
    blast.Update();
    assert(!blast.collision_limit && !blast.lifetime && blast.sequence_time == 12);
}

void TestCluster(Fixture& test) {
    test.actor.action = 603;
    test.actor.sequence = 3;
    test.actor.frame = 2;
    UtsuhoObject& cluster = Hold(test.actor, 853, 0);
    assert(cluster.linked_children.size() == 12 && test.pool.Active().size() == 25);
    UtsuhoObject& orb = *cluster.linked_children.front();
    orb.duration = 1000;
    cluster.collision = AttackObject::kHitContact;
    cluster.Update();
    assert(!cluster.ignore_time_stop && cluster.action_data[0] && cluster.action_data[2] == 14);
    assert(cluster.parameters[0] == -20 && cluster.parameters[1] == 29.5f);
    assert(cluster.position.x == 96 && cluster.action_values[0] == 6);
    orb.Update();
    assert(!orb.ignore_time_stop && orb.collision_limit == 99 && orb.action_data[1]);
    assert(orb.collision == AttackObject::kHitContact && orb.action_values[0] == 6);
    assert(orb.parameters[1] == 10 && orb.action_values[1] == 9.7f);
    cluster.action_data[2] = 0;
    orb.Update();
    assert(!orb.collision && !cluster.collision);
    test.actor.action = 604;
    cluster.Update();
    assert(!cluster.lifetime && cluster.sequence_time == 1);
}

void TestSunEruption(Fixture& test) {
    UtsuhoObject& seed = Hold(test.actor, 862, 5);
    seed.sequence_time = 19;
    seed.Update();
    assert(seed.scale.x == 1.2f && seed.channels.alpha == 10 && seed.channels.blue == 10);
    assert(test.pool.Active().size() == 1 && seed.sequence_time == 20);
    seed.Update();
    assert(seed.sequence_time == 21 && seed.channels.alpha == 20);
    assert(test.pool.Active().size() == 15);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    UtsuhoObject* sun = static_cast<UtsuhoObject*>(*++it);
    assert(sun->action == 862 && !sun->sequence && sun->position.y == -240);
    assert(sun->collision_limit == 99 && sun->mask && sun->linked_children.size() == 1);
    assert(sun->parameters[0] == -90 && sun->parameters[1] == 45);
    assert((*++it)->action == 855);
    CharacterObject* wave = *++it;
    assert(wave->sequence == 6 && wave->layer == -1);
    for (int i = 0; i < 10; ++i) {
        CharacterObject* spark = *++it;
        assert(spark->sequence == 7 && spark->parameters[0] == 36 * i && spark->parameters[1] == 25);
        assert(spark->layer == (Sin(36 * i) > 0 ? -1 : 1));
    }
    assert((*++it)->sequence == 7 && ++it == test.pool.Active().end());
    seed.sequence_time = 60;
    seed.Update();
    seed.Update();
    assert(test.pool.Active().size() == 16);
    seed.sequence_time = 80;
    seed.channels.alpha = 5;
    seed.Update();
    assert(!seed.channels.alpha && seed.sequence_time == 81 && seed.lifetime);
    seed.Update();
    assert(!seed.lifetime && seed.sequence_time == 81);
}

void TestSunSpin(Fixture& test) {
    UtsuhoObject& sun = Hold(test.actor, 855, 0);
    sun.rotation.z = 12;
    sun.position.x = 321;
    sun.Update();
    // Losing the casting action interrupts the sun after the mask follows it.
    assert(sun.mask && sun.mask->position.x == 321 && sun.rotation.z == 15);
    assert(sun.action_data[0] == 2 && !sun.sequence_time);

    UtsuhoObject& volley = Hold(test.actor, 862, 0);
    volley.action_data[0] = 1;
    volley.sequence_time = 451;
    volley.rotation.z = -20;
    volley.position.x = 321;
    volley.Update();
    assert(volley.mask && volley.mask->position.x == 321 && volley.rotation.z == -17);
    assert(volley.action_data[0] == 2 && !volley.collision_limit && volley.sequence_time == 452);
}

void TestPlasmaReach(Fixture& test) {
    test.actor.action = 613;
    test.actor.sequence = 1;
    test.actor.direction = -1;
    UtsuhoObject& plasma = Hold(test.actor, 863, 0, 0, 1);
    plasma.sequence_time = 1;
    plasma.action_values[0] = 20;
    plasma.Update();
    assert(plasma.position.x == 380 && plasma.position.y == 195 && plasma.direction == -1);
    assert(plasma.action_values[0] == 21 && plasma.parameters[1] == 0.5f);
    test.actor.direction = 1;
    plasma.Update();
    assert(plasma.position.x == 421 && plasma.direction == 1);
    assert(plasma.action_values[0] == 21.5f && !plasma.parameters[1]);
    plasma.Update();
    assert(plasma.position.x == 421.5f && !plasma.parameters[1]);
    test.actor.sequence = 0;
    plasma.Update();
    assert(plasma.action_data[0] == 2 && plasma.sequence_time == 4);
}

void TestSunShield(Fixture& test) {
    test.actor.action = 614;
    test.actor.sequence = 4;
    UtsuhoObject& shield = Hold(test.actor, 864, 0);
    assert(!shield.collision_limit && shield.linked_children.size() == 1);
    shield.Update();
    assert(shield.position.x == 400 && shield.position.y == 175);
    assert(shield.action_values[1] == 1 && shield.collision_limit == 99 && shield.action_data[0] == 1);
    shield.Update();
    assert(shield.extra_box && shield.extra_box->box.x2 == static_cast<int>(200 * shield.scale.x));
    test.actor.sequence = 5;
    shield.Update();
    assert(shield.action_data[0] == 2 && !shield.collision_limit);
    shield.channels.alpha = 6;
    shield.Update();
    assert(!shield.channels.alpha && shield.channels.red == 249 && shield.channels.blue == 255);
    shield.Update();
    assert(!shield.lifetime && shield.sequence_time == 4);
}

void TestCoronaVolley(Fixture& test) {
    test.actor.barrier_time = 1;
    UtsuhoObject& corona = Hold(test.actor, 866, 0);
    corona.action_data[4] = 44;
    corona.Update();
    assert(corona.sequence == 1 && !corona.sequence_time && !corona.action_data[4]);
    assert(corona.position.x == 400 && corona.position.y == 185);
    corona.duration = 1000;
    corona.sequence_time = 1;
    corona.action_data[4] = 14;
    const size_t before = test.pool.Active().size();
    corona.Update();
    assert(corona.action_data[4] == 15 && test.pool.Active().size() == before + 15);
    std::list<CharacterObject*>::reverse_iterator it = test.pool.Active().rbegin();
    const float last = (*it)->parameters[0];
    const float rotation = (*it)->parameters[3];
    for (int i = 13; i >= 0; --i, ++it) {
        CharacterObject* star = *it;
        assert(star->action == 866 && star->sequence == 8 && star->parameters[3] == rotation);
        assert(star->parameters[0] == last - (13 - i) * 20 && star->parameters[1] == 2 * i + 10);
        assert(star->layer == (Sin(star->parameters[0]) >= 0 ? 3 : 1));
    }
    assert((*it)->sequence == 9 && (*it)->collision_limit == 11);
    test.actor.barrier_time = 0;
    corona.Update();
    assert(!corona.sequence && !corona.collision_limit && corona.action_data[0] == 1);
}

void TestStoryShots(Fixture& test) {
    UtsuhoObject& curved = Hold(test.actor, 900, 0, -20);
    curved.parameters[3] = 20;
    curved.Update();
    assert(!curved.parameters[0] && curved.parameters[1] == 4.5f && curved.position.x == 95.5f);
    test.actor.action = 50;
    curved.Update();
    assert(curved.action_data[0] && curved.parameters[0] == 20 && curved.parameters[1] == 5);
    const float end = curved.position.x;
    curved.Update();
    assert(curved.position.x == end && !curved.speed.x && !curved.speed.y && curved.channels.alpha == 235);

    test.actor.action = 720;
    UtsuhoObject& shot = Hold(test.actor, 911, 0);
    UtsuhoObject& flare = *shot.linked_children.back();
    shot.parameters[3] = 10;
    shot.sequence_time = 10;
    shot.Update();
    assert(!shot.sequence && shot.sequence_time == 11 && shot.position.x < 100);
    shot.Update();
    assert(shot.sequence == 1 && !shot.speed.x && !shot.speed.y);
    flare.Update();
    assert(!flare.lifetime && flare.position.x == shot.position.x && !flare.sequence_time);
}

void TestStoryStreak(Fixture& test) {
    SetFrameOrigin(910, 6);
    test.actor.sounds[13] = 86;
    UtsuhoObject& streak = Hold(test.actor, 910, 6);
    streak.parameters[3] = 1;
    streak.Update();
    assert(played_sound == 86 && !streak.position.x && streak.action_values[0] == 4);
    assert(streak.channels.alpha == 25 && streak.sequence_time == 1);
    streak.Update();
    assert(streak.channels.alpha == 10 && streak.action_values[0] == 8);
    streak.Update();
    assert(!streak.lifetime && streak.action_values[0] == 12 && streak.sequence_time == 2);
}

void TestStoryOrbit(Fixture& test) {
    CharacterFrameData point;
    point.effect_x = 30;
    point.effect_y = 15;
    test.actor.attack_frame = &point;
    test.actor.sounds[116] = 81;
    UtsuhoObject& orb = Hold(test.actor, 920, 0, 88);
    orb.action_values[2] = 89;
    orb.Update();
    assert(orb.parameters[0] == 90 && orb.parameters[1] == 300 && orb.layer == -1);
    assert(fabsf(orb.position.x - 370) < 0.001f && orb.position.y == 75 && orb.scale.x == 0.75f);
    test.actor.sequence = 3;
    orb.Update();
    assert(orb.action_data[0] == 1 && orb.action_values[1] == 44);
    orb.action_values[1] = 1;
    orb.action_data[2] = 40;
    orb.Update();
    assert(!orb.lifetime && orb.sequence_time == 2 && played_sound == 81);
    assert(test.pool.Active().size() == 11);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    CharacterObject* impact = *++it;
    assert(impact->sequence == 1 && impact->parameters[0] == 40 && impact->layer == -1);
    assert((*++it)->sequence == 4);
    for (int i = 0; i < 8; ++i) {
        CharacterObject* spark = *++it;
        assert(spark->sequence == 5 && spark->parameters[0] >= i * 45 && spark->parameters[0] < i * 45 + 30);
    }
    test.actor.attack_frame = 0;
}

void TestStorySpiral(Fixture& test) {
    for (int difficulty = 0; difficulty <= 3; ++difficulty) {
        g_Difficulty = difficulty;
        UtsuhoObject& orb = Hold(test.actor, 930, 0);
        assert(orb.linked_children.size() == 4 + difficulty * 2);
        orb.scale.x = 0.98f;
        orb.Update();
        assert(orb.position.x == 86 && orb.position.y == 60 && orb.collision_limit == 1);
        assert(orb.sequence == 1 && !orb.sequence_time && orb.scale.x == 1 && orb.scale.y == 1);
        orb.duration = 1000;
        orb.parameters[1] = 959;
        orb.Update();
        assert(orb.parameters[1] == 960 && orb.action_data[0] == 2 && !orb.sequence_time);
        const size_t before = test.pool.Active().size();
        orb.Update();
        assert(orb.action_data[1] && !orb.collision_limit && test.pool.Active().size() == before + 13);
        orb.Update();
        assert(test.pool.Active().size() == before + 13 && orb.sequence_time == 2);
        test.pool.ClearObjects();
    }
}

void TestStoryDust(Fixture& test) {
    CharacterFrameData origin;
    origin.effect_x = 20;
    origin.effect_y = 10;
    test.actor.attack_frame = &origin;
    UtsuhoObject& dust = Hold(test.actor, 970, 0, 0, 20);
    dust.rotation.z = 12;
    dust.action_values[0] = -3;
    dust.scale.x = 1;
    dust.channels.alpha = 240;
    dust.Update();
    assert(dust.position.x == 361 && dust.position.y == 50 && dust.parameters[1] == 19);
    assert(dust.scale.x == 0.98f && dust.scale.y == dust.scale.x && dust.rotation.z == 9);
    assert(dust.channels.alpha == 255 && !dust.action_data[0] && !dust.action_data[1]);
    dust.Update();
    assert(dust.action_data[0] == 2 && dust.action_data[1] == 1);
    assert(dust.rotation.z == 6 && dust.channels.alpha == 250 && dust.sequence_time == 2);
    dust.channels.alpha = 5;
    dust.Update();
    assert(!dust.lifetime && dust.rotation.z == 3 && dust.sequence_time == 2);

    UtsuhoObject& interrupted = Hold(test.actor, 970, 1, 0, 20);
    interrupted.rotation.z = 9;
    interrupted.action_values[0] = 4;
    interrupted.channels.alpha = 30;
    test.actor.action = 100;
    interrupted.Update();
    assert(interrupted.action_data[0] == 2 && !interrupted.action_data[1]);
    assert(interrupted.channels.alpha == 25 && interrupted.rotation.z == 13);
    assert(interrupted.position.x == 361 && interrupted.position.y == 50);
    assert(interrupted.sequence_time == 1);
    test.actor.attack_frame = 0;
}

void TestStoryBackdrop(Fixture& test) {
    SetFrameOrigin(970, 2);
    UtsuhoObject& strip = Hold(test.actor, 970, 2);
    strip.action_values[1] = 174;
    strip.parameters[3] = 1;
    strip.Update();
    assert(strip.channels.alpha == 255 && strip.action_values[0] == 4 && !strip.position.x);
    strip.action_values[1] = 354;
    strip.Update();
    assert(!strip.lifetime && strip.channels.alpha == 1 && strip.sequence_time == 1);
    UtsuhoObject& cloud = Hold(test.actor, 970, 5, 295, -2);
    cloud.parameters[3] = 10;
    cloud.Update();
    assert(cloud.position.x == 98 && cloud.position.y == 295 && cloud.channels.alpha == 25);
    cloud.sequence_time = 10;
    cloud.Update();
    assert(cloud.position.x == 96 && cloud.channels.alpha == 10);
}

void TestSatellite(Fixture& test) {
    CharacterFrameData point;
    point.anchor_x = 20;
    point.anchor_y = 10;
    point.unknown_a0[0] = 0;
    test.actor.attack_frame = &point;
    UtsuhoObject& anchor = Hold(test.actor, 990, 0);
    UtsuhoObject& moon = *anchor.linked_children.front();
    moon.duration = 1000;
    anchor.Update();
    assert(anchor.position.x == 132 && anchor.position.y == 59);
    moon.Update();
    assert(moon.trail && moon.channels.alpha == 255 && moon.action_data[0] == 1 && moon.layer == -1);
    assert(moon.position.y > anchor.position.y && moon.position.x < anchor.position.x);
    point.unknown_a0[0] = 1;
    moon.Update();
    assert(!moon.trail && !moon.action_data[0] && !moon.channels.alpha);
    test.actor.attack_frame = 0;
}

void TestGuard(Fixture& test) {
    UtsuhoObject& guard = Hold(test.actor, 998, 0);
    test.actor.guard_effect_active = 1;
    for (short action = 150; action <= 158; ++action) {
        test.actor.action = action;
        guard.Update();
        assert(guard.position.x == 343 && guard.position.y == (action >= 154 && action <= 157 ? 120 : 192));
        assert(test.actor.guard_effect_active && !guard.action_data[0]);
    }
    test.actor.action = 159;
    guard.Update();
    assert(!test.actor.guard_effect_active && guard.action_data[0]);
    guard.channels.alpha = 20;
    guard.Update();
    assert(!guard.channels.alpha && guard.lifetime);
    guard.Update();
    assert(!guard.lifetime && guard.sequence_time == 11);
}

void TestActorCarry(Fixture& test) {
    UtsuhoObject& carrier = Hold(test.actor, 999, 0);
    carrier.duration = 1;
    carrier.Update();
    assert(test.actor.position.x == 100 && carrier.sequence == 1 && !carrier.sequence_time);
    assert(carrier.speed.x == 15 && carrier.speed.y == 15 && carrier.gravity.y == 0.2f);
    carrier.Update();
    assert(test.actor.position.x == 100 && carrier.position.x == 85 && carrier.speed.y == 14.8f);
    carrier.position.x = -201;
    carrier.Update();
    assert(test.actor.position.x == -201 && !carrier.lifetime && carrier.position.x == -201);
}

void TestShotRelease(Fixture& test) {
    CharacterFrameData hand;
    hand.effect_x = 20;
    hand.effect_y = -12;
    test.actor.attack_frame = &hand;
    test.actor.action = 400;
    test.actor.sequence = 2;
    test.actor.aim_angle = 12;
    test.actor.sounds[0] = 98;
    test.actor.release_light_shot = true;
    UtsuhoObject& shot = Hold(test.actor, 800, 5);
    assert(shot.trail);
    shot.Update();
    assert(shot.position.x == 340 && shot.position.y == 69 && shot.direction == 1);
    assert(shot.sequence == 6 && shot.action_data[1] == 1 && !shot.sequence_time);
    shot.duration = 1000;
    for (int i = 0; i < 17; ++i) {
        shot.Update();
        assert(test.pool.Active().size() == 2 + i / 2);
        const CharacterObject* ray = test.pool.Active().back();
        assert(ray->action == 800 && ray->sequence == 4 && ray->parameters[1] == 17.5f);
        assert(ray->parameters[0] == -28 + (i / 2) * 10 && played_sound == 98);
    }
    assert(shot.action_values[0] == 9 && shot.action_data[0] == 1);
    test.actor.action = 0;
    UtsuhoObject& lost = Hold(test.actor, 800, 5);
    lost.Update();
    assert(!lost.trail && lost.action_data[0] == 1 && !lost.sequence_time);
    test.actor.attack_frame = 0;
}

void TestSupernovaCharge(Fixture& test) {
    UtsuhoObject& glow = Hold(test.actor, 864, 4);
    test.actor.glow_intensity = 254;
    glow.Update();
    assert(glow.position.x == 400 && glow.position.y == 160);
    assert(glow.action_data[0] == 1 && test.actor.glow_intensity == 254);
    assert(glow.linked_children.size() == 1 && glow.linked_children.front()->sequence == 2);
    glow.Update();
    assert(glow.action_data[0] == 2 && test.actor.glow_intensity == 255);
    test.actor.action = 100;
    glow.Update();
    assert(glow.action_data[0] == 2 && glow.scale.x == 1.02f && glow.scale.y == glow.scale.x);
    test.actor.action = 0;
    glow.Update();
    glow.Update();
    assert(glow.action_data[0] == 4 && test.actor.glow_intensity == 255);
    test.actor.hp = 0;
    glow.Update();
    assert(!glow.lifetime && !test.actor.glow_intensity && glow.sequence_time == 5);
}

void TestRisingCores(Fixture& test) {
    const short ids[] = {802, 809};
    for (int i = 0; i < 2; ++i) {
        UtsuhoObject& core = Hold(test.actor, ids[i], 0, 0, 29.5f);
        const size_t before = test.pool.Active().size();
        core.Update();
        assert(core.parameters[1] == 30 && core.position.x == 70 && core.position.y == 60);
        assert(core.sequence_time == 1 && test.pool.Active().size() == before + 2);
        assert(test.pool.Active().back()->action == ids[i] && test.pool.Active().back()->sequence == 4);
        core.collision_limit = 0;
        core.Update();
        assert(core.channels.alpha == 248 && core.channels.green == 248);
        assert(core.channels.blue == 248 && core.channels.red == 255);
        test.pool.ClearObjects();
    }
}

void TestDetachedColumn(Fixture& test) {
    UtsuhoObject& cap = Hold(test.actor, 803, 0);
    cap.scale.y = cap.scale.x = 0.012f;
    cap.Update();
    assert(cap.scale.x == cap.scale.y && cap.scale.x > 0.01f && cap.sequence_time == 1);
    cap.Update();
    assert(!cap.lifetime && cap.sequence_time == 1);
}

void TestFallingSpark(Fixture& test) {
    UtsuhoObject& spark = Hold(test.actor, 804, 0);
    spark.collision = AttackObject::kGrazed;
    spark.Update();
    assert(!spark.collision && spark.collision_limit == 2 && spark.position.x == 96);
    spark.position.y = 0;
    spark.Update();
    assert(spark.sequence == 1 && !spark.sequence_time && spark.position.x == 92);
    assert(spark.scale.x == 2 && spark.scale.y == 2);
    spark.Update();
    assert(spark.action_data[0] == 1 && spark.channels.alpha == 245);
}

void TestEruptionBoundary(Fixture& test) {
    test.actor.action = 500;
    UtsuhoObject& ring = Hold(test.actor, 810, 5, 0, 150);
    assert(ring.action_values[2] == 100 && !ring.collision_limit);
    ring.channels.alpha = 225;
    ring.parameters[3] = 2;
    ring.sequence_time = 1;
    ring.Update();
    assert(ring.channels.alpha == 255 && ring.collision_limit == 99);
    assert(!ring.action_data[1] && ring.parameters[1] == 144 && ring.sequence_time == 2);
    ring.Update();
    assert(ring.action_data[1] == 1 && !ring.collision_limit && ring.sequence_time == 2);
    ring.Update();
    assert(ring.channels.alpha == 245 && ring.sequence_time == 3);
}

void TestSparkAttraction(Fixture& test) {
    CharacterFrameData point;
    point.anchor_x = 20;
    point.anchor_y = -30;
    test.actor.attack_frame = &point;
    test.actor.action = 510;
    test.actor.sequence = 1;
    UtsuhoObject& orb = Hold(test.actor, 812, 0);
    orb.Update();
    assert(orb.speed.x == -160 && orb.speed.y == 15);
    assert(orb.position.x == 260 && orb.position.y == 75 && test.pool.Active().size() == 3);
    assert(test.pool.Active().back()->sequence == 1);
    test.actor.sequence = 4;
    orb.Update();
    assert(!orb.lifetime && orb.sequence_time == 1 && test.pool.Active().size() == 4);
    assert(test.pool.Active().back()->sequence == 2);
    test.actor.attack_frame = 0;
}

void TestDetachedMask(Fixture& test) {
    UtsuhoObject& mask = Hold(test.actor, 816, 8);
    mask.channels.alpha = 15;
    mask.Update();
    assert(mask.action_data[0] == 1 && mask.channels.alpha == 15);
    mask.Update();
    assert(!mask.channels.alpha && mask.channels.red == 240 && mask.channels.green == 240);
    mask.Update();
    assert(!mask.lifetime && mask.sequence_time == 2);
}

void TestRushOrigin(Fixture& test) {
    test.actor.action = 534;
    test.actor.sequence = 1;
    UtsuhoObject& flare = Hold(test.actor, 817, 0);
    flare.Update();
    assert(flare.position.x == 400 && flare.position.y == 60 && flare.sequence_time == 1);
    test.actor.sequence = 2;
    test.actor.position.x = 500;
    flare.Update();
    assert(!flare.lifetime && flare.position.x == 500 && flare.sequence_time == 1);
}

void TestEmberTint(Fixture& test) {
    UtsuhoObject& flare = Hold(test.actor, 822, 0);
    flare.scale.x = 1;
    flare.action_values[0] = 0.01f;
    flare.channels.alpha = 10;
    flare.Update();
    assert(flare.scale.x == 1.01f && flare.scale.y == flare.scale.x);
    assert(flare.action_values[0] == 0.005f && !flare.channels.alpha);
    assert(flare.channels.blue == 245 && flare.channels.green == 245 && flare.channels.red == 255);
    flare.Update();
    assert(!flare.lifetime && flare.sequence_time == 1);
}

void TestJetDelay(Fixture& test) {
    for (int level = 1; level <= 2; ++level) {
        test.actor.sounds[67] = 78;
        test.actor.skill_levels[3] = static_cast<char>(level);
        UtsuhoObject& jet = Hold(test.actor, 825, 1, 40);
        jet.sequence_time = 29;
        jet.Update();
        assert(jet.lifetime && jet.sequence_time == 30 && test.pool.Active().size() == 1);
        jet.Update();
        assert(!jet.lifetime && jet.sequence_time == 30 && played_sound == 78);
        std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
        CharacterObject& burst = **++it;
        assert(burst.action == 825 && burst.sequence == (level == 1 ? 2 : 4));
        assert(burst.parameters[0] == 40 && burst.parameters[1] == 2);
        test.pool.ClearObjects();
    }
}

void TestOrbitFlash(Fixture& test) {
    UtsuhoObject& flash = Hold(test.actor, 827, 7);
    flash.scale.x = 1;
    flash.channels.alpha = 10;
    flash.Update();
    assert(flash.scale.x == 1.015f && flash.scale.y == flash.scale.x && !flash.channels.alpha);
    flash.Update();
    assert(!flash.lifetime && flash.sequence_time == 1);
}

void TestAttachedAuras(Fixture& test) {
    UtsuhoObject& aura = Hold(test.actor, 848, 0);
    test.actor.action = 322;
    aura.Update();
    assert(aura.position.x == 400 && aura.position.y == 60 && aura.lifetime);
    test.actor.action = 418;
    aura.Update();
    test.actor.action = 696;
    aura.Update();
    test.actor.action = 500;
    aura.Update();
    assert(!aura.lifetime && aura.sequence_time == 3);

    test.actor.sequence = 1;
    UtsuhoObject& hand = Hold(test.actor, 849, 0);
    hand.Update();
    assert(hand.position.x == 291 && hand.position.y == 144 && hand.sequence_time == 1);
    test.actor.hit_stop = 3;
    test.actor.position.x = 500;
    hand.Update();
    assert(hand.position.x == 391 && hand.sequence_time == 1);
    test.actor.sequence = 2;
    hand.Update();
    assert(!hand.lifetime);
}

void TestSpellCharging(Fixture& test) {
    test.actor.action = 601;
    test.actor.sequence = 1;
    UtsuhoObject& light = Hold(test.actor, 851, 0);
    light.Update();
    assert(light.position.x == 278 && light.position.y == 198);
    assert(light.scale.x == light.scale.y && fabsf(light.scale.x - 0.11f) < 0.001f);
    test.actor.sequence = 3;
    light.Update();
    assert(light.action_data[0] == 1 && light.channels.alpha == 250 && light.channels.red == 255);

    test.actor.action = 602;
    test.actor.sequence = 1;
    UtsuhoObject& ray = Hold(test.actor, 852, 0);
    ray.Update();
    assert(ray.position.x == 375 && ray.position.y == 210 && ray.scale.y == 0.251f);
    ray.sequence_time = 3;
    ray.scale.y = 1.5f;
    ray.collision = AttackObject::kHitContact;
    ray.Update();
    assert(!ray.collision && ray.collision_limit == 1 && ray.scale.y == 1.501f);
}

void TestSpiral(Fixture& test) {
    test.actor.action = 604;
    for (int i = 0; i < 2; ++i) {
        test.actor.sequence = 2;
        UtsuhoObject& flare = Hold(test.actor, 854, i ? 5 : 0, i ? 8.0f : -10.0f);
        flare.action_data[0] = 89;
        flare.action_values[0] = i ? 8.0f : 10.0f;
        flare.action_values[2] = 0.95f;
        flare.action_values[3] = 10;
        flare.action_values[4] = 2;
        flare.Update();
        assert(flare.action_data[0] == 90 && !flare.action_data[1]);
        assert(flare.action_values[1] == (i ? 450 : 270) && flare.parameters[0] == 0);
        assert(flare.action_values[3] == 12 && flare.action_values[4] == 2.05f);
        assert(flare.position.x == (i ? -50 : 130) && flare.position.y == 172);
        assert(flare.scale.x == 1 && flare.scale.y == 1 && flare.collision_limit == 99);
        assert(flare.linked_children.size() == 1 && flare.linked_children.front()->sequence == 1);
        test.actor.sequence = 3;
        flare.Update();
        assert(flare.action_data[1] == 1 && flare.parameters[0] == (i ? -8 : 10));
        assert(flare.layer == (i ? 1 : -1) && flare.linked_children.size() == 1);
    }
}

void TestSpellDecay(Fixture& test) {
    UtsuhoObject& flare = Hold(test.actor, 854, 0);
    flare.action_data[1] = 1;
    flare.collision_limit = 2;
    flare.scale.x = 1;
    flare.Update();
    assert(!flare.collision_limit && flare.scale.x == 0.8f && flare.scale.y == flare.scale.x);
    assert(flare.channels.alpha == 250 && flare.channels.blue == 250 && flare.channels.red == 255);

    UtsuhoObject& sun = Hold(test.actor, 856, 0);
    sun.Update();
    assert(sun.action_data[0] == 2 && sun.collision_limit == 99 && !sun.sequence_time);
    sun.Update();
    assert(!sun.collision_limit && sun.channels.alpha == 249 && sun.sequence_time == 1);
    assert(sun.channels.green == 249 && sun.channels.red == 249 && sun.channels.blue == 255);

    UtsuhoObject& plasma = Hold(test.actor, 863, 2, 0, 0.5f);
    plasma.scale.x = 1;
    plasma.Update();
    assert(plasma.scale.x == 1.5f && plasma.scale.y == plasma.scale.x);
    assert(plasma.parameters[1] == 0.475f && plasma.channels.alpha == 249);
}

void TestSpellTransition(Fixture& test) {
    UtsuhoObject& spark = Hold(test.actor, 857, 1);
    spark.sequence_time = 9;
    spark.Update();
    assert(spark.sequence == 1 && spark.sequence_time == 10);
    spark.Update();
    assert(spark.sequence == 2 && !spark.sequence_time);
}

void TestSpellAuras(Fixture& test) {
    test.actor.action = 608;
    test.actor.sequence = 1;
    UtsuhoObject& aura = Hold(test.actor, 858, 0);
    aura.Update();
    assert(aura.position.x == 400 && aura.position.y == 60 && aura.sequence_time == 1);
    test.actor.sequence = 2;
    aura.Update();
    assert(!aura.lifetime && aura.sequence_time == 1);

    test.actor.action = 609;
    UtsuhoObject& halo = Hold(test.actor, 859, 2);
    halo.Update();
    assert(halo.position.x == 400 && halo.position.y == 60 && halo.sequence_time == 1);
    test.actor.action = 659;
    test.actor.sequence = 3;
    halo.Update();
    test.actor.sequence = 4;
    halo.Update();
    assert(!halo.lifetime && halo.sequence_time == 2);
}

void TestCoronaTimer(Fixture& test) {
    UtsuhoObject& corona = Hold(test.actor, 861, 0);
    corona.action_data[2] = 598;
    const size_t before = test.pool.Active().size();
    corona.Update();
    assert(corona.position.x == 400 && corona.position.y == 210 && corona.collision_limit == 20);
    assert(test.pool.Active().size() == before + 1 && test.pool.Active().back()->sequence == 5);
    corona.Update();
    assert(corona.action_data[2] == 600 && corona.action_data[0] == 1 && !corona.collision_limit);
    corona.Update();
    assert(corona.channels.alpha == 250 && corona.channels.blue == 250 && corona.channels.red == 255);
}

void TestChargeGlow(Fixture& test) {
    test.actor.action = 301;
    UtsuhoObject& glow = Hold(test.actor, 989, 0, 32, 40);
    glow.sequence_time = 119;
    glow.Update();
    assert(glow.position.x == 368 && glow.position.y == 100 && glow.sequence_time == 120);
    test.actor.hit_stop = 1;
    glow.Update();
    assert(!glow.sequence && glow.sequence_time == 120);
    test.actor.hit_stop = 0;
    glow.Update();
    assert(glow.sequence == 2 && !glow.sequence_time && !glow.linked_children.empty());
    assert(glow.linked_children.back()->parameters[2] == 3);
    test.actor.action = 299;
    glow.Update();
    assert(!glow.lifetime);
}

void TestParticles(Fixture& test) {
    UtsuhoObject& emitter = Hold(test.actor, 980, 0, 0, 2);
    emitter.Update();
    assert(test.pool.Active().size() == 2);
    CharacterObject& particle = *test.pool.Active().back();
    assert(particle.sequence == 1 && particle.parameters[0] == emitter.action_values[0]);
    particle.Update();
    assert(particle.channels.alpha == 5 && particle.speed.y == 1.01f);
    emitter.Update();
    emitter.Update();
    assert(!emitter.lifetime && emitter.sequence_time == 3);
}

void Run(void (*check)(Fixture&)) {
    Fixture test(kUtsuho, 20);
    test.actor.action = 0;
    test.actor.direction = 1;
    test.actor.position.x = 400;
    test.actor.position.y = 60;
    test.actor.hp = 1000;
    check(test);
    test.pool.ClearObjects();
}

} // namespace

int main() {
    Run(TestShot);
    Run(TestShotFlare);
    Run(TestFadeAndBounds);
    Run(TestOrbitPosition);
    Run(TestRush);
    Run(TestRingRelease);
    Run(TestRingDelay);
    Run(TestPillar);
    Run(TestPillarFlames);
    Run(TestCoreRelease);
    Run(TestOrbitTracking);
    Run(TestExplosion);
    Run(TestCluster);
    Run(TestSunEruption);
    Run(TestSunSpin);
    Run(TestPlasmaReach);
    Run(TestSunShield);
    Run(TestCoronaVolley);
    Run(TestStoryShots);
    Run(TestStoryStreak);
    Run(TestStoryOrbit);
    Run(TestStorySpiral);
    Run(TestStoryDust);
    Run(TestStoryBackdrop);
    Run(TestSatellite);
    Run(TestGuard);
    Run(TestActorCarry);
    Run(TestShotRelease);
    Run(TestSupernovaCharge);
    Run(TestRisingCores);
    Run(TestDetachedColumn);
    Run(TestFallingSpark);
    Run(TestEruptionBoundary);
    Run(TestSparkAttraction);
    Run(TestDetachedMask);
    Run(TestRushOrigin);
    Run(TestEmberTint);
    Run(TestJetDelay);
    Run(TestOrbitFlash);
    Run(TestAttachedAuras);
    Run(TestSpellCharging);
    Run(TestSpiral);
    Run(TestSpellDecay);
    Run(TestSpellTransition);
    Run(TestSpellAuras);
    Run(TestCoronaTimer);
    Run(TestChargeGlow);
    Run(TestParticles);
    return 0;
}
