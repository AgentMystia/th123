#include "object_setup_fixture.h"
#include "battle/battle_manager.h"
#include "battle/info_manager.h"
#include "../support/hud_design.h"
#include "core/math.h"
#include "fighters/sanae.h"

#include <list>
#include <map>

struct PlayerProfile;
PlayerProfile* Profile(int) { assert(false); return 0; }
std::map<unsigned int, short> g_TrackLabels;
unsigned int CurrentTrackKey() { assert(false); return 0; }

CBattleManagerBase* g_BattleManager;
void CBattleManagerBase::ApplyDamage(AttackObject*, Character*, int, int, short, bool) {
    assert(false);
}

template CHandleManagerEx<SanaeObject>::~CHandleManagerEx();
void Sanae::Update() { assert(false); }
void Sanae::InitializeAction() { assert(false); }
void Sanae::HandleInput() { assert(false); }
void Sanae::CpuInput() { assert(false); }
void Sanae::StoryInput() { assert(false); }
bool Sanae::HandleCustomEvent(int) { assert(false); return false; }

namespace {

typedef ObjectFixture<Sanae, SanaeObject> Fixture;

// Keep the active frame across ticks unless the test selects a transition.
SanaeObject& Hold(Sanae& actor, short action, int sequence, float angle = 0, float speed = 4,
                  float extra = 0) {
    float args[] = {angle, speed, static_cast<float>(sequence), extra};
    SanaeObject& object = CreateAtTestPoint<SanaeObject>(actor, action, args);
    object.duration = 1000;
    return object;
}

void SetFrameOrigin(short action, int sequence) {
    CharacterFrameData& frame = g_CommonCharacterPatterns[action][sequence].frames[0];
    frame.x = 7;
    frame.y = 9;
}

void TestShotRelease(Fixture& test) {
    test.actor.action = 400;
    test.actor.assist_active[0] = false;
    test.actor.wind_speed = 2;
    SanaeObject& orb = Hold(test.actor, 800, 0);
    assert(test.pool.Active().size() == 4 && orb.linked_children.size() == 1);
    orb.Update();
    assert(!orb.action_data[0] && !orb.trail && orb.sequence_time == 1);
    assert(orb.position.x == 102 && orb.position.y == 60);
    test.actor.assist_active[0] = true;
    orb.Update();
    assert(orb.action_data[0] == 1 && orb.trail && orb.collision_limit == 1);
    assert(orb.parameters[1] == 15 && orb.position.x == 89);
    SanaeObject& layer = *orb.linked_children.front();
    layer.Update();
    assert(layer.position.x == orb.position.x && layer.direction == orb.direction);
    orb.sequence_time = 181;
    orb.Update();
    assert(orb.sequence == 3 && !orb.sequence_time && test.pool.Active().size() == 5);
    layer.Update();
    assert(!layer.lifetime);
    const CharacterObject* flash = test.pool.Active().back();
    assert(flash->action == 800 && flash->sequence == 3 && flash->position.x == 89);
}

void TestComet(Fixture& test) {
    test.actor.sounds[3] = 99;
    SanaeObject& comet = Hold(test.actor, 802, 0);
    comet.position.y = 0;
    comet.Update();
    assert(!comet.lifetime && played_sound == 99 && !comet.sequence_time);
    assert(test.pool.Active().size() == 19);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    assert((*++it)->sequence == 1);
    for (int seq = 2; seq <= 3; ++seq) {
        for (int i = 0; i < 8; ++i) {
            CharacterObject* part = *++it;
            assert(part->action == 802 && part->sequence == seq && part->owner == &test.actor);
            assert(part->parameters[0] >= 0 && part->parameters[0] < 360);
        }
    }
    assert((*++it)->sequence == 4 && ++it == test.pool.Active().end());
}

void TestChainWave(Fixture& test) {
    // A wave reaching the edge with exactly the minimum scale still propagates.
    for (int pass = 0; pass < 3; ++pass) {
        SanaeObject& wave = Hold(test.actor, 811, 0, 0, pass == 2 ? 0.74f : 0.75f);
        wave.position.x = pass == 1 ? 79.0f : 80.0f;
        wave.frame = 5;
        wave.frame_time = 0;
        wave.Update();
        assert(!wave.collision_limit && test.pool.Active().size() == (pass ? 7 : 8));
        std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
        if (!pass) {
            const CharacterObject* next = *++it;
            assert(!next->sequence && next->parameters[1] == 0.55f && next->position.x == 0);
        }
        for (int i = 0; i < 6; ++i) {
            CharacterObject* piece = *++it;
            assert(piece->sequence == 1 && piece->parameters[0] <= -60 && piece->parameters[0] > -120);
        }
        test.pool.ClearObjects();
    }
}

void TestFrogDuration(Fixture& test) {
    const int times[] = {15, 40, 40, 50, 60};
    for (int level = 0; level <= 4; ++level) {
        test.actor.skill_levels[1] = static_cast<char>(level);
        SanaeObject& frog = Hold(test.actor, 815, 7, 0, 0.5f);
        frog.sequence_time = times[level] - 1;
        frog.Update();
        assert(!frog.action_data[0] && frog.sequence_time == times[level]);
        frog.Update();
        assert(frog.action_data[0] == 1 && !frog.collision_limit);
    }
    SanaeObject& spell = Hold(test.actor, 853, 7, 0, 0.5f);
    spell.sequence_time = 59;
    spell.Update();
    assert(!spell.action_data[0]);
    spell.Update();
    assert(spell.action_data[0] == 1 && !spell.collision_limit);
}

void TestSnake(Fixture& test) {
    SanaeObject& snake = Hold(test.actor, 816, 0, 30, 5);
    snake.sequence_time = 20;
    snake.Update();
    assert(!snake.lifetime && snake.sequence_time == 20 && test.pool.Active().size() == 5);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    CharacterObject* head = *++it;
    assert(head->sequence == 1 && head->parameters[1] == 5 && head->parameters[3] == -1);
    assert((*++it)->sequence == 2 && (*++it)->sequence == 3 && (*++it)->sequence == 4);
    SanaeObject& missile = Hold(test.actor, 816, 1, 0, 20, 1);
    missile.position.x = 100;
    missile.position.y = 50;
    missile.Update();
    assert(missile.parameters[0] == -90 && !missile.parameters[1]);
    assert(test.pool.Active().back()->sequence == 4);
#ifndef TH123_MATCH_RETAIL_LAYOUT
    assert(!test.pool.Active().back()->parameters[3]);
#endif
}

void TestWindScroll(Fixture& test) {
    test.actor.wind_angle = 30;
    test.actor.wind_speed = 6.25f;
    test.actor.grayscale_time = 2;
    SanaeObject& wind = Hold(test.actor, 950, 0);
    capture.uv_updates = 0;
    wind.Update();
    assert(wind.rotation.z == -30 && wind.channels.alpha == 127 && wind.ignore_time_stop);
    assert(capture.uv_updates == 1 && capture.uv_x == -10 && !capture.uv_y);
    test.actor.action = 214;
    test.actor.sequence = 0;
    test.actor.grayscale_time = 0;
    wind.Update();
    assert(wind.action_data[0] == 1 && !wind.ignore_time_stop && wind.sequence_time == 1);
    assert(capture.uv_updates == 1);
    wind.Update();
    assert(wind.channels.alpha == 117 && capture.uv_updates == 2 && capture.uv_x == -20);
}

void TestStoryStone(Fixture& test) {
    test.actor.sounds[38] = 88;
    for (int level = 0; level <= 3; ++level) {
        g_Difficulty = level;
        SanaeObject& jumping = Hold(test.actor, 910, 5);
        jumping.action_data[1] = static_cast<short>(level + 2);
        jumping.Update();
        assert(jumping.sequence == 6 && jumping.action_data[1] == level + 3);
        assert(jumping.speed.x >= 2 && jumping.speed.x < 4 && jumping.speed.y >= 6 && jumping.speed.y < 10);
        jumping.speed.y = -1;
        jumping.position.y = 0;
        jumping.Update();
        assert(jumping.sequence == 5 && !jumping.speed.x && !jumping.speed.y);
        assert(jumping.action_data[0] >= 20 && jumping.action_data[0] < 40);
        jumping.sequence_time = jumping.action_data[0];
        jumping.Update();
        assert(!jumping.lifetime && test.pool.Active().size() == 8 && played_sound == 88);
        assert(test.pool.Active().back()->sequence == 7);
        test.pool.ClearObjects();
    }
    SanaeObject& nearby = Hold(test.actor, 910, 5);
    nearby.position.x = test.actor.position.x - 75;
    nearby.position.y = test.actor.position.y + 100;
    nearby.action_data[0] = 20;
    nearby.Update();
    assert(!nearby.lifetime && test.pool.Active().size() == 8);
#ifndef TH123_MATCH_RETAIL_LAYOUT
    g_Difficulty = 4;
    SanaeObject& stone = Hold(test.actor, 910, 5);
    stone.action_data[1] = 2;
    stone.Update();
    assert(stone.sequence == 6 && stone.action_data[1] == 3);
#endif
}

class TestHud : public CInfoManagerBase {
public:
    virtual void Initialize() { assert(false); }
    virtual void Update() { assert(false); }
    virtual void Render() { assert(false); }
    virtual void CreateSpiritEffect(int, int, int) { assert(false); }
};

void TestAssistBars(Fixture& test) {
    TestHud hud;
    g_InfoManager = &hud;
    hud.slide_time = 0;
    const int x[] = {82, 177};
    for (int seq = 3; seq <= 6; ++seq) {
        SetFrameOrigin(996, seq);
    }
    for (int side = 0; side <= 1; ++side) {
        test.actor.player_index = side;
        for (int slot = 0; slot <= 1; ++slot) {
            const int ready = slot * 2 + 3;
            SanaeObject& bar = Hold(test.actor, 996, ready);
            test.actor.assist_durations[slot] = 120;
            test.actor.assist_cooldowns[slot] = 0;
            bar.Update();
            assert(bar.action_values[1] == 79 && bar.channels.alpha == 255);
            assert(bar.position.x == (side ? 640 - x[slot] : x[slot]) && bar.position.y == 422);
            assert(bar.direction == (side ? -1 : 1));
            test.actor.assist_cooldowns[slot] = 150;
            bar.Update();
            assert(bar.sequence == ready + 1 && !bar.sequence_time);
            bar.duration = 1000;
            bar.Update();
            assert(!bar.action_values[1]);
            test.actor.assist_cooldowns[slot] = 60;
            bar.Update();
            assert(bar.action_values[1] == 39.5f);
            test.actor.assist_cooldowns[slot] = 0;
            bar.Update();
            assert(bar.sequence == ready && !bar.sequence_time);
        }
    }
    hud.slide_time = 1;
    test.actor.assist_cooldowns[0] = test.actor.assist_cooldowns[1] = 1;
    SanaeObject& left = Hold(test.actor, 996, 7);
    SanaeObject& right = Hold(test.actor, 996, 8);
    left.Update();
    right.Update();
    assert(!left.channels.alpha && right.channels.alpha == 255);
    g_InfoManager = 0;
}

void TestFan(Fixture& test) {
    CharacterFrameData hand;
    hand.effect_x = 32;
    hand.effect_y = 15;
    test.actor.attack_frame = &hand;
    test.actor.action = 412;
    test.actor.sequence = 1;
    test.actor.assist_active[1] = true;
    for (int pass = 0; pass < 3; ++pass) {
        test.actor.action_data[0] = pass == 1;
        SanaeObject& fan = Hold(test.actor, 806, pass == 2 ? 6 : 0);
        fan.Update();
        const int count = pass ? 7 : 5;
        assert(!fan.lifetime && !fan.sequence_time && fan.position.x == 432 && fan.position.y == 45);
        assert(test.pool.Active().size() == 4 + 2 * count);
        std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
        assert((*++it)->sequence == 1 && (*++it)->sequence == 2);
        for (int i = 0; i < count; ++i) {
            CharacterObject* bolt = *++it;
            assert(bolt->sequence == 4 && bolt->parameters[1] == 10);
            assert(bolt->parameters[0] == 90 + 20 * (i - count / 2));
            assert((*++it)->sequence == 5);
        }
        assert((*++it)->sequence == 2 && ++it == test.pool.Active().end());
        test.pool.ClearObjects();
    }
    test.actor.attack_frame = 0;
}

void TestTimedAssist(Fixture& test) {
    test.actor.skill_levels[7] = 3;
    SanaeObject& helper = Hold(test.actor, 826, 0);
    helper.Update();
    assert(helper.channels.alpha == 20 && helper.sequence_time == 1);
    assert(test.actor.assist_durations[1] == 260 && test.actor.assist_cooldowns[1] == 290);
    helper.hp = -1;
    helper.Update();
    assert(helper.action_data[0] == 1 && helper.channels.alpha == 255);
    assert(helper.scale.x == 1 && helper.scale.y == 1 && helper.sequence_time == 1);
    helper.Update();
    assert(!helper.collision_limit && helper.channels.alpha == 245 && helper.sequence_time == 1);
    assert(test.actor.assist_durations[1] == 180 && test.actor.assist_cooldowns[1] == 180);
}

void TestBurrowOrbit(Fixture& test) {
    SanaeObject& parent = Hold(test.actor, 827, 10);
    float args[] = {-10, 80, 11};
    parent.SpawnChild(827, 100, 60, -1, 1, args, 3);
    SanaeObject& leaf = *parent.linked_children.front();
    leaf.duration = 1000;
    leaf.Update();
    assert(leaf.parameters[0] == 0 && leaf.position.x == 20 && leaf.position.y == 160);
    assert(!leaf.action_data[1] && leaf.layer == 1);
    parent.speed.y = 2;
    parent.frame = 1;
    leaf.Update();
    assert(leaf.action_data[1] == 1 && leaf.speed.y == 1.5f && leaf.channels.alpha == 245);
    // The leaf moves once in the orbit sequence and again in the common tail.
    assert(leaf.position.y == 163 && leaf.sequence_time == 2);
    parent.speed.y = 12;
    leaf.Update();
    assert(leaf.speed.y == 1 && leaf.position.y == 165);
}

void TestRay(Fixture& test) {
    SetFrameOrigin(860, 2);
    SetFrameOrigin(860, 3);
    SetFrameOrigin(860, 4);
    test.actor.action = 610;
    test.actor.sequence = 3;
    test.actor.frame = 9;
    SanaeObject& head = Hold(test.actor, 860, 0, 0, 3);
    SanaeObject& body = *head.linked_children.front();
    body.duration = 1000;
    head.Update();
    assert(head.position.x == 97 && head.action_values[0] == 3 && head.lifetime);
    body.Update();
    assert(body.action_values[0] == 3 && body.sequence_time == 1);
    test.actor.frame = 10;
    body.Update();
    assert(!body.lifetime && body.sequence_time == 1);
    SanaeObject& overlay = *static_cast<SanaeObject*>(test.pool.Active().back());
    assert(overlay.sequence == 4 && overlay.linked_parent->sequence == 3);
    assert(overlay.parameters[3] == 2 && overlay.linked_parent->parameters[3] == 2);
    head.Update();
    assert(!head.lifetime && head.sequence_time == 1);
}

void TestGroundColumns(Fixture& test) {
    SanaeObject& source = Hold(test.actor, 863, 0);
    source.SetSequence(2);
    source.duration = 1000;
    source.position.x = 20;
    source.sequence_time = 6;
    source.Update();
    assert(test.pool.Active().size() == 3 && source.sequence_time == 7);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    assert((*++it)->position.x == -100 && (*it)->parameters[2] == 3);
    assert((*++it)->position.x == 140 && (*it)->parameters[2] == 3);
    source.position.x = 19;
    source.sequence_time = 6;
    source.Update();
    assert(test.pool.Active().size() == 4 && test.pool.Active().back()->position.x == 139);
    source.sequence_time = 60;
    source.Update();
    assert(!source.lifetime && source.sequence_time == 60);
}

void TestGuardFlash(Fixture& test) {
    test.actor.guard_effect_active = 1;
    const int actions[] = {150, 154, 158};
    const float heights[] = {154, 120, 160};
    SanaeObject& guard = Hold(test.actor, 998, 0);
    for (int i = 0; i < 3; ++i) {
        test.actor.action = static_cast<short>(actions[i]);
        guard.Update();
        assert(guard.position.x == 343 && guard.position.y == heights[i]);
        assert(guard.rotation.z == (i + 1) * 5 && test.actor.guard_effect_active);
    }
    test.actor.action = 0;
    guard.Update();
    assert(guard.action_data[0] && !test.actor.guard_effect_active && guard.channels.alpha == 255);
    guard.channels.alpha = 10;
    guard.Update();
    assert(guard.lifetime && !guard.channels.alpha);
    guard.Update();
    assert(!guard.lifetime && guard.sequence_time == 5);
}

void TestStoryIntro(Fixture& test) {
    test.actor.unknown_86c[1] = test.actor.unknown_86c[2] = 0;
    SanaeObject& main = Hold(test.actor, 981, 0);
    SanaeObject& light = Hold(test.actor, 981, 1);
    main.position.y = 30;
    main.Update();
    light.Update();
    assert(test.actor.unknown_86c[1] && !test.actor.unknown_86c[2]);
    assert(main.position.y == 0 && light.channels.alpha == 5 && light.lifetime);
    main.Update();
    light.Update();
    assert(test.actor.unknown_86c[2] && main.action_data[0] == 1 && !light.lifetime);
    main.action_data[0] = 9;
    main.Update();
    assert(!main.lifetime && main.sequence_time == 2);
}

void TestOrbExpiry(Fixture& test) {
    test.actor.action = 514;
    test.actor.sequence = 3;
    SanaeObject& orb = Hold(test.actor, 812, 0);
    orb.Update();
    assert(orb.sequence == 2 && orb.channels.alpha == 20 && !orb.sequence_time);
    assert(orb.linked_children.size() == 1);
    SanaeObject& ring = *orb.linked_children.front();
    ring.duration = 1000;
    ring.sequence_time = 9;
    orb.position.x = 640;
    ring.Update();
    assert(ring.position.x == 640 && ring.channels.alpha == 25 && ring.sequence_time == 10);
    ring.Update();
    assert(ring.channels.alpha == 15);
    orb.speed.x = 8;
    orb.speed.y = 3;
    orb.position.x = -200;
    orb.duration = 1000;
    orb.Update();
    assert(orb.channels.alpha == 15 && orb.lifetime && orb.sequence_time == 1);
    assert(!orb.speed.x && !orb.speed.y && orb.position.x == -200);
    orb.position.x = -201;
    orb.Update();
    assert(!orb.lifetime && orb.sequence_time == 1);
}

void TestFrogSplash(Fixture& test) {
    const short actions[] = {815, 853};
    for (int i = 0; i < 2; ++i) {
        SanaeObject& ripple = Hold(test.actor, actions[i], 6, 0, 0.5f);
        ripple.sequence_time = 1;
        ripple.Update();
        assert(!ripple.action_data[0] && ripple.parameters[1] == 0.25f);
        ripple.Update();
        assert(ripple.action_data[0] == 1 && ripple.parameters[1] == 0.125f);
        ripple.Update();
        assert(ripple.action_data[0] == 1 && ripple.sequence_time == 4);
        ripple.Update();
        assert(ripple.action_data[0] == 2 && ripple.scale.x == ripple.scale.y);
        ripple.channels.alpha = 10;
        ripple.channels.red = ripple.channels.green = 20;
        ripple.Update();
        assert(ripple.lifetime && !ripple.channels.alpha);
        assert(ripple.channels.red == 20 && ripple.channels.green == 20);
        ripple.Update();
        assert(!ripple.lifetime && ripple.sequence_time == 6);
    }

    const short ids[] = {815, 815, 815, 853, 853};
    const short sequences[] = {8, 16, 17, 8, 16};
    for (int i = 0; i < 5; ++i) {
        SanaeObject& splash = Hold(test.actor, ids[i], sequences[i], 0, 0.5f);
        splash.sequence_time = 5;
        splash.Update();
        assert(splash.parameters[1] == 0.25f && splash.collision_limit == 1);
        splash.Update();
        assert(splash.action_data[0] == 1 && !splash.collision_limit);
        splash.sequence_time = 12;
        splash.Update();
        assert(splash.action_data[0] == 2);
        splash.channels.alpha = 10;
        splash.channels.red = splash.channels.green = 20;
        splash.Update();
        assert(splash.lifetime && !splash.channels.alpha);
        assert(!splash.channels.red && !splash.channels.green);
        splash.Update();
        assert(!splash.lifetime && splash.sequence_time == 14);
    }
}

void TestBurrowCooldown(Fixture& test) {
    test.actor.skill_levels[11] = 3;
    SanaeObject& mask = Hold(test.actor, 827, 0);
    mask.SetSequence(4);
    mask.duration = 1000;
    mask.speed.y = 3;
    mask.Update();
    assert(test.actor.assist_durations[1] == 300 && test.actor.assist_cooldowns[1] == 330);
    assert(mask.speed.y == 2 && mask.position.y == 62 && mask.action_data[1] == 1);
    assert(mask.collision_limit == 3 && mask.mask->position.x == 100);
    mask.SetSequence(5);
    mask.duration = 1000;
    mask.channels.alpha = 10;
    mask.Update();
    assert(test.actor.assist_cooldowns[1] == 300);
    assert(mask.lifetime && !mask.channels.alpha && mask.sequence_time == 1);
    mask.Update();
    assert(!mask.lifetime && mask.sequence_time == 1);
}

void TestSkyPulse(Fixture& test) {
    test.actor.action = 607;
    test.actor.sequence = 2;
    test.actor.sounds[113] = 120;
    SanaeObject& cloud = Hold(test.actor, 857, 2);
    assert(cloud.linked_children.size() == 2);
    cloud.channels.alpha = 225;
    cloud.sequence_time = 13;
    cloud.Update();
    assert(cloud.sequence_time == 1 && cloud.channels.alpha == 255);
    assert(cloud.collision_limit == 99 && cloud.linked_children.size() == 4);
    SanaeObject& halo = *cloud.linked_children.back();
    assert(halo.sequence == 7 && halo.position.y == cloud.position.y + 480);
    halo.duration = 1000;
    halo.Update();
    assert(halo.channels.alpha == 10);
    test.actor.sequence = 3;
    cloud.Update();
    assert(played_sound == 120 && cloud.action_data[0] == 1);
    assert(cloud.sequence == 3 && cloud.collision_limit == 1 && !cloud.sequence_time);
    halo.Update();
    assert(halo.action_data[0] == 2 && halo.channels.alpha == 10);
}


void TestSeedImpact(Fixture& test) {
    SanaeObject& seed = Hold(test.actor, 804, 0, 0, 0);
    seed.position.y = 0;
    seed.Update();
    // The burst starts at full size, its first fade is on the following tick.
    assert(seed.sequence == 1 && !seed.sequence_time && !seed.action_data[0]);
    assert(seed.scale.x == 2 && seed.scale.y == 2 && seed.channels.alpha == 255);
    seed.duration = 1000;
    seed.Update();
    assert(seed.sequence_time == 1 && seed.action_data[0] == 1);
    assert(seed.channels.alpha == 245 && seed.scale.x == seed.scale.y);
}


void TestAnchoredBeam(Fixture& test) {
    test.actor.action = 411;
    test.actor.sequence = 4;
    SanaeObject& beam = Hold(test.actor, 803, 0);
    beam.collision = AttackObject::kHitContact;
    beam.Update();
    assert(!beam.collision && beam.position.x == 356 && beam.position.y == 145);
    test.actor.action = 415;
    beam.collision = AttackObject::kHitContact;
    beam.Update();
    assert(beam.collision && beam.position.x == 352 && beam.position.y == 164);
    test.actor.sequence = 5;
    beam.Update();
    assert(beam.sequence == 2 && !beam.collision_limit && beam.sequence_time == 1);
    beam.sequence_time = 40;
    beam.Update();
    assert(!beam.lifetime && beam.sequence_time == 40);
}

void TestPulseLayers(Fixture& test) {
    SanaeObject& source = Hold(test.actor, 805, 0);
    assert(test.pool.Active().size() == 3);
    std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
    SanaeObject& shadow = *static_cast<SanaeObject*>(*++it);
    assert(shadow.sequence == 1 && shadow.linked_parent == &source);
    source.position.x = 275;
    source.position.y = 70;
    source.direction = 1;
    source.rotation.z = 45;
    source.channels.alpha = 102;
    source.scale.x = 1.25f;
    shadow.Update();
    assert(shadow.position.x == 275 && shadow.position.y == 70 && shadow.direction == 1);
    assert(shadow.rotation.z == 45 && shadow.channels.alpha == 102 && shadow.scale.y == 1.25f);
    CharacterObject& flash = **++it;
    flash.channels.alpha = 20;
    flash.Update();
    assert(!flash.lifetime && !flash.sequence_time);
}

void TestPillarFragment(Fixture& test) {
    SanaeObject& chip = Hold(test.actor, 807, 2, 0, 5);
    chip.rotation.z = 10;
    chip.speed.x = 2;
    chip.speed.y = 3;
    chip.channels.alpha = 15;
    chip.Update();
    assert(!chip.channels.alpha && chip.lifetime && chip.sequence_time == 1);
    assert(chip.rotation.z == 15 && chip.position.x == 98 && fabsf(chip.position.y - 62.65f) < 0.001f);
    chip.Update();
    assert(!chip.lifetime && chip.sequence_time == 1 && chip.position.x == 98);

    SanaeObject& splash = Hold(test.actor, 808, 2);
    splash.scale.x = splash.scale.y = 1;
    splash.Update();
    assert(splash.scale.x == 0.92f && splash.scale.y == 1.1f && splash.channels.alpha == 245);
}

void TestExpandingField(Fixture& test) {
    for (int level = 0; level <= 4; ++level) {
        test.actor.skill_levels[0] = static_cast<char>(level);
        SanaeObject& field = Hold(test.actor, 810, 0, 0, 0);
        field.scale.x = field.action_values[1];
        field.sequence_time = 9;
        field.Update();
        assert(field.scale.x == field.action_values[1] && field.scale.y == field.scale.x);
        assert(field.action_data[0] == 1 && field.sequence_time == 1);
        assert(field.collision_limit == (level == 0 ? 3 : level < 3 ? 4 : 5));
        assert(test.pool.Active().size() == 2 && test.pool.Active().back()->sequence == 2);
        field.collision = AttackObject::kClashLost;
        field.Update();
        assert(field.sequence == 1 && !field.collision_limit && !field.sequence_time);
        test.pool.ClearObjects();
    }
}

void TestEarthImpact(Fixture& test) {
    SanaeObject& rock = Hold(test.actor, 817, 0, 2, 1, 3);
    rock.rotation.z = 0;
    rock.Update();
    assert(rock.rotation.z == 16 && rock.speed.y == 0.25f);
    assert(rock.position.x == 98 && rock.position.y == 60.25f);
    rock.position.y = -1;
    rock.Update();
    assert(!rock.lifetime && rock.sequence_time == 1 && test.pool.Active().size() == 2);
    CharacterObject& impact = *test.pool.Active().back();
    assert(impact.sequence == 1 && impact.parameters[3] == 3 && !impact.position.y);
}

void TestGroundWaveBounds(Fixture& test) {
    test.actor.skill_levels[9] = 1;
    for (int facing = -1; facing <= 1; facing += 2) {
        SanaeObject& wave = Hold(test.actor, 817, 1);
        wave.direction = static_cast<char>(facing);
        wave.sequence_time = 1;
        const float edge = facing < 0 ? -100.0f : 1380.0f;
        wave.position.x = edge - facing * 10;
        wave.Update();
        assert(wave.position.x == edge && wave.lifetime == 1 && wave.sequence_time == 2);
        wave.Update();
        assert(wave.position.x == edge + facing * 10 && !wave.lifetime && wave.sequence_time == 2);
    }
}

void TestPillarTiming(Fixture& test) {
    CharacterFrameData anchor;
    anchor.effect_x = 35;
    anchor.effect_y = -25;
    anchor.unknown_a0[0] = 0;
    test.actor.attack_frame = &anchor;
    for (int level = 0; level <= 4; ++level) {
        test.actor.action = 540;
        test.actor.skill_levels[2] = static_cast<char>(level);
        SanaeObject& shield = Hold(test.actor, 820, 0);
        shield.Update();
        const int duration = level ? (14 - level) * 30 : 480;
        assert(test.actor.assist_durations[0] == duration && test.actor.assist_cooldowns[0] == duration + 30);
        assert(shield.position.x == 435 && shield.position.y == 85 && shield.channels.alpha == 20);
        anchor.unknown_a0[0] = 1;
        shield.Update();
        assert(shield.sequence == 1 && !shield.sequence_time && shield.channels.alpha == 255);
        anchor.unknown_a0[0] = 0;

        test.actor.action = 550;
        test.actor.skill_levels[10] = static_cast<char>(level);
        SanaeObject& drop = Hold(test.actor, 822, 0);
        drop.Update();
        assert(drop.action_values[0] == 1 + level / 2 && drop.position.y == 85);
        assert(test.actor.assist_durations[0] == (11 - level) * 30);
        assert(test.actor.assist_cooldowns[0] == (11 - level) * 30);
        test.pool.ClearObjects();
    }
    test.actor.attack_frame = 0;
}

void TestBeamLayer(Fixture& test) {
    SanaeObject& beam = Hold(test.actor, 821, 0);
    SanaeObject& layer = *static_cast<SanaeObject*>(test.pool.Active().back());
    assert(&layer != &beam && layer.linked_parent == &beam);
    beam.position.x = 222;
    beam.position.y = 175;
    beam.scale.y = 0.75f;
    beam.channels.alpha = 70;
    layer.Update();
    assert(layer.position.x == 222 && layer.position.y == 175);
    assert(layer.channels.alpha == 70 && layer.scale.y == 0.75f);
}

void TestBubbleTimer(Fixture& test) {
    for (int level = 0; level <= 4; ++level) {
        test.actor.skill_levels[3] = static_cast<char>(level);
        SanaeObject& bubble = Hold(test.actor, 825, 2);
        bubble.scale.x = bubble.scale.y = 1;
        bubble.action_values[0] = 0.25f;
        bubble.Update();
        assert(bubble.scale.x == 0.9f && bubble.scale.y == 1.25f && bubble.channels.alpha == 245);
        const int duration = level ? 290 - level * 20 : 330;
        assert(test.actor.assist_durations[1] == duration && test.actor.assist_cooldowns[1] == duration);
    }
}

void TestAttachedAuras(Fixture& test) {
    SanaeObject& aura = Hold(test.actor, 848, 0);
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
    SanaeObject& hand = Hold(test.actor, 849, 0);
    hand.Update();
    assert(hand.position.x == 291 && hand.position.y == 144 && hand.sequence_time == 1);
    test.actor.hit_stop = 3;
    test.actor.position.x = 500;
    hand.Update();
    assert(hand.position.x == 391 && hand.sequence_time == 1);
    test.actor.sequence = 2;
    hand.Update();
    assert(!hand.lifetime);

    test.actor.hit_stop = 0;
    test.actor.action = 606;
    test.actor.sequence = 1;
    SanaeObject& cast = Hold(test.actor, 849, 2);
    cast.Update();
    assert(cast.position.x == 439 && cast.position.y == 292 && cast.sequence_time == 1);
    test.actor.action = 605;
    cast.Update();
    assert(!cast.lifetime && cast.sequence_time == 1);
}

void TestSpellRelease(Fixture& test) {
    SanaeObject& orb = Hold(test.actor, 850, 0);
    assert(test.pool.Active().size() == 4 && orb.linked_children.size() == 1);
    orb.sequence_time = 14;
    orb.Update();
    assert(!orb.action_data[0] && !orb.trail && orb.position.x == 100);
    orb.Update();
    assert(orb.action_data[0] == 1 && orb.trail && orb.collision_limit == 1);
    assert(orb.parameters[1] == 35 && orb.position.x == 65 && orb.sequence_time == 16);
    orb.collision = AttackObject::kHitContact;
    orb.Update();
    assert(orb.sequence == 3 && !orb.sequence_time && test.pool.Active().size() == 5);
}

void TestSpellOrbits(Fixture& test) {
    CharacterFrameData anchor;
    anchor.effect_x = 35;
    anchor.effect_y = -25;
    test.actor.attack_frame = &anchor;
    test.actor.action = 601;
    SanaeObject& mote = Hold(test.actor, 851, 0, 0, 20);
    mote.Update();
    assert(mote.position.x == 345 && mote.position.y == 85 && mote.channels.alpha == 20);
    test.actor.action = 651;
    mote.channels.alpha = 235;
    mote.Update();
    assert(mote.channels.alpha == 255 && !mote.action_data[0]);
    mote.Update();
    assert(mote.channels.alpha == 255 && mote.action_data[0] == 1);
    test.actor.action = 602;
    mote.Update();
    assert(mote.sequence == 2 && !mote.sequence_time && mote.channels.alpha == 255);

    test.actor.sequence = 2;
    test.actor.action_values[0] = 50;
    SanaeObject& star = Hold(test.actor, 852, 1);
    star.Update();
    assert(star.position.x == 315 && star.position.y == 85 && star.sequence_time == 1);
    assert(test.pool.Active().back()->action == 852 && test.pool.Active().back()->sequence == 3);
    test.actor.sequence = 3;
    star.Update();
    assert(star.action_data[0] == 1 && star.channels.alpha == 255 && star.sequence_time == 1);
    star.Update();
    assert(star.channels.alpha == 250 && star.sequence_time == 2);
    test.actor.attack_frame = 0;
}

void TestPillarDebris(Fixture& test) {
    SanaeObject& pillar = Hold(test.actor, 854, 0, 0, 0.25f);
    assert(!pillar.position.y && pillar.collision_limit == 1 && test.pool.Active().size() == 1);
    pillar.frame = 6;
    pillar.frame_time = 0;
    pillar.Update();
    assert(!pillar.collision_limit && pillar.sequence_time == 1);
    pillar.collision = AttackObject::kClashCanceled;
    pillar.Update();
    assert(!pillar.lifetime && pillar.sequence_time == 1);

    SanaeObject& chip = Hold(test.actor, 855, 1);
    chip.action_values[0] = 8;
    chip.rotation.z = 10;
    chip.channels.alpha = 5;
    chip.Update();
    assert(chip.rotation.z == 18 && chip.position.x == 96 && chip.position.y == 59.5f);
    assert(!chip.channels.alpha && chip.lifetime);
    chip.Update();
    assert(!chip.lifetime && chip.position.x == 96 && chip.position.y == 59.5f);
}

void TestWindCharge(Fixture& test) {
    test.actor.action = 606;
    test.actor.sequence = 2;
    SanaeObject& cloud = Hold(test.actor, 856, 0);
    cloud.sequence_time = 1;
    cloud.Update();
    assert(cloud.scale.x == 0.05f && cloud.scale.y == cloud.scale.x && cloud.collision_limit == 1);
    test.actor.action = 0;
    cloud.Update();
    assert(cloud.action_data[0] == 1 && cloud.channels.alpha == 255 && cloud.sequence_time == 2);
    cloud.Update();
    assert(cloud.channels.alpha == 245 && cloud.sequence_time == 3);
}

void TestFlightTurn(Fixture& test) {
    SanaeObject& leaf = Hold(test.actor, 861, 0, 0, 0.1f);
    leaf.rotation.z = 0;
    // Reaching zero speed runs the first acceleration step on the same tick.
    leaf.Update();
    assert(leaf.rotation.z == 24 && leaf.action_data[0] == 1);
    assert(leaf.parameters[0] == 2 && leaf.parameters[1] == 0.5f);
    leaf.frame_time = 240;
    leaf.Update();
    assert(leaf.lifetime && leaf.parameters[1] == 1);
    leaf.Update();
    assert(!leaf.lifetime && leaf.parameters[1] == 1.5f && leaf.sequence_time == 3);
}

void TestStorySnakeSplit(Fixture& test) {
    for (int level = 0; level <= 3; ++level) {
        g_Difficulty = level;
        SanaeObject& snake = Hold(test.actor, 900, 0, 180, 1);
        snake.position.y = test.actor.position.y + 100;
        snake.Update();
        assert(snake.action_data[0] == level * 5 + 11 && snake.parameters[1] == 2);
        assert(!snake.lifetime && !snake.sequence_time && test.pool.Active().size() == 5);
        std::list<CharacterObject*>::iterator it = test.pool.Active().begin();
        for (int i = 1; i <= 4; ++i) {
            CharacterObject& part = **++it;
            assert(part.action == 900 && part.sequence == i);
            if (i != 2) {
                assert(part.parameters[0] == 180 && part.parameters[1] == 5);
            }
        }
        test.pool.ClearObjects();
    }
    g_Difficulty = 0;
}

void TestStoryDust(Fixture& test) {
    CharacterFrameData anchor;
    anchor.effect_x = 35;
    anchor.effect_y = -25;
    test.actor.attack_frame = &anchor;
    SanaeObject& dust = Hold(test.actor, 970, 1, 0, 20);
    dust.channels.alpha = 240;
    dust.Update();
    assert(dust.position.x == 346 && dust.position.y == 85 && dust.channels.alpha == 255);
    assert(!dust.action_data[0] && !dust.action_data[1]);
    // All three state checks are independent on the transition tick.
    dust.Update();
    assert(dust.action_data[0] == 2 && dust.action_data[1] == 1 && dust.channels.alpha == 250);
    dust.channels.alpha = 5;
    dust.Update();
    assert(!dust.lifetime && dust.sequence_time == 2);
    test.actor.attack_frame = 0;
}

void TestChargeGlow(Fixture& test) {
    test.actor.action = 301;
    SanaeObject& glow = Hold(test.actor, 989, 0, 32, 40);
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

void TestLampFade(Fixture& test) {
    test.actor.unknown_8ae = 1;
    SanaeObject& lamp = Hold(test.actor, 990, 1);
    lamp.channels.alpha = 8;
    lamp.Update();
    assert(!lamp.action_data[0] && lamp.channels.alpha == 8);
    test.actor.unknown_8ae = 0;
    lamp.Update();
    assert(lamp.action_data[0] == 1 && !lamp.channels.alpha && lamp.lifetime);
    test.actor.unknown_8ae = 1;
    lamp.Update();
    assert(!lamp.lifetime && lamp.sequence_time == 2);
}

void TestExitMotion(Fixture& test) {
    SanaeObject& exit = Hold(test.actor, 999, 1);
    exit.speed.x = 3;
    exit.speed.y = 2;
    exit.gravity.y = 0.25f;
    exit.Update();
    assert(test.actor.position.x == 100 && exit.position.x == 97 && exit.position.y == 61.75f);
    exit.position.x = -200;
    exit.Update();
    assert(exit.lifetime && exit.position.x == -203 && test.actor.position.x == -200);
    exit.Update();
    assert(!exit.lifetime && exit.sequence_time == 2 && test.actor.position.x == -203);
}

void TestParticles(Fixture& test) {
    SanaeObject& emitter = Hold(test.actor, 980, 0, 0, 2);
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
    Fixture test(kSanae, 20);
    test.actor.action = 0;
    test.actor.direction = 1;
    test.actor.hp = 1000;
    test.actor.position.x = 400;
    test.actor.position.y = 60;
    test.actor.wind_speed = 0;
    test.actor.wind_angle = 0;
    test.actor.wind_direction = 1;
    check(test);
    test.pool.ClearObjects();
}

} // namespace

int main() {
    Run(TestShotRelease);
    Run(TestComet);
    Run(TestChainWave);
    Run(TestFrogDuration);
    Run(TestSnake);
    Run(TestWindScroll);
    Run(TestStoryStone);
    Run(TestAssistBars);
    Run(TestFan);
    Run(TestTimedAssist);
    Run(TestBurrowOrbit);
    Run(TestRay);
    Run(TestGroundColumns);
    Run(TestGuardFlash);
    Run(TestStoryIntro);
    Run(TestOrbExpiry);
    Run(TestFrogSplash);
    Run(TestBurrowCooldown);
    Run(TestSkyPulse);
    Run(TestSeedImpact);
    Run(TestAnchoredBeam);
    Run(TestPulseLayers);
    Run(TestPillarFragment);
    Run(TestExpandingField);
    Run(TestEarthImpact);
    Run(TestGroundWaveBounds);
    Run(TestPillarTiming);
    Run(TestBeamLayer);
    Run(TestBubbleTimer);
    Run(TestAttachedAuras);
    Run(TestSpellRelease);
    Run(TestSpellOrbits);
    Run(TestPillarDebris);
    Run(TestWindCharge);
    Run(TestFlightTurn);
    Run(TestStorySnakeSplit);
    Run(TestStoryDust);
    Run(TestChargeGlow);
    Run(TestLampFade);
    Run(TestExitMotion);
    Run(TestParticles);
    return 0;
}
